# ADR-0003 — Modello dei thread di `agentd`: un solo ciclo `epoll` con sessioni isolate

**Stato:** Accettato — approvazione del proprietario con ICH-864 (M1-01), specifica approvata il 2026-12-29, in vigore dal merge del proprietario.

## Contesto

`docs/ARCHITECTURE.md` lasciava aperto il modello dei thread di `agentd` (domanda 7). Il modello decide come il daemon avvia i processi figli, ne raccoglie l'uscita e divide il tempo tra le sessioni: va fissato prima di scrivere il codice dei PTY. Le soglie di velocità e la priorità della latenza sono in `docs/REQUIREMENTS.md`, «Prestazioni».

In questo documento «misurato» rimanda alle prove del 2026-12-29, che stanno fuori dal repository. Una man page o un documento citato è la fonte del fatto che accompagna. «Stimato» è un ragionamento senza misura.

Un prototipo ha confrontato i modelli in una sola serie, con quota di 4096 byte e 5 prove per caso. L'eco è la mediana dei p50 del tempo tra un tasto e la sua eco. Il throughput è la mediana della somma di tutte le sessioni.

| Modello | Eco, nessuna sessione al massimo | Eco, 1 al massimo | Eco, 3 al massimo | Throughput, 3 al massimo |
|---|---|---|---|---|
| **Un thread, una quota di una sola sessione a ogni giro (R3)** | 0,089 ms | 0,161 ms | 0,314 ms | 46 MiB/s |
| Un thread, tutte le sessioni pronte a ogni giro | 0,094 ms | 0,177 ms | 0,635 ms | 46 MiB/s |
| Un thread di I/O e un worker | 0,125 ms | 0,166 ms | 0,394 ms | 44 MiB/s |
| Un thread di I/O e 4 worker | 0,115 ms | 0,179 ms | 0,334 ms | 47 MiB/s |
| Un thread per sessione | 0,091 ms | 0,088 ms | 0,157 ms | 106 MiB/s |

**Limiti delle misure:** macchina virtuale con 4 CPU e altro carico, parser di prova al posto di `libghostty-vt`, nessun client reale (il client è un thread del prototipo), al massimo 4 sessioni. I numeri confrontano i modelli tra loro e non prevedono la velocità di Ethereal.

## Decisione

Il **ciclo** è un thread con la sua istanza `epoll` e le sessioni che gli sono assegnate. L'**input** sono i byte che un client manda a un programma. L'**output** sono i byte che un programma scrive sul PTY.

- **R1. Modello.** Un solo thread con un ciclo `epoll` gestisce PTY, IPC e processi figli di tutte le sessioni.
- **R2. Confine della sessione.** Master, pidfd, stato del terminale e coda di input appartengono a una sessione, e li tocca solo il ciclo a cui la sessione è assegnata. Il resto del codice raggiunge la sessione con un ID, mai con un puntatore; l'ID di una sessione chiusa non trova nessuna sessione. Così in futuro le sessioni si possono dividere tra più cicli uguali, senza riscrivere le regole su stato, avvio e uscita dei figli.
- **R3. Turni.** Ogni giro del ciclo ha due passi, in quest'ordine:
  1. **eventi e input:** il ciclo gestisce gli eventi pronti (comandi dei client, uscita dei processi, connessioni, scadenze) e sposta verso il PTY al massimo una quota di input per ogni sessione che ne ha;
  2. **output:** il ciclo legge al massimo una quota di output, da una sola sessione.

  Le sessioni con output pronto si alternano. Una sessione entra in fondo alla fila quando diventa pronta. Dopo la lettura ci torna solo se la lettura si è fermata alla quota; dopo `EAGAIN` o `EIO` esce dalla fila finché non torna pronta. Le quote sono in byte, e quella di input può essere diversa da quella di output. Quando la coda di input della sessione è vuota e il PTY accetta byte, tra l'arrivo di un tasto e la sua consegna il ciclo legge al massimo una quota di output. L'attesa comprende anche gli eventi e l'input delle altre sessioni. Negli altri casi il tasto aspetta il proprio turno nella coda. La precedenza alla sessione che ha appena ricevuto input la decide la issue del ciclo `epoll`, con una misura.
