# Decisioni

Ogni voce: data, decisione, motivo o fonte. Le più recenti in fondo. Le regole operative che ne
derivano sono in [`CLAUDE.md`](../CLAUDE.md).

1. **2026-11-20 — L'utente invoca i command del workflow.** A fine fase l'agente scrive il prossimo
   command con gli argomenti reali e si ferma. Non usa il tool Skill e non esegue il file del
   command.
2. **2026-11-20 — Basta l'approvazione in chat.** L'utente non scrive commenti di approvazione su
   Linear. L'agente registra ogni approvazione sulla issue con un commento marcato «written by
   Claude Code on the owner's instruction», con decisione e data. Motivo: scrivere i commenti a
   mano rallenta troppo il lavoro.
3. **2026-11-20 — Commit diretti su `main` per il file di ripresa.** È l'unica eccezione al divieto
   di push su `main`: un commit che contiene solo il file di ripresa, con messaggio inglese
   `docs(ripresa): ...`. Registrata su ICH-557; primo commit `2361f8e`. Il punto 7 la estende a
   `memory/`.
4. **2026-11-20 — Convenzioni Trinity (ICH-557, risolta da PR #2).** Branch, worktree e review
   seguono i command Trinity: il testo è in `docs/DEVELOPMENT_WORKFLOW.md` §1 e §4.
5. **2026-11-21 — `RIPRESA.md` diventa `handoff.md`** (commit `879e99e`). Il commit è diretto su
   `main` e tocca anche altri file: eccezione una tantum dell'utente durante il setup. Lo stesso
   giorno l'hook `SessionStart` smette di iniettare il file e lo indica soltanto (commit
   `315a842`).
6. **2026-11-22 — `hindsight.config.json` resta fuori dal repository** ed è in `.gitignore` (OQ-2
   di ICH-588): è un file locale. Superata il 2026-11-23 dal punto 12.
7. **2026-11-22 — Riordino dei documenti di sessione.** `handoff.md` contiene solo il prossimo
   passo. Storia, decisioni, insidie e punti aperti stanno in `memory/`, con l'indice
   `memory/memory.md`. `CLAUDE.md` contiene solo struttura, ripresa, workflow, regole, memoria e
   chiusura. L'eccezione `docs(ripresa)` copre ora `handoff.md` e `memory/`: il §1 di
   `docs/DEVELOPMENT_WORKFLOW.md` è allineato. Motivo: `handoff.md` accumulava la storia del lavoro
   ed era difficile da usare. Il riordino è un commit diretto su `main`, eccezione una tantum
   dell'utente. Il testo di governance che ne risulta ha l'identificatore `2.11-draft` (punto 9).
8. **2026-11-22 — Lingua.** Scelta dell'utente: due label di progetto separano le lingue. `lang:it`
   mette in italiano issue e commenti su Linear; `git:en` mette in inglese commit, PR e commenti
   sulla PR. Le regole stanno nella sezione «Lingua» della skill `linear` di Trinity (commit
   `48afcfe`). Motivo: scegliere in modo separato la lingua delle issue e quella di GitHub. Anche i
   messaggi dei commit `docs(ripresa)` restano in inglese. `CLAUDE.md`, `handoff.md`, `memory/`,
   `docs/` e `README.md` sono in italiano (i documenti dal punto 15). Le issue già chiuse
   (ICH-548…ICH-588) restano in inglese: sono state scritte con la label `lang:en`, che il
   progetto non ha più. Il cambio è entrato con il commit diretto
   su `main` `bffbbd7`, su istruzione dell'utente.
