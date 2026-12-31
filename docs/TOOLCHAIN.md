# Toolchain di build

**Stato:** introdotto da ICH-644 (M0-04) e aggiornato da ICH-645 (M0-05), da ICH-686 (M0-05b), da ICH-836 (M0-06), da ICH-864 (M1-01) e da ICH-885 (M1-02), sotto `governance 1.1.0`. Questo file è il manifest della toolchain chiesto da `docs/DEVELOPMENT_WORKFLOW.md` §10, e fissa le versioni del vincolo 6 di `docs/ARCHITECTURE.md` dopo una build controllata.

## Distribuzione supportata

Arch Linux x86_64: è l'unica distribuzione su cui la build è controllata, in locale e nella CI.

## Strumenti

| Strumento | Ruolo | Pacchetto Arch | Versione controllata | Minimo imposto |
|---|---|---|---|---|
| CMake | genera la build | `extra/cmake` 4.5.2-1 | 4.5.2 | 4.5, con `cmake_minimum_required` in `CMakeLists.txt` |
| Ninja | esegue la build, generatore dei preset | `extra/ninja` 1.13.2-3 | 1.13.2 | nessuno |
| Clang | compilatore principale, preset `clang` e `clang-release` | `extra/clang` 23.1.7-3 | 23.1.7 | nessuno |
| clang-tidy | analisi statica, preset `clang` | `extra/clang` 23.1.7-3 | 23.1.7 | nessuno |
| GCC | compilatore secondario, preset `gcc` | `core/gcc` 16.2.1+r23+gd564253eb6c8-1 | 16.2.1 20260810 | nessuno |
| ld | linker di ogni preset | `core/binutils` 2.47-4 | 2.47 | nessuno |
| LLVMgold.so | plugin LTO di `ld`, preset `clang-release` | `extra/llvm-libs` 23.1.7-3 | 23.1.7-3 | nessuno |
| CTest | esegue i test, preset di test | `extra/cmake` 4.5.2-1 | 4.5.2 | lo stesso di CMake |
| compiler-rt | runtime di ASan e UBSan per Clang, preset `clang-sanitize` | `extra/compiler-rt` 23.1.7-3 | 23.1.7-3 | nessuno |
| libasan | runtime di ASan per GCC, preset `gcc-sanitize` | `core/libasan` 16.2.1+r23+gd564253eb6c8-1 | 16.2.1+r23+gd564253eb6c8-1 | nessuno |
| libubsan | runtime di UBSan per GCC, preset `gcc-sanitize` | `core/libubsan` 16.2.1+r23+gd564253eb6c8-1 | 16.2.1+r23+gd564253eb6c8-1 | nessuno |

La colonna «Versione controllata» riporta l'output di `--version` della build che ha controllato la toolchain. I runtime dei sanitizer e il plugin LTO sono librerie senza `--version`: per loro la colonna riporta la versione del pacchetto installato (`pacman -Q`).

## Regole

- Una versione diversa da quella della tabella è **non controllata**: la build può funzionare, ma nessuna build controllata l'ha provata.
- Le versioni della tabella sono quelle installate dalla CI. Arch è una distribuzione rolling: la macchina di sviluppo può avere versioni più nuove. La tabella non è un vincolo di installazione.
- CMake rifiuta solo una versione più vecchia del minimo imposto. Per Ninja, per i compilatori, per clang-tidy, per il linker, per il plugin LTO e per i runtime dei sanitizer la build non impone un minimo.
- I runtime dei sanitizer servono solo ai preset `clang-sanitize` e `gcc-sanitize`. Se un runtime manca, la configurazione o il link di quel preset fallisce: la build non ripiega su eseguibili senza sanitizer.
- Il preset `clang-release` usa LTO nella forma ThinLTO (`-flto=thin`): `ld` legge gli oggetti di Clang con il plugin `LLVMgold.so` di `extra/llvm-libs`, che si installa insieme a `clang`. Se il plugin manca, il link fallisce: la build non ripiega su eseguibili senza LTO.
- clang-tidy viene dal pacchetto di Clang e serve solo al preset `clang`. Se manca, la build di quel preset fallisce: la build non salta l'analisi. Dopo un aggiornamento di clang-tidy ricostruisci il preset `clang` da zero (sezione «Analisi statica» di `README.md`).
- Quando una issue cambia o ricontrolla la toolchain, aggiorna questa tabella nella stessa PR (`docs/DEVELOPMENT_WORKFLOW.md` §8).