- **R4. Nessun blocco.** Il ciclo non esegue operazioni che possono bloccare, e non gira a vuoto su un evento che non può ancora consumare. La coda di input di ogni sessione ha un limite in byte. Quando la coda è piena, `agentd` smette di accettare input per quella sessione e non scarta byte in silenzio: se la sessione finisce con input ancora in coda, `agentd` lo dice al client. I comandi sulla sessione, come chiusura e resize, non passano dalla coda. Le altre sessioni continuano.
- **R5. Avvio dei figli.** Tra `fork` ed `execve` il figlio chiama solo funzioni async-signal-safe. Ogni descrittore che `agentd` crea nasce close-on-exec, nella stessa chiamata che lo crea. All'avvio `agentd` rende close-on-exec i descrittori ereditati oltre 0, 1 e 2. Così il programma eredita solo 0, 1 e 2. Il programma parte con ogni segnale al comportamento predefinito e nessun segnale bloccato.
- **R6. Uscita dei figli.** Il ciclo osserva un pidfd per sessione e raccoglie solo quel processo. Nessun altro punto del programma raccoglie i figli. Se il pidfd non si può creare o osservare, la sessione non nasce: il ciclo termina il figlio, poi prova a raccogliere solo quel PID, senza bloccarsi e a intervalli brevi, finché ci riesce.
- **R7. Chiusura del PTY.** Quando esce il processo principale della sessione, `agentd` legge l'output rimasto entro un limite di byte e un limite di tempo, poi chiude il PTY. Non aspetta i job in background e non li termina.
  - **Segnale di fine:** solo il pidfd dice che il processo è uscito. Un `EIO` del master prima dell'uscita vuol dire che nessun processo tiene aperto il terminale: la sessione resta aperta, e l'output che arriva se il terminale si riapre si legge.
  - **Fine della lettura:** all'uscita del processo la sessione entra in fondo alla fila, se non c'è già, anche senza output pronto. La lettura segue poi i turni di R3 e finisce al primo di questi eventi: il master non ha altri byte da leggere in quel momento (`EAGAIN` o `EIO`), i byte letti dopo l'uscita raggiungono il limite di byte, il tempo dall'uscita raggiunge il limite di tempo.
  - **Valori:** il limite di byte è almeno la capacità del PTY (misurato: fino a 22510 byte ancora da leggere dopo l'uscita; il valore cambia con la dimensione delle scritture, quindi serve un margine). Il limite di tempo basta a leggere il limite di byte anche quando tutte le sessioni scrivono al massimo. Così l'output che il processo principale ha scritto prima di uscire non si perde, e i limiti fermano solo un job che continua a scrivere.
  - **Dopo la chiusura:** l'output che un job scrive si perde, e la sua scrittura fallisce.
- **R8. Riapertura.** La decisione si riapre se, in M2 o dopo, vale almeno una di queste condizioni:
  - il throughput di un pane è sotto 0,90 volte quello di Zellij **e** il thread del ciclo usa almeno l'85% di un core durante la prova;
  - l'eco p50 di un tasto, con un solo altro pane che scrive al massimo, supera 1,10 volte quella di tmux nella stessa condizione.

  Finché il client interattivo non esiste, un pane è una sessione, misurata come dice la spec del benchmark di M1. Il criterio riapre l'ADR e non blocca una milestone: le soglie che bloccano restano quelle di `docs/REQUIREMENTS.md`.

### Interfacce Linux

Provate il 2026-12-29 con `-std=c17 -D_GNU_SOURCE`, kernel 7.3.9 e glibc 2.44. `_GNU_SOURCE` copre tutta la tabella e serve solo per `ptsname_r` e `close_range`. «Kernel» è la versione minima, quando la man page la indica.

| Regola | Interfaccia | Kernel | Macro richiesta | Nota |
|---|---|---|---|---|
| R3, R4 | `epoll_create1(2)` | 2.6.27 | nessuna | con `EPOLL_CLOEXEC` |
| R3, R4, R6, R7 | `epoll_ctl(2)`, `epoll_wait(2)` | 2.6 | nessuna | dopo un `EIO` il master resta pronto: con `EPOLLET` il ciclo non gira a vuoto e vede la riapertura del terminale (misurato) |
| R3, R4, R7 | `read(2)`, `write(2)` | non indicato | nessuna | sul master, fino a `EAGAIN`, a `EIO` o alla quota |
| R5 | `close_range(2)` con `CLOSE_RANGE_CLOEXEC` | 5.11 | `_GNU_SOURCE` | all'avvio di `agentd`, da 3 in su: i descrittori ereditati restano aperti in `agentd` e non arrivano ai programmi (misurato) |
| R5 | `posix_openpt(3)` | non indicato | `_XOPEN_SOURCE` ≥ 600; ≥ 700 con `O_CLOEXEC` | la pagina elenca `O_RDWR` e `O_NOCTTY`; `O_NONBLOCK` e `O_CLOEXEC` (`open(2)`, Linux 2.6.23) funzionano nella stessa chiamata (misurato) |
| R5 | `grantpt(3)`, `unlockpt(3)` | non indicato | `_XOPEN_SOURCE` ≥ 500 | prima di `fork` |
| R5 | `ptsname_r(3)` | non indicato | `_GNU_SOURCE` | prima di `fork`. `ptsname(3)` usa un buffer statico: con due thread ha dato 6 nomi sbagliati su 400000 (misurato) |
| R5 | `fork(2)`, `setsid(2)`, `open(2)`, `dup2(2)`, `close(2)`, `execve(2)`, `_exit(2)` | non indicato | nessuna | `open` dello slave senza `O_NOCTTY` assegna il terminale di controllo; `ioctl` non è nella lista di `signal-safety(7)` |
| R5 | `sigaction(2)`, `pthread_sigmask(3)` | non indicato | `_POSIX_C_SOURCE` ≥ 199506L | `sigprocmask(2)` non è specificata in un processo con più thread |
| R6 | `pidfd_open(2)` | 5.3 | nessuna | il descrittore è sempre close-on-exec; la pagina dice che la glibc non ha un wrapper, ma la 2.44 lo dichiara in `<sys/pidfd.h>` |
| R6 | `waitid(2)` con `P_PIDFD` | 5.4 | `_XOPEN_SOURCE` ≥ 500 oppure `_POSIX_C_SOURCE` ≥ 200809L | con `WEXITED` e `WNOHANG` |
| R6 | `kill(2)`, `waitid(2)` con `P_PID` | 2.6.9 per `waitid` | `_XOPEN_SOURCE` ≥ 500 oppure `_POSIX_C_SOURCE` ≥ 200809L | solo se il pidfd non si può creare o osservare. Subito dopo `kill` il figlio può non essere ancora raccoglibile: serve un altro tentativo (misurato) |

## Conseguenze

- Lo stato di una sessione non ha bisogno di lock, e la precedenza tra input e output la decide R3, non lo scheduler del kernel.
- Il throughput totale di più sessioni è più basso che con un thread per sessione: 46 contro 106 MiB/s nelle prove. Il processo usava al massimo il 40% di un core, quindi la causa non è un core pieno, e le prove non la spiegano. R8 guarda un pane solo, come le soglie di `docs/REQUIREMENTS.md`: non copre questo caso.
- **Limite del kernel:** in modo canonico il kernel scarta i byte di una riga oltre il 4095º, fino al newline, e la `write` sul master riesce lo stesso (`termios(3)`). Di 1 MiB senza newline il programma ha letto 4095 byte, più il newline scritto dopo (misurato). `agentd` non se ne accorge: la garanzia di R4 vale per i byte che `agentd` tiene, non per quelli che il kernel ha accettato.
- `agentd` ignora `SIGPIPE`, e un segnale ignorato resta ignorato dopo `execve` (`signal(7)`). Per R5 `agentd` blocca i segnali prima di `fork`; il figlio ripristina prima le azioni e poi la maschera.
- All'avvio `agentd` riporta `SIGCHLD` al comportamento predefinito, senza `SA_NOCLDWAIT`: un `SIGCHLD` ignorato si eredita con `execve` e fa perdere lo stato di uscita (`waitid(2)`).
- In `agentd` sono vietati `wait()` e ogni `waitpid()` o `waitid()` su più di un processo, perché possono raccogliere il figlio di un'altra sessione. Sono vietati anche `system()` e `popen()`, che avviano e raccolgono figli fuori da R6.
- Un `execve` fallito termina il figlio con `_exit`: la issue dell'avvio decide come distinguerlo da un programma che esce con lo stesso codice.
- `agentd` non è fatto per girare come PID 1 o come subreaper: i job orfani li raccoglie `init` o il subreaper più vicino (`waitid(2)`).
- L'IPC ha bisogno di un controllo di flusso per sessione: senza, un client che incolla in una sessione ferma anche il proprio input per le altre. Il formato resta alla domanda aperta 2 di `docs/ARCHITECTURE.md`.
- I callback di `libghostty-vt` accodano soltanto: girano nel thread che chiama `ghostty_terminal_vt_write()`, e non possono richiamarla sullo stesso terminale. Le risposte del terminale entrano nella coda di input e contano nel suo limite. Cosa fare quando la coda è piena lo decide la domanda aperta 5 di `docs/ARCHITECTURE.md`, in M2. Il thread dei callback e il divieto di rientranza vengono dalla documentazione `tip`, perché la versione non è ancora fissata: vanno ricontrollati in M2.
- Il ciclo espone la durata dei giri e il tempo di CPU del suo thread, che servono a R8.
- Con più cicli, un client può parlare con sessioni di cicli diversi: lo scambio tra i cicli si decide se la scelta si riapre.

## Alternative considerate

- **Un thread di I/O con worker per il parsing.** Scartata: ogni quota di output passa a un altro thread, e nelle prove questo non porta un guadagno (44–47 MiB/s contro 46; eco di 0,334–0,394 ms contro 0,314, con 3 sessioni al massimo). Caso peggiore: il worker è fermo e va svegliato. Dopo 5 ms di pausa, senza attesa attiva, il solo passaggio costa 9,4–10,8 µs di mediana e fino a 152,3 µs di p99 (misurato).
- **Un thread per sessione.** Scartata anche se è la più veloce nelle prove. I thread condividono le connessioni dei client, quindi servono lock, e l'ordine tra input e output lo decide lo scheduler del kernel, non R3. Caso peggiore (stimato): molte sessioni al massimo occupano tutti i core, e il thread che consegna un tasto aspetta il proprio turno senza un limite che `agentd` controlla.