9. **2026-11-23 — Governance `2.11-draft`.** Una review GPT dei documenti di sessione ha trovato
   che `2.10-draft` indicava due testi diversi, contro il §12 di `docs/DEVELOPMENT_WORKFLOW.md`.
   Scelta dell'utente: il testo con il riordino, l'eccezione `memory/`, la lingua e le correzioni
   della review ha l'identificatore `2.11-draft`, anche nelle righe di stato dei quattro documenti
   di baseline che lo citano. `2.10-draft` indica il testo fino al commit `990819a`; le issue
   chiuse restano fissate alla loro versione. Le correzioni delle review GPT e Fable sono entrate
   con un solo commit diretto su `main`, su istruzione dell'utente. I commit già pubblicati
   `5ad5099`, `049af9d` e `bffbbd7` portano ancora `2.10-draft`: il loro testo è intermedio.
10. **2026-11-23 — Workflow completo.** Scelte dell'utente dopo la stessa review: la catena dei
    command comprende `2_work-simplify` e `2_work-verify` (facoltativo); le due modalità di
    `3_independent-review` avviano entrambe un subagente (`hard` Fable, `soft` Sonnet);
    `issue-cycle` si propone solo dopo CP02, per una sola issue, e CP05 si controlla a parte. Il
    testo è in `CLAUDE.md` e nel §4 di `docs/DEVELOPMENT_WORKFLOW.md`.
11. **2026-11-23 — Hook `SessionStart` invariato.** L'hook di `.claude/settings.json` indica
    `$CLAUDE_PROJECT_DIR/handoff.md`. In una sessione avviata dentro il worktree di una issue
    indicherebbe la copia ferma al punto in cui è nato il branch (finding N10 della review Fable).
    Scelta dell'utente: lasciare l'hook com'è, perché le sessioni partono dalla root e `CLAUDE.md`
    dice di leggere `handoff.md` solo da `<repo-root>`. Superata il 2026-11-23 dal punto 14.
12. **2026-11-23 — Configurazione condivisa tra le macchine.** Scelta dell'utente:
    `hindsight.config.json` entra in Git, e il contenuto di `.claude/settings.local.json`
    (`enabledMcpjsonServers` con `context7`) passa in `.claude/settings.json`. Motivo: i due file
    servono anche sulle altre macchine. Prima del commit il controllo non ha trovato segreti. Il
    repository è pubblico: in questi file non vanno mai segreti o dati personali.
    `.claude/settings.local.json` resta in `.gitignore` per le impostazioni di una sola macchina.
    Il cambio è solo di configurazione: `CLAUDE.md` e `docs/` non cambiano, quindi la governance
    resta `2.11-draft`. Commit diretto su `main`, su istruzione dell'utente.
13. **2026-11-23 — Il reviewer indipendente non usa Hindsight; governance `2.12-draft`.** Scelta
    dell'utente: il reviewer non usa Hindsight in nessun modo e legge solo la memoria in file nel
    suo worktree di review, come ipotesi da controllare sul codice. I file di memoria che la PR
    cambia fanno parte del changeset. Motivo: Hindsight non garantisce che il reviewer scarti le
    memorie sulla PR in review. In Trinity la regola sta nel corpo di `agents/reviewer.md`
    (commit `af2072b`, `f77d009` ed `e85f52b`): in Claude Code 2.1.330 una skill precaricata con
    `skills:` non si può nascondere alla sessione principale. La review Fable ha mostrato che il
    divieto esplicito serve, perché il reviewer può arrivare a Hindsight con la skill e `curl`. In
    Ethereal la regola sta in §4, §7 e §13 di `docs/DEVELOPMENT_WORKFLOW.md`, in
    `docs/specs/SESSION_CONTINUITY.md` e nella sezione «Memoria» di `CLAUDE.md`. Commit diretto su
    `main` `62604aa`, su istruzione dell'utente, dopo una review Fable senza finding Critical o
    High. `2.11-draft` indica il testo fino al commit `02097a2`.
