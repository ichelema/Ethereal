# Toolchain di build

**Stato:** introdotto da ICH-644 (M0-04), sotto `governance 2.18-draft`. Questo file è il manifest della toolchain chiesto da `docs/DEVELOPMENT_WORKFLOW.md` §10, e fissa le versioni del vincolo 6 di `docs/ARCHITECTURE.md` dopo una build controllata.

## Distribuzione supportata

Arch Linux x86_64: è l'unica distribuzione su cui la build è controllata. Altre distribuzioni e la CI arrivano con M0-06.

## Strumenti

| Strumento | Ruolo | Pacchetto Arch | Versione controllata | Minimo imposto |
|---|---|---|---|---|
| CMake | genera la build | `extra/cmake` 4.5.1-1 | 4.5.1 | 4.5, con `cmake_minimum_required` in `CMakeLists.txt` |
| Ninja | esegue la build, generatore dei preset | `extra/ninja` 1.13.2-3 | 1.13.2 | nessuno |
| Clang | compilatore principale, preset `clang` | `extra/clang` 23.1.5-1 | 23.1.5 | nessuno |
| GCC | compilatore secondario, preset `gcc` | `core/gcc` 16.2.1+r23+gd564253eb6c8-1 | 16.2.1 20260810 | nessuno |

La colonna «Versione controllata» riporta l'output di `--version` della build che ha controllato la toolchain.

## Regole

- Una versione diversa da quella della tabella è **non controllata**: la build può funzionare, ma nessuna build controllata l'ha provata.
- Arch è una distribuzione rolling e non blocca i pacchetti. La tabella registra le versioni dell'ultima build controllata, non un vincolo di installazione.
- CMake rifiuta solo una versione più vecchia del minimo imposto. Per Ninja e per i compilatori la build non impone un minimo.
- Quando una issue cambia o ricontrolla la toolchain, aggiorna questa tabella nella stessa PR (`docs/DEVELOPMENT_WORKFLOW.md` §8).
- Il pin esatto per la CI (immagine del runner, versioni dei pacchetti, SHA delle Actions) arriva con M0-06.

## Controllo

Confronta le versioni installate con la tabella:

```bash
cmake --version
ninja --version
clang --version
gcc --version
```
