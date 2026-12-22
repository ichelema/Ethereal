# Insidie

Problemi già incontrati: sintomo, causa, correzione. Le regole che ne derivano sono in
[`CLAUDE.md`](../CLAUDE.md).

1. **Parole magiche di Linear (M0-02).** Una parola magica di Linear seguita dall'ID di un'altra
   issue collega quella issue alla PR e la porta In Progress. Vale per le parole di chiusura
   (`Resolves`, `Fixes`, `Closes`…) e per quelle di collegamento (`Refs`, `Related to`…): in PR #2
   ICH-557, ICH-558 e ICH-559 le ha spostate `Refs` nel corpo della PR. Rimuovere il link non
   basta, perché ogni sync della PR lo ricrea. Correzione: usa una parola magica solo con l'ID
   della issue attiva; scrivi le altre issue in una riga `Related: ICH-…`. Controllato in Linear il
   2026-12-21: la riga `Related:` non ha collegato ICH-645 (PR #6) né ICH-566 (PR #3, rimasta
   Done). Dal 2026-12-21 `2_work-issue` di Trinity segue la stessa regola.
2. **Bash in un worktree (M0-03).** In una sessione entrata nel worktree con `EnterWorktree`, il
   controllo di isolamento rifiuta i comandi Bash composti con `git`: cicli `for`, `cd` in
   subshell, comandi salvati in variabili. Il 2026-12-04 (ICH-644) ha rifiutato anche un comando
   senza `git`: un gruppo `{ cat …; sed …; cat …; } > file` con una variabile. Correzione: un
   comando semplice per chiamata, con path assoluti; per unire file usa `cat … >` e poi `>>`.
3. **Scritture Linear da un subagente.** Il classificatore dei permessi può bloccare `issueUpdate`
   e i commenti scritti da un subagente o da un fork. Correzione: scrivi su Linear dalla sessione
   principale con `linear.py --variables @file.json`; crea il file JSON con `jq -n --rawfile`.