14. **2026-11-23 — L'hook `SessionStart` rimanda a «Ripresa del lavoro».** Il commit `02097a2`,
    fatto dalla sessione di notcursesruby su richiesta dell'utente (lo dice quella sessione),
    cambia il testo dell'hook: non fa più leggere `handoff.md` ed eseguire il prompt, ma rimanda
    alla sezione «Ripresa del lavoro» di `CLAUDE.md`. Motivo, dal messaggio del commit: il prompt
    di `handoff.md` saltava i controlli obbligatori che la sezione chiede prima di agire.
    Condizione e matcher dell'hook non cambiano. `CLAUDE.md` descrive l'hook nuovo dal commit
    `62604aa`.
15. **2026-11-23 — Documenti in italiano.** Scelta dell'utente: tutti i documenti del repository
    passano dall'inglese all'italiano, e le regole che li vogliono in inglese cambiano. Commit, PR
    e commenti sulla PR restano nella lingua della label `git:` del progetto Linear (oggi
    `git:en`, inglese): per questo `.github/pull_request_template.md` resta in inglese. Cambia
    il punto 8 per i documenti. Il perimetro tradotto è `docs/` (ADR compresi), `README.md` e,
    su richiesta dell'utente dopo la review, `.claude/rules/context7.md`; la regola sta nel punto
    «Lingua» della sezione «Regole» di `CLAUDE.md`. Trinity non cambia: la sua regola sulla
    lingua (skill `linear`, sezione «Lingua») copre solo issue e Git, e nessun command, skill o
    agente di Trinity vuole i documenti in inglese. Il testo che ne risulta è la
    governance `2.13-draft`; `2.12-draft` indica il testo fino al commit `ea7acaa`. Eccezione a
    §12 di `docs/DEVELOPMENT_WORKFLOW.md`, scelta dell'utente: commit diretto su `main` senza
    issue e senza PR, dopo una review Fable senza finding Critical o High (4 Medium e 13 Low,
    corretti tranne quello sotto). La traduzione di `.claude/rules/context7.md` chiude il finding
    F-16. Resta aperto: alcune coppie di termini non sono ancora allineate tra i file (F-08, Low).
16. **2026-11-23 — Commenti nel codice in inglese.** Scelta dell'utente: i commenti nel codice
    seguono la label `git:` del progetto Linear, come commit e PR; con `git:en` sono in inglese.
    Motivo: il codice viaggia con commit e PR, e gli identificatori C e le API delle librerie
    sono in inglese. Prima nessuna regola, né in Ethereal né in Trinity, copriva i commenti nel
    codice. La regola sta nel punto «Lingua» della sezione «Regole» di `CLAUDE.md`; vale dal
    primo codice, M0-04. Commit diretto su `main`, su istruzione dell'utente. La governance resta
    `2.13-draft` per scelta dell'utente: la regola copre un caso nuovo e non cambia obblighi
    esistenti. `2.13-draft` indica quindi il testo dei commit `944b51b` e di questo commit.
17. **2026-11-28 — Il progetto AgentMux diventa Ethereal.** Scelta dell'utente. Negli
    identificatori il nome è `Ethereal` con la maiuscola: repository GitHub `ichelema/Ethereal`,
    bank Hindsight `Ethereal`, tag `repo:Ethereal`, progetto Linear «Ethereal». Lo shim di
    Hindsight ricava il bank dal nome del remote `origin` e mantiene la maiuscola. La cartella
    diventa `20261120_ethereal`. Cambiano anche il marcatore `agentmux.handoff.v1` →
    `ethereal.handoff.v1` e `.agentmux-local/` → `.ethereal-local/`; i componenti `agentd` e
    `agentctl` restano invariati. Le issue Done conservano titoli e testi storici con il nome
    vecchio, e i loro checkpoint usano il marcatore vecchio. Commit diretto su `main`, su
    istruzione dell'utente; la governance passa a `2.14-draft`.
