# Requisiti del prodotto Ethereal — riepilogo

**Stato:** riepilogo di progettazione, parte della baseline di architettura approvata dal proprietario con ICH-588 (M0-03) e aggiornata da ICH-815 (M0-05c), sotto `governance 2.20-draft`; i criteri di accettazione tecnici devono essere elaborati nelle issue e nelle spec approvate su Linear. Le modifiche seguono `docs/DEVELOPMENT_WORKFLOW.md` §3.

## Capacità previste

- Multiplexing di terminale client/daemon su Linux, con un daemon persistente che possiede i PTY.
- Shell interattive e applicazioni di terminale a schermo intero (per esempio Vim) con emulazione VT.
- Interazione locale e remota tramite un unico contratto IPC versionato, con OpenSSH per l'accesso remoto.
- Tab e split lato client, focus dei pane e instradamento dell'input con Notcurses.
- Snapshot e diff dello schermo del terminale trasmessi dal daemon al client; riconnessione dopo la disconnessione del client o di SSH mentre il daemon resta attivo.
- Integrazione facoltativa dello stato degli agent da CLI (Claude Code, Codex, Gemini), incluso OSC 7501 quando è compatibile e verificato.
- Wizard di configurazione e profili di configurazione XDG/TOML; negoziazione indipendente del protocollo tra client e daemon.

## Non-obiettivi nelle milestone iniziali

- Reimplementare o modificare gli interni degli agent da CLI di terze parti.
- Ripristino duraturo di processi e sessioni dopo un crash del daemon, un riavvio o un guasto dell'host.
- Implementare tmux, abduco o dtach come dipendenze per il detach/attach.
- Rilasciare funzionalità di terminale o SSH durante M0.
- Presumere che lo stato OSC rifletta un successo affidabile dell'attività.

## Requisiti trasversali

Privilegio minimo; IPC sicuro; limiti per input e memoria; contratti API espliciti; build del prodotto in C17; test basati sul rischio che combinano mock, PTY reali e integrazione end-to-end; nessun segreto memorizzato nei log o nella memoria dell'AI. Consulta `docs/ARCHITECTURE.md` e `docs/security/THREAT_MODEL.md`.

## Prestazioni

Ethereal deve distinguersi dagli altri multiplexer per la velocità. Le soglie sono relative a tmux e Zellij, misurati sulla stessa macchina:

| Misura | Soglia |
|---|---|
| Latenza: tempo tra un tasto e la sua eco | la mediana dei p50 è al massimo 1,10 volte quella di tmux |
| Throughput: MiB/s nel `cat` di un file di testo da 200 MiB | la mediana è almeno 0,90 volte quella di Zellij |

- **Metodo:** client locale collegato, un pane 200×50, build `Release`. Almeno 5 prove per programma, alternate tra i programmi. Ogni prova di latenza usa almeno 200 tasti, a sessione ferma. Il client interattivo e i pane arrivano in M3: la spec del benchmark di M1 dice cosa si misura in M1 e M2.
- **Versioni:** le versioni di tmux e Zellij si registrano in `docs/TOOLCHAIN.md` all'inizio di ogni milestone, da M1, e non cambiano fino alla sua chiusura. Per questi due programmi la versione registrata è un vincolo: il benchmark usa quella, anche se il sistema ne ha una più recente.
- **Blocco:** da M3 una milestone non si chiude se Ethereal non rispetta una soglia o se la misura manca, salvo un'eccezione scritta del proprietario. Le misure usate per chiudere la milestone si registrano tutte su una sola issue: l'eccezione si scrive lì e vale solo per quella milestone. Se quella issue non esiste, si crea. In M1 e M2 le misure si registrano e non bloccano.
- **Priorità:** se latenza e throughput sono in conflitto, vince la latenza. L'eco di un tasto non si ritarda per raggruppare l'output. Fa eccezione un aggiornamento sincronizzato (modo 2026) chiesto dal programma: può trattenere solo l'eco del pane di quel programma, entro un limite di tempo che fissa la spec di M2.
- **Limiti:** la velocità non riduce la validazione, i limiti di input e memoria o l'output conservato nello scrollback. Saltare gli stati intermedi vale solo per il disegno.
- **Senza soglia:** la latenza sotto carico, cioè mentre un altro pane scrive, si misura e si registra. Su SSH le soglie non valgono.
- **Voci facoltative:** una milestone si può chiudere senza le voci che `docs/ARCHITECTURE.md` segna come facoltative.