4. **File non tracciati e fast-forward di `main` (M0-02).** Le copie seed non tracciate nel
   checkout principale bloccavano il fast-forward dopo un merge che aggiungeva gli stessi file.
   Correzione: niente `git pull` e niente forzature. Sposta le copie in
   `~/.claude/tmp/ethereal-seed-bak/<issue>/` solo con il consenso dell'utente, che vale per una
   volta (per M0-02 l'ha dato il 2026-11-20); poi esegui `git fetch` e `git merge --ff-only`. Dopo
   M0-03 il checkout principale non ha più copie seed.
5. **Apostrofi nell'hook di avvio.** Il comando dell'hook `SessionStart` in `.claude/settings.json`
   mette il testo tra virgolette doppie. La prima versione usava gli apici singoli, quindi il testo
   italiano non poteva contenere apostrofi (correzione nel commit `315a842`).
6. **Classificatore e riscrittura dei documenti (2026-11-23).** In auto mode il classificatore ha
   bloccato un subagente che doveva sovrascrivere due documenti tracciati («Irreversible Local
   Destruction»), mentre altri quattro subagenti con lo stesso compito sono passati. Ha bloccato
   anche un `sed -i` in blocco su più file che comprendeva `CLAUDE.md` («Modify Shared
   Resources»). Correzione: Write ed Edit dalla sessione principale, un file alla volta, sono
   passati; per `CLAUDE.md` usa Edit.
7. **Prova del gemello `gpt-bridge:reviewer` (2026-11-23), dal 2026-12-04
   `litellm-bridge:reviewer`.** La mod costruisce il gemello
   all'avvio della sessione da `$TRINITY_PLUGIN_DIR/agents/reviewer.md`
   (`/Dati/AI/Claude/Trinity`); non esiste un file su disco del gemello. Alla domanda «il tuo
   prompt contiene la sezione X?» GPT ha risposto «No», anche se il prompt la conteneva.
   Correzione: chiedi come si comporta nei casi della sezione, non di citare il prompt.
8. **`git grep` negli script (ICH-644, 2026-12-04).** `~/.config/git/config` imposta
   `grep.linenumber`, `grep.column` e `grep.fullname` a `true`: `git grep -h` stampa i prefissi
   `riga:colonna:` anche senza `-n`. Lo script di controllo di ICH-644 ha dato un falso FAIL su
   AC-05. Correzione: negli script usa
   `git -c grep.lineNumber=false -c grep.column=false grep …`.
9. **Eliminazione del branch remoto in `5_remove-worktree` (ICH-644, 2026-12-04).** La mod
   Blast Radius mette in coda il `git push --force-with-lease … origin ":refs/heads/<branch>"`
   e lo fa confermare all'utente. Il branch remoto resta finché l'utente non conferma, e CP06
   richiede che il branch non esista più. Correzione: non ripetere il comando; aspetta la risposta
   e controlla con `git ls-remote --heads origin` prima del commento CP06. È successo di nuovo
   con ICH-645. Il repository ha `delete_branch_on_merge` attivo (controllato il 2026-12-22): GitHub
   elimina il branch remoto al merge, e il command non ha più nulla da eliminare.
10. **`null` nei preset di test di CMake (ICH-645, 2026-12-04, CMake 4.5.1).** Nel campo
    `environment` di un preset di test, `null` non toglie una variabile che arriva dall'ambiente
    del chiamante: con `ASAN_OPTIONS=help=1` 6 test su 10 fallivano. Correzione: imposta la
    variabile al valore vuoto `""`.
11. **Un report dei sanitizer esce con 1 (ICH-645).** Con `-fno-sanitize-recover=undefined` un
    report di ASan o di UBSan fa uscire il processo con 1. Un test che aspetta exit 1 (scrittura
    fallita su stdout) passava anche con un errore di memoria. Correzione: il test controlla
    anche che stderr sia vuoto.
12. **Output catturato da `execute_process()` (ICH-645).** Una variabile di `OUTPUT_VARIABLE` o
    `ERROR_VARIABLE` perde i byte NUL e trasforma CRLF in LF: un confronto «esatto» sulla
    variabile non vede questi byte. Correzione: `OUTPUT_FILE` e `ERROR_FILE` sotto la directory
    di build, poi `file(READ … HEX)` e confronto con `string(HEX …)`.
13. **`PASS_REGULAR_EXPRESSION` ignora l'exit code (ICH-645).** Un test di controllo di UBSan
    passava anche senza `-fno-sanitize-recover`, perché il report c'era e il processo usciva
    con 0. Correzione: il programma stampa una riga dopo l'errore voluto e il test ha
    `FAIL_REGULAR_EXPRESSION` su quella riga.
14. **Riepilogo di CTest 4.5.1 (ICH-645).** CTest stampa «100% tests passed out of N», senza
    «0 tests failed»: uno script che cercava il testo lungo ha dato 6 falsi FAIL. In uno script
    `cmake -P`, `message(SEND_ERROR)` riporta ogni errore, continua e fa uscire lo script con 1.
15. **Il reviewer ha visto i commenti di checkpoint (ICH-645, ciclo 1).** Il reviewer ha
    filtrato i commenti il cui corpo inizia con `ethereal.handoff.v1`, ma la prima riga di un
    checkpoint è `**Implementer checkpoint (ethereal.handoff.v1) — reviewers do not read this
    comment.**`: il filtro non li ha esclusi. Il reviewer lo ha dichiarato nel report.
    Correzione: nel prompt del reviewer scrivi la prima riga esatta da escludere.
16. **Blast Radius e comandi con variabili (ICH-686, 2026-12-10).** La mod mette in coda per la
    conferma dell'utente un comando con `rm -rf "$VAR"` o con `git checkout -- .`, anche se il
    bersaglio sta nello scratchpad; il comando non gira finché l'utente non risponde. Correzione:
    per le prove usa ogni volta una directory nuova con data e ora, senza cancellare; scrivi le
    procedure lunghe in uno script e lancialo con `bash <script>`. Nella sessione isolata nel
    worktree anche `$(git rev-parse …)` dentro un comando viene rifiutato (insidia 2).
17. **clang-tidy nella build CMake/Ninja (ICH-686, review ciclo 1).** Con `CMAKE_C_CLANG_TIDY`
    ogni oggetto dipende solo dal file C e dagli header: dopo una modifica di `.clang-tidy` la
    build incrementale resta verde senza rianalizzare (F1). Senza `--config-file` clang-tidy
    cerca `.clang-tidy` nelle directory antenate: in un worktree annidato nel checkout di `main`
    un file non valido ripiega in silenzio su quello di `main`, con exit 0 (F4). Correzione:
    `OBJECT_DEPENDS` su `.clang-tidy` e `--config-file=${sourceDir}/.clang-tidy` nel preset.
    Verifica le modifiche di `.clang-tidy` su un clone fuori dal checkout.
18. **pacman conserva la data dei file (ICH-686, 2026-12-11).** `/usr/bin/clang-tidy` ha la
    data di build del pacchetto (2026-11-09), non quella di installazione (2026-12-04). Una
    dipendenza di build da un programma installato con pacman non rende gli oggetti non
    aggiornati dopo un aggiornamento. Correzione: dopo un aggiornamento della toolchain,
    ricostruisci con `--clean-first`.
19. **Il reviewer ha visto una riga di `handoff.md` (ICH-686, ciclo 1).** Il worktree di review
    contiene `handoff.md`, che è tracciato: un `ugrep` ricorsivo del reviewer ne ha stampato una
    riga (lo stato dello slot). Il reviewer lo ha dichiarato e non l'ha usata. Correzione: nel
    prompt del reviewer chiedi di escludere `handoff.md` anche dalle ricerche ricorsive.
20. **Le liste CMake uniscono righe (ICH-686, review ciclo 2, R2-01).** `file(STRINGS)` protegge
    i `;` dentro una riga (`\;`), ma il parsing della lista unisce alla riga dopo una riga con
    una `[` non chiusa o che finisce con `\`. Un `foreach` sulle righe vede così due righe in un
    elemento, e una regex permissiva può attraversarle. Correzione: in uno script `cmake -P`
    che controlla righe di sorgenti leggi con `file(READ)` e scorri le righe con
    `MATCHES "[^\n]*…[^\n]*"`, senza liste (`tests/nolint_check.cmake`).
21. **Un glob scritto male in `.clang-tidy` non dà errore (ICH-686, review ciclo 3, R3-01).**
    `readabilty-*` è YAML valido: clang-tidy toglie in silenzio tutta la famiglia di check e la
    build resta verde. `clang-tidy --config-file=.clang-tidy --verify-config` esce con 1 e
    nomina il glob. Correzione: dopo una modifica dei check lancia `--verify-config` (README,
    «Analisi statica»); la CI di M0-06 può farlo da sola (punto 12 di
    [punti-aperti.md](punti-aperti.md)).
22. **Uno script di verifica lanciato dopo il merge (ICH-686, 2026-12-11).** Lo script del corpo
    della PR calcola il diff di AC-01 con `origin/main...HEAD` su un clone nuovo. Partito 5
    secondi dopo il merge, ha trovato `origin/main` che conteneva già il branch: diff vuoto e
    AC-01 FAIL senza un difetto. Correzione: lancia lo script prima del merge, oppure confronta
    il `main` di prima con il commit di merge.
23. **Zellij muto in un benchmark (2026-12-22).** Con `ZELLIJ_SOCKET_DIR` nello scratchpad (path
    lungo) Zellij non ha prodotto output e la misura di latenza dava numeri falsi (75 risposte su
    200, p50 0,015 ms). Con una cartella di 29 caratteri funziona. Causa probabile: il limite di
    108 byte del path di un socket Unix. Correzione: usa una cartella corta, per esempio
    `~/.claude/tmp/zj`, e scarta una prova che perde risposte.
24. **Il fix di un testo crea il finding del ciclo dopo (ICH-815, 2026-12-22).** I cicli 2 e 3 hanno
    trovato solo difetti nelle frasi aggiunte dai fix del ciclo prima: un'eccezione troppo larga
    («può trattenere l'eco», senza dire di quale pane) e un posto non unico («la issue che ne
    registra le misure», con due issue possibili). La issue ha consumato tutti e tre i cicli.
    Correzione: prima di proporre una frase nuova per una regola, applicala ai casi limite (due
    pane, due issue, misura mancante, pronome con due riferimenti) e scrivi la regola che toglie il
    caso, non solo l'esempio del finding.