18. **2026-11-28 — Quando consultare la memoria; governance `2.15-draft`.** Scelta dell'utente,
    dopo l'analisi dei transcript. In notcursesruby (69 sessioni dal 2026-11-13) il `recall`
    c'è in 12 delle 29 sessioni con `2_work-issue`, e 55 domande all'utente su 68 arrivano
    senza `recall` né letture di `memory/`. In Ethereal (10 sessioni) nessuna delle ultime 3 fa
    un `recall`. In nessuno dei due progetti `reflect` è mai stato usato. La sezione «Memoria»
    di `CLAUDE.md` ha ora la sottosezione «Quando consultare la memoria»:
    - blocco «Memoria consultata» quando si presenta il piano per CP02 e in `2_work-issue`;
    - `memory/decisioni.md`, pagina «Decisions» e `recall` prima di una domanda all'utente, ma
      non per le approvazioni;
    - `memory/insidie.md`, `memory/punti-aperti.md` e `recall` prima del primo tentativo di
      correzione di un fallimento inatteso;
    - pagine lette con `search_pages` e `get_page`;
    - `reflect` solo per modifiche di architettura e ADR.

    Il blocco «Memoria consultata» non va nel piano su Linear, perché il reviewer indipendente
    legge il piano e non deve ricevere fatti di Hindsight (punto 13). §7 di
    `docs/DEVELOPMENT_WORKFLOW.md` rimanda alla sottosezione. In Trinity `search_pages` e
    `get_page` sono nell'allowlist MCP dal commit `ed31283`. `get_mental_model` ne è uscito con
    il commit `4f51cfd`: restituisce anche il `reflect_response`, circa 25.000 caratteri per una
    pagina di 3.000, e le pagine pinned le inietta già l'hook. Eccezione a §12 di
    `docs/DEVELOPMENT_WORKFLOW.md`, scelta dell'utente: commit diretto su `main` senza issue,
    senza PR e senza review. `2.14-draft` indica il testo fino al commit `5b1130c`.
19. **2026-12-01 — L'esempio di checkpoint non nomina un modello; governance `2.16-draft`.**
    Scelta dell'utente. L'esempio YAML di `docs/specs/SESSION_CONTINUITY.md` aveva `opus` in
    `branch` e `worktree`: ora ha `<model>`, come i comandi di `CLAUDE.md`. In altri progetti un
    suffisso `opus` scritto nei file di ripresa faceva proporre `opus` anche alle sessioni su
    Fable. Il suffisso è solo un'etichetta nel nome di branch e worktree: non sceglie il modello
    che esegue il lavoro. Eccezione a §12 di `docs/DEVELOPMENT_WORKFLOW.md`, scelta dell'utente:
    commit diretto su `main` senza issue, senza PR e senza review. `2.15-draft` indica il testo
    fino al commit `7225962`.
20. **2026-12-04 — I command del workflow non hanno più `<model>`; governance `2.17-draft`.**
    Scelta dell'utente. Trinity ha tolto l'argomento `<model>` dai command del workflow (commit
    `e13ac18`): l'etichetta non sceglieva il modello e in 3 PR su 25 non corrispondeva al modello
    reale. Branch e worktree si chiamano solo con gli issue ID (`improvments/ICH-XXX`,
    `improvments+ICH-XXX`). `CLAUDE.md`, §1 e §4 di `docs/DEVELOPMENT_WORKFLOW.md` e l'esempio
    YAML di `docs/specs/SESSION_CONTINUITY.md` seguono la nuova sintassi. Eccezione a §12 di
    `docs/DEVELOPMENT_WORKFLOW.md`, scelta dell'utente: commit diretto su `main` senza issue, senza
    PR e senza review. `2.16-draft` indica il testo fino al commit `d068ade`.