## CI

La CI ([`.github/workflows/ci.yml`](../.github/workflows/ci.yml)) esegue ogni preset di build in un container Arch Linux. Quel file è l'unico posto con i valori fissati:

- il digest dell'immagine `archlinux/archlinux:base-devel`;
- la data dello snapshot dell'Arch Linux Archive, da cui vengono tutti i pacchetti;
- lo SHA completo di ogni Action.

pacman controlla la firma di ogni pacchetto con le chiavi contenute nell'immagine, e una chiave può scadere anche se lo snapshot non cambia. **La prima scadenza tra i pacchetti che la CI installa è il 2027-04-02** (chiave di `ninja` e `rhash`): aggiorna immagine e snapshot prima di quella data. Dopo, pacman deve scaricare una chiave prorogata a ogni run, e se non la trova la CI diventa rossa su ogni PR. Dopo un aggiornamento ricava la nuova data nel container della CI, quando i pacchetti sono installati:

```bash
for sig in /var/cache/pacman/pkg/*.sig; do
  gpg --homedir /etc/pacman.d/gnupg --status-fd 1 --verify "$sig" 2> /dev/null
done | awk '/VALIDSIG/ { print $NF }' | sort -u |
  xargs gpg --homedir /etc/pacman.d/gnupg --list-keys | grep -o 'expires: [0-9-]*' | sort | head -n 1
```

Un aggiornamento di immagine, snapshot o Actions è una modifica alle dipendenze (`docs/DEVELOPMENT_WORKFLOW.md` §10): serve una issue. La stessa PR cambia `ci.yml` e la tabella di questo file, con le versioni che il passo «Install the toolchain of the snapshot» stampa nel log.

## Controllo

Confronta le versioni installate con la tabella:

```bash
cmake --version
ninja --version
clang --version
clang-tidy --version
gcc --version
ld --version
ctest --version
pacman -Q compiler-rt libasan libubsan llvm-libs
```

## Programmi di confronto

`docs/REQUIREMENTS.md`, «Prestazioni», confronta Ethereal con tmux e Zellij. Il benchmark di una milestone usa solo gli eseguibili registrati qui per quella milestone:

| Programma | Milestone | Versione | Eseguibile | Origine | SHA-256 |
|---|---|---|---|---|---|
| tmux | M1 | 3.8a | `/usr/bin/tmux` | `extra/tmux` 3.8_a-1 | `739e247385eb76f17c238879fb1522ecc16601d8d1f23459630867f7848b759d` |
| Zellij | M1 | 0.47.0 | `/usr/local/bin/zellij` | build `release` del fork `ichelema/zellij`, branch `dist`, commit `7f3880c132f506953ff80602e3b63903e083e51f` | `c06daf9a4e96fb320842b908b51c55a9fbfb5b28c69a51bf0992b840c2e0677b` |

- Per questi programmi la versione è un vincolo: quella registrata non cambia fino alla chiusura della milestone. Le «Regole» di questo file valgono solo per gli strumenti di build.
- Zellij 0.47.0 non è una release ufficiale. `/usr/bin/zellij`, che è 0.46.0, non è ammesso nel benchmark di M1.
- Se uno SHA-256 non coincide, il benchmark non parte e decide il proprietario.

Controlla gli eseguibili prima di ogni benchmark:

```bash
sha256sum /usr/bin/tmux /usr/local/bin/zellij
/usr/bin/tmux -V
/usr/local/bin/zellij --version
```
