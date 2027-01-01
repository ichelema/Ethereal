# Ethereal

**Stato:** `governance 1.1.0`, congelata. M0 si chiude con il commento CP06 di ICH-837 (M0-07), come dice `docs/BOOTSTRAP_PLAN.md`. Questo repository **non** è un progetto implementato: contiene solo lo scheletro di build di M0-04, l'infrastruttura di test di M0-05, l'analisi statica di M0-05b, la CI di M0-06, la build `Release` di M1-02 e il modulo PTY di `agentd` di M1-03, usato solo dai test.

Ethereal è un multiplexer e orchestratore di sessioni di terminale per Linux, a livello di applicazione, per gli agent AI da CLI esistenti, con un daemon PTY persistente e un client Notcurses in C17.

`agentd` e `agentctl` sono due eseguibili minimi, che stampano solo la versione. Il modulo `src/agentd/pty_session.c` apre un PTY, avvia un programma e ne gestisce resize, uscita e chiusura ([ADR-0003](docs/adr/0003-agentd-threading-model.md)): per ora lo usano solo i test.

## Build

Servono CMake, Ninja, Clang e GCC: [`docs/TOOLCHAIN.md`](docs/TOOLCHAIN.md) elenca le versioni controllate e il minimo imposto. Dalla radice del repository:

```bash
cmake --preset clang && cmake --build --preset clang
cmake --preset gcc && cmake --build --preset gcc
cmake --preset clang-release && cmake --build --preset clang-release
```

Ogni preset scrive gli eseguibili in `build/<preset>/`, per esempio `build/clang/agentd`. Il preset `clang` usa il compilatore principale, il preset `gcc` il compilatore secondario. Il preset `clang-release` produce l'unica build `Release` del repository, ottimizzata e con LTO (ThinLTO): è quella del benchmark (`docs/REQUIREMENTS.md`, «Prestazioni»). Il preset ignora `CFLAGS` e `LDFLAGS` dell'ambiente, perché il benchmark deve misurare la build che la CI controlla.

## Test

I test usano CTest, che fa parte di CMake. Ogni preset ha la sua sequenza di configurazione, build e test:

```bash
cmake --preset clang && cmake --build --preset clang && ctest --preset clang
cmake --preset gcc && cmake --build --preset gcc && ctest --preset gcc
cmake --preset clang-release && cmake --build --preset clang-release && ctest --preset clang-release
cmake --preset clang-sanitize && cmake --build --preset clang-sanitize && ctest --preset clang-sanitize
cmake --preset gcc-sanitize && cmake --build --preset gcc-sanitize && ctest --preset gcc-sanitize
```

| Preset | Compilatore | Tipo di build | Scopo |
|---|---|---|---|
| `clang` | Clang | `RelWithDebInfo` | prova il codice ottimizzato con il compilatore principale ed esegue clang-tidy |
| `gcc` | GCC | `RelWithDebInfo` | prova il codice ottimizzato con il compilatore secondario |
| `clang-release` | Clang | `Release` | prova la build del benchmark, ottimizzata e con LTO |
| `clang-sanitize` | Clang | `Debug` | ripete i test con AddressSanitizer e UndefinedBehaviorSanitizer; è la build per il debug |
| `gcc-sanitize` | GCC | `Debug` | ripete i test con gli stessi sanitizer di GCC |

- I test stanno in [`tests/`](tests/). I test della riga di comando eseguono `agentd` e `agentctl` e controllano exit code, stdout e stderr.
- I test `pty.*` avviano un programma di prova su un PTY reale. Servono `/dev/ptmx`, `/dev/pts`, `/usr/bin/true` e `/proc`, con `CONFIG_PROC_CHILDREN` nel kernel.
- Nei preset `clang-sanitize` e `gcc-sanitize` un report di un sanitizer fa fallire il test. Due test di controllo contengono un errore voluto e passano solo se il sanitizer lo riporta: provano che i sanitizer sono attivi.
- I preset `clang-sanitize` e `gcc-sanitize` servono i runtime dei sanitizer elencati in [`docs/TOOLCHAIN.md`](docs/TOOLCHAIN.md).
- Un test in C non usa `assert` per i suoi controlli: i preset `clang`, `gcc` e `clang-release` compilano con `-DNDEBUG`, e lì `assert` non fa nulla.

## CI

GitHub Actions ([`.github/workflows/ci.yml`](.github/workflows/ci.yml)) esegue le sequenze qui sopra su ogni PR verso `main` e su ogni push su `main`, in un container Arch Linux con i pacchetti fissati ([`docs/TOOLCHAIN.md`](docs/TOOLCHAIN.md)).