21. **2026-12-04 — I reviewer sono descritti come in Trinity; governance `2.18-draft`.**
    Scelta dell'utente. `CLAUDE.md` e §4 di `docs/DEVELOPMENT_WORKFLOW.md` descrivevano i reviewer
    di prima: `3_independent-review` su Fable o Sonnet e il worktree `review+<base-name>-fable` di
    `4_review-fix-loop`. Ora lo step 3 usa `litellm-bridge:reviewer` su GPT (`hard`: effort
    `xhigh` e verify su Opus; `soft`: effort `high` e verify su Sonnet), con un solo ripiego su
    `trinity:reviewer` (Opus); lo step 4 usa `trinity:reviewer` su Opus e `litellm-bridge:reviewer`
    su GPT, sui worktree `review+<base-name>-opus` e `review+<base-name>-gpt`. Dentro
    `issue-cycle review` il worktree di review lo rimuove il coordinatore allo step 5, non il
    subagente. Eccezione a §12 di `docs/DEVELOPMENT_WORKFLOW.md`, scelta dell'utente: commit
    diretto su `main` senza issue, senza PR e senza review. `2.17-draft` indica il testo fino al
    commit `8ceb3d6`.
22. **2026-12-04 — Build di M0-04 (ICH-644).** Scelte dell'utente nella spec `spec-r1` (OQ-1…OQ-6),
    nel piano `plan-r1` e nei fix delle review; fonte: i commenti di approvazione su ICH-644. Il
    testo vive in `CMakeLists.txt`, `CMakePresets.json` e `docs/TOOLCHAIN.md`.
    - Toolchain: distribuzione supportata solo Arch Linux x86_64. `docs/TOOLCHAIN.md` registra le
      versioni controllate dall'ultima build; una versione diversa è «non controllata».
      `cmake_minimum_required` è uguale alla versione di CMake controllata (`4.5`), così nessun
      minimo resta senza build (vincolo 6 di `docs/ARCHITECTURE.md`). Il pin per la CI e le altre
      distribuzioni arrivano con M0-06. Alternativa scartata: minimo `3.24` non controllato.
    - C17 ISO senza estensioni GNU (`CMAKE_C_EXTENSIONS OFF`, `-std=c17`). La issue che usa per
      prima POSIX (M1, API PTY) dichiara le macro di feature test. Alternativa scartata:
      `-std=gnu17`, che fa entrare le estensioni GNU senza una scelta esplicita.
    - Preset `clang` (principale) e `gcc` (secondario), generatore Ninja, build in
      `build/<preset>`, warning come errori nei preset.
    - Eseguibili minimi: `--version` stampa `<nome> <versione di project()>` (versione iniziale
      `0.0.0`) ed esce con 0; ogni altra invocazione è un errore d'uso (exit 2, anche se stderr
      non si scrive); una scrittura fallita su stdout esce con 1. I due `main` ignorano
      `SIGPIPE` (fix del finding F-01 del ciclo 1), così una pipe chiusa dà 1 o 2 e non una morte
      per segnale.
    - Clang e Ninja installati dall'agente con `pacman` (OQ-4); prefisso del branch `improvments`.
23. **2026-12-04 — Test di M0-05 (ICH-645).** Scelte dell'utente nella spec (`spec-r1`, poi
    `spec-r2`), nel piano (`plan-r2`) e dopo la review; fonte: i commenti di approvazione e di
    decisione su ICH-645. Il testo vive in `CMakeLists.txt`, `CMakePresets.json`, `tests/`,
    `README.md` e `docs/TOOLCHAIN.md`.
    - OQ-1: i preset `clang` e `gcc` usano `CMAKE_BUILD_TYPE=RelWithDebInfo`.
    - OQ-2: `clang-tidy` resta fuori da M0-05. L'utente crea una issue separata prima di M0-06
      (punto 11 di [punti-aperti.md](punti-aperti.md)).
    - OQ-3: i sanitizer stanno in due preset a parte, `clang-sanitize` e `gcc-sanitize`, con
      `Debug` e l'opzione `ETHEREAL_SANITIZE=ON` (ASan e UBSan, senza recovery).
    - OQ-4: i test della riga di comando eseguono gli eseguibili reali con un driver CMake
      (`tests/cli_case.cmake`), senza framework di terze parti.
    - OQ-5: due test di controllo permanenti provano che i sanitizer sono attivi; esistono solo
      nei preset `*-sanitize`.
    - OQ-6: prefisso del branch `improvments`.
    - `spec-r2`: il caso «stdout pieno» chiede anche stderr vuoto, perché un report dei
      sanitizer esce con lo stesso exit code 1 (insidia 11).
    - Review: l'utente ha fatto fixare tre finding (F-01, F-02, F-03) e ha rinviato F-04 a M0-06
      (punto 10 di [punti-aperti.md](punti-aperti.md)). Motivo del rinvio: un fix nel build
      cambia il disegno approvato.
    - CP05: l'utente ha deciso il merge dell'head `21192f1` senza un secondo ciclo di review.
      La review copriva `2e603c5`; i due commit non recensiti toccano solo `tests/`. È una
      deviazione accettata da AC-13, valida solo per questa PR.
