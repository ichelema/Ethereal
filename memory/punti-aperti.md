# Punti aperti

Deviazioni, rischi rinviati e note che aspettano una decisione dell'utente. Quando un punto si
chiude, rimuovi la voce e registra l'esito in [storico.md](storico.md) o in
[decisioni.md](decisioni.md).

2. **Scritture senza review lette alla ripresa (rischio F6, rinviato a M0-06).** Un agente può
   scrivere istruzioni in `handoff.md` e in `memory/` con un commit diretto, senza review. L'hook
   di avvio rimanda a «Ripresa del lavoro» di `CLAUDE.md`, che fa leggere `handoff.md` alla
   ripresa; `CLAUDE.md` fa consultare `memory/` e ogni
   sessione carica `.claude/` (hook e regole, per esempio `.claude/rules/context7.md`). La spec
   `spec-r2` di ICH-566 (OQ-9, approvata dall'utente) rinvia il finding e lo rende un input
   obbligatorio della spec di M0-06; la spec di ICH-588 lo ripete per `handoff.md` e `.claude/`.
   M0-06 sceglie tra protezione di `main`, CODEOWNERS o una regola di diff visibile all'utente.
   Dal 2026-12-20 `main` ha il ruleset `main-auto-merge` ([ambiente.md](ambiente.md)), ma il ruolo
   admin lo scavalca: un commit diretto dell'agente passa ancora senza review, quindi il rischio
   resta aperto. M0-06 mantiene compatibile l'eccezione `docs(ripresa)`. Il record
   del rinvio stava in `RIPRESA.md`, poi in `handoff.md`; dal riordino del 2026-11-22 sta qui, e
   la chiusura della sessione lo riporta in `handoff.md` quando la prossima issue è M0-06.
3. **Prefisso del branch.** `1_create-worktree` conosce solo `bug` e `improvments`; M0-02, M0-03,
   M0-04 (ICH-644, OQ-5) e M0-05 (ICH-645, OQ-6) hanno usato `improvments` con la label
   Improvement. L'utente decide il prefisso delle prossime issue.
4. **Nota residua della review di ICH-588** (nessuna issue aperta). Parte del testo storico di
   `docs/BOOTSTRAP_PLAN.md` («Prerequisiti (di responsabilità umana)», «Ordine proposto delle
   issue M0 (label di pianificazione e ID Linear)») è superata. La traduzione in italiano del
   2026-11-23 (punto 15 di [decisioni.md](decisioni.md)) non l'ha aggiornata.
5. **Memoria scritta durante una issue (finding L3 della review Fable del 2026-11-23, Low).** Se
   il branch di una issue viene riallineato a `main` dopo un commit `docs(ripresa)`, il worktree
   di review contiene note di memoria scritte durante la issue, che il diff della PR non mostra.
   La regola «i file di memoria che la PR cambia fanno parte del changeset» non le copre. Per
   coprirle va cambiata la procedura di chiusura della sessione: decide l'utente.
7. **Termini non allineati nei documenti tradotti (finding F-08 della review Fable del
   2026-11-23, Low).** Alcune coppie traducono lo stesso concetto in modi diversi: «gotcha» e
   «tranelli tecnici» sono già allineati, restano per esempio «provisioning» contro
   «predisporre», «merge e release» contro «merge e rilascio», «M0 a fasi» contro «Bootstrap
   graduale di M0», «safety» contro «sicurezza». Anche `.claude/rules/context7.md`, tradotto dopo
   la review, non ha avuto una review. Si può correggere in una issue di documenti successiva.
8. **`notcurses-core` o Notcurses completa per `agentctl` (decisione aperta, 2026-11-28).**
   Nessuna fonte la fissa: `docs/ARCHITECTURE.md` e ADR-0001 dicono solo «Notcurses». Su Linear
   la decisione è ICH-613 (ADR-0002, in Backlog dal 2026-11-28, senza spec approvata): la sua
   descrizione cita ancora la governance `2.15-draft`, quindi va aggiornata prima di CP01.
   Valutazione sulle man page di Notcurses 3.0.17 installata
   (`notcurses(3)`, `notcurses_visual(3)`): il core copre plane, input, focus, resize,
   `ncvisual_from_rgba` e il blitting sixel/kitty; solo la libreria completa ha
   `ncvisual_from_file`, i sottotitoli e `ncvisual_stream` (FFmpeg o OpenImageIO).
   `libnotcurses.so` collega `libavcodec`, `libavformat` e altri decoder; il core no.
   Raccomandazione: `notcurses-core` (`pkg-config notcurses-core`, `notcurses_core_init()`).
   Da controllare: se un'immagine del protocollo kitty dentro una sessione arriva come PNG, la
   decodifica serve fuori da Notcurses o in `libghostty-vt`. La decisione la prende l'utente
   nella spec o in un ADR della prima issue che introduce Notcurses (M3).
9. **Skill `verify`/`ncvt` non ancora portata (aggiornato il 2026-12-08).** `context7-mcp` è già
   coperta da `.claude/rules/context7.md` e `notcurses-man` è stata aggiunta in `.claude/skills/`
   con il commit `31bca7b` (2026-12-07). Resta da decidere se portare anche `verify` (`ncvt` su
   `libghostty-vt` 1.x) insieme a M2. I file in `.claude/` toccano il rischio F6 (punto 2). Decide
   l'utente.
10. **Preset `*-sanitize` verde senza sanitizer (finding F-04 di ICH-645, Medium, rinviato a
    M0-06 dall'utente il 2026-12-04).** `tests/CMakeLists.txt` registra i due test di controllo
    solo con `ETHEREAL_SANITIZE=ON`. Un preset `*-sanitize` configurato con lo switch spento, o
    una modifica che rinomina lo switch, perde i test di controllo e passa con 9 test (8 della
    riga di comando e `lint.nolint-named`, dal 2026-12-11) invece di 11. La spec
    di M0-06 deve mettere il controllo nel job CI: `ctest --preset <preset>-sanitize -R
    '^sanitizer\.'` esce con exit code 8 quando i test di controllo mancano
    (`noTestsAction: error`).
    Fonte: commento «Decisioni del proprietario sui finding del ciclo di review 1» su ICH-645.
12. **Input delle review di ICH-686 (cicli 1 e 3, 2026-12-10 e 2026-12-11) per le issue
    successive.** ICH-686 è chiusa; i primi quattro li ha trovati il reviewer del ciclo 1 fuori
    dai finding.
    - M0-06: nessun test permanente controlla che clang-tidy resti collegato al preset `clang`.
      Se la variabile sparisce dal preset, le sequenze restano verdi; un passo della CI può
      contare `--tidy=` in `ninja -C build/clang -t commands`. Su altre distribuzioni
      clang-tidy può essere un pacchetto a parte, e una versione vecchia può non accettare
      `Checks` in forma di lista (R4 di `plan-r1`).
    - M1/M2: `HeaderFilterRegex` vale `.*` per predefinito. Un header di terze parti
      (`libghostty-vt`, Notcurses) incluso con `-I` invece di `-isystem` viene analizzato e può
      bloccare la build.
    - Prima issue POSIX di M1: `#define _POSIX_C_SOURCE` in un sorgente dà
      `bugprone-reserved-identifier` e `cert-dcl37-c`; passare le macro con `-D` dalla build
      evita il warning (punto 22 di [decisioni.md](decisioni.md)).
    - La tabella «Struttura del repository» di `CLAUDE.md` non cita `.clang-tidy` e
      `tests/nolint_check.cmake`: file di governance, fuori dal perimetro di ICH-686.
    - M0-06 (R3-01 del ciclo 3): un glob scritto male in `.clang-tidy` toglie una famiglia di
      check senza errore (insidia 21). Il README chiede `clang-tidy --verify-config` a mano; un
      passo della CI può lanciarlo e fallire con exit 1.
13. **Velocità come tratto distintivo di Ethereal (2026-12-22).** L'utente vuole che Ethereal si
    distingua dagli altri multiplexer perché è estremamente veloce. Obiettivo, soglie e scopi delle
    milestone sono decisi in ICH-815, chiusa (punto 31 di [decisioni.md](decisioni.md)). Restano qui le
    misure e le proposte tecniche per le spec di M1–M6: ognuna va approvata nella sua spec.
    - Misure del 2026-12-22 su una VM con 4 CPU, rumorosa: pane 200×50 con client collegato,
      200 tasti, 3 prove di `cat` su 200 MiB. Eco di un tasto, p50: PTY nudo 0,07 ms, tmux 3.8_a
      0,27 ms, Zellij 0.44.1 (git) 0,70 ms. Throughput: PTY nudo 40–50 MiB/s, tmux 12–25, Zellij
      50–67. Byte inviati al terminale esterno: tmux 171–183 MiB, Zellij circa 3 MiB. Sorgenti
      delle prove: `~/.claude/tmp/ethereal-bench/` (fuori dal repository).
    - Il limite è il PTY del kernel: 68–81 MiB/s con `ONLCR` e righe da 80 byte (circa 410 byte
      per `read`), 207–265 MiB/s in modo raw. Ghostty 1.4.0 dichiara 725 MB/s per il suo parser
      su testo ASCII (M4 Max).
    - Il server tmux scrive direttamente sul tty del client; da noi i dati passano da `agentd` ad
      `agentctl`, quindi la latenza parte con un passaggio in più.
    - M1, proposte: benchmark contro tmux e Zellij; input prima dell'output; quota di lettura per
      sessione; preset `Release` con LTO (oggi ci sono solo `RelWithDebInfo` e `Debug`); ADR sul
      modello dei thread. Il parsing di un singolo terminale è sequenziale: il parallelismo
      possibile è tra sessioni.
    - M2, proposte: invio immediato del primo cambiamento, poi un limite di fotogrammi; diff delle
      sole righe cambiate (`ghostty_render_state_row_iterator_next_dirty`); protocollo binario
      compatto; modo 2026 con `GHOSTTY_TERMINAL_OPT_RENDER_HOLD`; `libghostty-vt` con SIMD attivo,
      controllato in un test con `ghostty_build_info(GHOSTTY_BUILD_INFO_SIMD, …)`.
    - M3, proposte: nessun disegno per i pane nascosti; scrittura sul terminale separata
      dall'input, perché quella di Notcurses è bloccante.
    - M4, proposte: all'attach solo lo schermo visibile, scrollback su richiesta; un client lento
      salta all'ultimo stato e non frena `agentd`.
    - M5, proposte: su SSH solo lo stato più recente; eco locale predittivo come in Mosh.
    - M6, proposta: compressione dello scrollback delle sessioni inattive.
    - Da rimandare finché un benchmark non le giustifica: codice SIMD di Ethereal, `io_uring`,
      memoria condivisa tra daemon e client, più thread per una sola sessione.
    - SIMD in Ghostty al commit `8f8705b` (2026-12-22): opzione `simd` attiva per predefinito,
      dispatch a runtime con Highway. AVX-512 è disabilitato nel codice Highway
      (`src/build/SharedDeps.zig`) e resta solo in `simdutf` (decodifica UTF-8). Ricontrolla
      questi fatti sulla versione che il progetto fissa.
    - Casi che ICH-815 lascia alle spec successive. M1: cosa si misura in M1 e M2, prima che esista il
      client interattivo; come restano installate le versioni registrate di tmux e Zellij, perché
      Arch non blocca i pacchetti; le loro righe in `docs/TOOLCHAIN.md`, dove oggi la sezione
      «Regole» dice che le versioni non sono un vincolo di installazione, mentre per il benchmark
      sono un vincolo; configurazione dei due programmi, punto in cui finisce la misura di `cat` e
      arrotondamento. M2: il limite di tempo di un aggiornamento sincronizzato (modo 2026) che
      trattiene l'eco. M5: l'eco predittivo richiede stato del terminale in `agentctl`, quindi può
      servire un ADR (A2).
14. **`trinity/review` verde su un head non recensito (ICH-815, 2026-12-22), input per M0-06.** Dopo
    il push di un fix `3_independent-review` ripubblica lo status `trinity/review` sul nuovo head,
    circa 20 secondi dopo il commit e prima di qualsiasi review. Lo status dice solo che non ci sono
    finding `BLOCKER` o `HIGH` aperti. Il ruleset `main-auto-merge` chiede solo quello status, quindi
    GitHub mostra la PR come `CLEAN` e permette il merge. M0-06 decide se il gate deve distinguere un
    head recensito. Fino ad allora il controllo è a mano, a CP05: confronta lo SHA recensito con
    `gh pr view <n> --json headRefOid`.