- `ci-ok` riassume i job di build. Controlla anche che i test dei sanitizer esistano, che la build `Release` sia ottimizzata e con LTO, che clang-tidy analizzi ogni file C e che ogni check di `.clang-tidy` esista.
- `direct-commits` elenca i commit diretti su `main` senza l'approvazione scritta del proprietario ([`.github/scripts/direct-commits.sh`](.github/scripts/direct-commits.sh)).

Una PR entra in `main` solo con `ci-ok`, la review e l'approvazione del proprietario sull'ultimo commit. Regole e limiti sono in [`docs/DEVELOPMENT_WORKFLOW.md`](docs/DEVELOPMENT_WORKFLOW.md) §9.

## Analisi statica

Il preset `clang` esegue clang-tidy su ogni file C durante la build, insieme al compilatore. I check attivi e il motivo di ogni esclusione stanno in [`.clang-tidy`](.clang-tidy), nella radice del repository. Il preset passa questo file a clang-tidy con `--config-file`: clang-tidy non cerca altri file `.clang-tidy`, e un file mancante o con YAML non valido fa fallire la build. Un nome di check scritto male invece non la fa fallire: clang-tidy ignora un glob che non trova nessun check. Dopo una modifica dei check controlla i nomi con `clang-tidy --config-file=.clang-tidy --verify-config`, che esce con 1 se un glob non trova nessun check. La CI esegue lo stesso comando. I preset `gcc`, `clang-release`, `clang-sanitize` e `gcc-sanitize` non eseguono clang-tidy.

Ogni file C del preset `clang` dipende da `.clang-tidy`: dopo una modifica dei check, la build successiva rianalizza tutti i file. Il programma clang-tidy invece non è una dipendenza, perché pacman installa i file con la data del pacchetto. Dopo un aggiornamento di clang-tidy ricostruisci da zero con `cmake --build --preset clang --clean-first`: altrimenti la build resta verde anche se un file non cambiato viola un check nuovo.

Ogni warning di clang-tidy è un errore: `cmake --build --preset clang` fallisce e mostra file, riga e nome del check. Un warning si sopprime solo in due modi, visibili nel diff e soggetti a review:

- per un solo punto del codice: un commento `NOLINTNEXTLINE(<check>)` sulla riga sopra, con il motivo;
- per tutto il repository: un'esclusione `-<check>` in `.clang-tidy`, con il motivo in un commento.

Il test `lint.nolint-named` di CTest ([`tests/nolint_check.cmake`](tests/nolint_check.cmake)) fa rispettare la regola: fallisce se un file `.c` o `.h` di `src/` o di `tests/` contiene `NOLINT`, `NOLINTBEGIN` o `NOLINTEND`, una soppressione senza i nomi dei check o un `*` tra i nomi. Il motivo nel commento lo controlla la review. clang-tidy viene dal pacchetto di Clang: la versione controllata è in [`docs/TOOLCHAIN.md`](docs/TOOLCHAIN.md).

## Documenti

- [`docs/VISION.md`](docs/VISION.md): visione del prodotto, principi e non-obiettivi.
- [`docs/REQUIREMENTS.md`](docs/REQUIREMENTS.md): riepilogo dei requisiti del prodotto.
- [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md): baseline di architettura di `agentd` e `agentctl`.
- [`docs/adr/0001-application-level-daemon-client.md`](docs/adr/0001-application-level-daemon-client.md): ADR-0001, daemon PTY a livello di applicazione e client Notcurses.
- [`docs/adr/0003-agentd-threading-model.md`](docs/adr/0003-agentd-threading-model.md): ADR-0003, modello dei thread di `agentd`.
- [`docs/security/THREAT_MODEL.md`](docs/security/THREAT_MODEL.md): confini di fiducia e controlli minimi.
- [`docs/BOOTSTRAP_PLAN.md`](docs/BOOTSTRAP_PLAN.md): issue di bootstrap di M0 e pilota controllato.
- [`docs/TOOLCHAIN.md`](docs/TOOLCHAIN.md): toolchain di build, versioni controllate e distribuzione supportata.
- [`docs/DEVELOPMENT_WORKFLOW.md`](docs/DEVELOPMENT_WORKFLOW.md): governance dello sviluppo e salvaguardie.
- [`docs/specs/SESSION_CONTINUITY.md`](docs/specs/SESSION_CONTINUITY.md): ripresa tra sessioni, formato dell'handoff, recupero.
- [`.github/pull_request_template.md`](.github/pull_request_template.md): struttura del corpo della PR (in inglese, come vuole la label `git:en` del progetto Linear).