24. **2026-12-10 — Tre sessioni per issue, separate da due riavvii.** Scelta dell'utente. Motivo:
    una sola sessione per tutti i gate riempiva il contesto; con ICH-686 l'utente ha visto circa
    244k token prima dello sviluppo. Sessione 1: `0_create-issue`, CP01 e CP02. Sessione 2:
    worktree, `2_work-issue` (CP03), `2_work-simplify` e, se invocato, `2_work-verify`.
    Sessione 3: review, CP05, merge e CP06. Alla fine delle sessioni 1 e 2 l'agente esegue
    «Chiusura della sessione» e chiede all'utente di riavviare Claude Code, non `/clear`:
    l'utente vuole che partano tutti gli hook di avvio. Con `issue-cycle` la sessione 2
    contiene anche la review. Il testo vive in «Workflow» e «Chiusura della sessione» di
    `CLAUDE.md` (commit `bf0a057`); dal commit `b204938` il passo 6 della chiusura fa scrivere
    in `handoff.md` il numero della sessione successiva. Commit diretti su `main`, su
    istruzione dell'utente; la governance resta `2.18-draft`, come per i commit `docs(claude)`
    dal 2026-12-05.
25. **2026-12-10 — Milestone su Linear, assegnate per scopo.** Scelte dell'utente. Il progetto
    Linear Ethereal ha le milestone M0–M6 di `docs/ARCHITECTURE.md`, senza data; prima non ne
    aveva. `0_create-issue` mostra e imposta la milestone il cui scopo contiene il deliverable;
    il lavoro trasversale (governance, tooling, documenti di processo) va nella milestone più
    bassa non ancora completata (oggi M0). `docs/ARCHITECTURE.md` resta la fonte: una issue che
    cambia la tabella aggiorna anche Linear. Assegnate il 2026-12-10 anche le issue esistenti:
    M0 a ICH-548, ICH-557, ICH-558, ICH-559, ICH-566, ICH-588, ICH-644, ICH-645 e ICH-686; M3 a
    ICH-613, perché la variante di Notcurses serve alla prima issue di M3 (punto 8 di
    [punti-aperti.md](punti-aperti.md)). La regola vive in «Workflow» di `CLAUDE.md` (commit
    `acda00a`, diretto su `main` su istruzione dell'utente; governance `2.18-draft`).
26. **2026-12-11 — Analisi statica di M0-05b (ICH-686).** Scelte dell'utente; fonte: i commenti
    di approvazione su ICH-686. Il testo vive in `.clang-tidy`, `CMakePresets.json`,
    `CMakeLists.txt`, `tests/nolint_check.cmake` e nella sezione «Analisi statica» di `README.md`
    (PR #6, mergiata dall'utente il 2026-12-11 in `38e778b`).
    - `spec-r1` (2026-12-10): otto gruppi di check meno quattro esclusioni; un warning blocca la
      build (`WarningsAsErrors: '*'`); clang-tidy solo nel preset `clang`, spento in
      `clang-sanitize` con un valore vuoto; prefisso `improvments`.
    - Dopo il ciclo 1 di review l'utente ha scelto di correggere subito tutti i finding, anche
      i Low, con una revisione della spec invece di rinviarli: `spec-r2` e `plan-r2`
      (2026-12-11). Quinta esclusione `misc-include-cleaner` (398 check); `--config-file` nel
      preset; `.clang-tidy` in `OBJECT_DEPENDS`; test CTest `lint.nolint-named`, che ammette solo
      `NOLINTNEXTLINE(<check>)` con nomi espliciti. Il perimetro si è allargato a
      `CMakeLists.txt` e a `tests/` con la sua approvazione.
    - L'utente ha avviato il ciclo 1 di review nella sessione 2, prima del riavvio previsto dal
      punto 24.
    - Cicli 2 e 3 (2026-12-11): l'utente ha fatto correggere ogni volta tutti i finding, dentro
      `plan-r2`. Per R3-01 (un glob scritto male in `.clang-tidy` non dà errore) solo il README
      è cambiato: un passo `--verify-config` nella build era fuori dal piano.
    - Dopo il ciclo 3 l'utente ha fatto il merge dell'head `6fc87de`, con i fix del ciclo 3 non
      recensiti, senza un quarto ciclo: eccezione al §4 di `docs/DEVELOPMENT_WORKFLOW.md`,
      registrata nel commento «Eccezione del proprietario» su ICH-686.
27. **2026-12-11 — Reviewer di ripiego quando Fable è al limite di quota.** Scelta dell'utente
    nel ciclo 2 di ICH-686, applicata anche al ciclo 3. Il reviewer Fable di
    `3_independent-review` si è fermato alla prima chiamata per il limite di quota (azzeramento
    alle 14:00, 13 ore dopo), senza creare il worktree: il ciclo non conta. L'utente non ha
    voluto aspettare: la review è stata rifatta con `litellm-bridge:reviewer` e
    `[litellm-model: claude-gpt-6-2-sol-high]`, con lo stesso prompt e il verify del modo
    scelto (`claude-deepseek-flash` per `soft`). Prima del ripiego prova comunque Fable, come
    chiede il command.
28. **2026-12-11 — Done al merge resta.** Scelta dell'utente: al merge della PR la issue va in
    Done, come fa oggi l'integrazione GitHub di Linear. Motivo: la regola «merge → Done» è del
    team ICH (regola `eb683d6d`) e vale per tutti i 14 progetti del team; con In Review le issue
    degli altri progetti resterebbero ferme dopo il merge. In Ethereal lo slot lo libera
    comunque il commento CP06, e la ripresa ritrova una PR mergiata senza CP06. Scartate: la
    regola del team su In Review e un team Linear separato per Ethereal (cambia il prefisso
    `ICH-`). Il testo è allineato nel commit `115cc0a` (Definition of Done e riga CP06 di §2 di
    `docs/DEVELOPMENT_WORKFLOW.md`, passo 4 della chiusura in `CLAUDE.md`), diretto su `main`
    senza issue su istruzione dell'utente: governance `2.19-draft`. `2.18-draft` indica il testo
    fino al commit `9790558`.
29. **2026-12-13 — Argomenti dei command di review.** Scelta dell'utente in Trinity: i preset
    `hard` e `soft` non esistono più. `3_independent-review` vuole sempre `model=` e `verify=`
    (l'ex `soft` è `model=fable-high verify=deepseek`, l'ex `hard`
    `model=fable-xhigh verify=gpt-sol-high`); `4_review-fix-loop` accetta `round=` (da 1 a 5),
    `model=`, `model2=` e `lastcheck=` facoltativi. Il ripiego del punto 27 non chiede più un
    lancio a mano: basta `model=gpt-sol-high verify=deepseek`. Il testo è allineato nel commit
    `401621c` (§4 di `docs/DEVELOPMENT_WORKFLOW.md`; passo 4, controllo CP05 e regola della review
    in `CLAUDE.md`), diretto su `main` senza issue su istruzione dell'utente: governance
    `2.20-draft`. `2.19-draft` indica il testo fino al commit `51b6ad1`.
30. **2026-12-13 — Rilascio con `git bumpversion` e `CHANGELOG.md`.** Scelta dell'utente in
    Trinity, uguale per tutti i suoi progetti: le voci del changelog si scrivono nella PR, in
    `[Unreleased]`, e non si generano dai commit; il numero lo propone lo script dai tipi dei
    commit e lo conferma l'utente; il tag nasce solo al rilascio; ogni rilascio ha una GitHub
    Release; i titoli delle sezioni sono in inglese. In Ethereal la versione resta solo in
    `CMakeLists.txt`, e bump e pubblicazione li lancia l'utente dal terminale, perché l'agente non
    fa push su `main`. `CHANGELOG.md` e la sezione «Rilascio» di `CLAUDE.md` sono nel commit
    `222fe0e`, diretto su `main` senza issue su istruzione dell'utente. Il testo di
    `docs/DEVELOPMENT_WORKFLOW.md` non cambia (§10 resta la policy): la governance resta
    `2.20-draft`.
31. **2026-12-22 — La velocità è il tratto distintivo di Ethereal.** Scelta dell'utente: Ethereal
    deve distinguersi dagli altri multiplexer perché è estremamente veloce. Le regole sono in
    `spec-r4` di ICH-815 (M0-05c), con il piano `plan-r5` (A0), approvati il 2026-12-22; misure e
    proposte sono nel punto 13 di [punti-aperti.md](punti-aperti.md).
    - Soglie relative sulla stessa macchina: latenza p50 al massimo 1,10 volte tmux, throughput
      almeno 0,90 volte Zellij, sulla mediana di almeno 5 prove alternate. Scartate: soglie
      assolute, che cambiano con l'hardware; tolleranza zero, che fallisce per il rumore.
    - Da M3 una soglia mancata blocca la chiusura della milestone, salvo un'eccezione scritta
      dell'utente. Blocca anche una misura mancante (`plan-r2`), altrimenti una milestone si
      chiude senza che nessuno lanci il benchmark. Scartati: solo obiettivo; blocco solo del
      rilascio.
    - Tra latenza e throughput vince la latenza: l'eco di un tasto non si ritarda per raggruppare
      l'output.
    - Le versioni di tmux e Zellij si fissano per ogni milestone, da M1 (`plan-r2`): M0 non ha
      misure. Scartate: sempre le ultime installate; fissate una volta sola in M1.
    - Soglie solo in locale, non su SSH, e a sessione ferma: la latenza sotto carico si registra
      senza soglia. Eco predittivo (M5) e compressione dello scrollback (M6) sono facoltativi.
    - La issue si fa prima di M0-06, perché cambia solo documenti.
  - Dopo la review (2026-12-22): l'eccezione a una soglia mancata si scrive sulla issue che registra
    le misure usate per chiudere la milestone, che è una sola, e vale solo per quella milestone
    (OQ-4). Un aggiornamento sincronizzato (modo 2026) chiesto dal programma può trattenere solo
    l'eco del pane di quel programma, entro un limite che fissa la spec di M2 (OQ-5). Scartati:
    issue dedicata a ogni eccezione; eco che vince sempre; rinvio alle spec di M2 e M3.
  - L'utente ha fatto correggere tutti i finding dei tre cicli, anche i Low, ogni volta con una
    nuova revisione di spec e piano. Dopo il ciclo 3 ha accettato l'head `c5ff5f2` senza review:
    eccezione valida solo per la PR #7 (commento «Eccezione del proprietario» su ICH-815).
