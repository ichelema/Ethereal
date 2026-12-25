# Bootstrap graduale di M0 e pilota controllato

**Stato:** ICH-837 (M0-07) è l'ultima issue di M0. M0 è completata solo quando su quella issue esiste il commento di chiusura CP06: il merge da solo non basta. GitHub (`ichelema/Ethereal`) e Linear (team ICH, progetto Ethereal) sono predisposti; la CI e la protezione di `main` esistono da ICH-836 (M0-06), con i limiti di `docs/DEVELOPMENT_WORKFLOW.md` §9.

## Prerequisiti (di responsabilità umana)

**Nota storica:** questa sezione descrive le scelte prese prima di M0 e non dà più istruzioni.

Approvare i documenti seed e l'architettura del progetto; predisporre e autorizzare GitHub e Linear; stabilire le credenziali degli agenti e i confini dei permessi; stabilire l'ambiente del reviewer indipendente; confermare quali controlli e quale automazione si possono davvero imporre con un controllo tecnico (enforcement). Il repository seed non può dichiarare un gate di review né la protezione dei branch finché non sono configurati e provati.

## Ordine proposto delle issue M0 (label di pianificazione e ID Linear)

**Nota storica:** questa sezione elenca le issue di M0 e le scelte sul loro ordine e sul pilota. Non dà più istruzioni.

| Ordine | Issue Linear | Titolo della issue | Deliverable verificabile | Esclusione importante |
|---|---|---|---|---|
| M0-01 | ICH-548 | Repository Foundation / Controlled Pilot | Repository minimo valido, README e `.gitignore`, PR/merge con review | Niente CMake, PTY o funzionalità dell'app |
| M0-02 | ICH-566 | Development Governance | Workflow consolidato, istruzioni per gli agenti e template tracciati nel repository | Nessuna nuova policy senza approvazione |
| M0-03 | ICH-588 | Architecture Baseline | Visione, requisiti, architettura e ADR sottoposti a review | Nessun codice di integrazione |
| M0-04 | ICH-644 | CMake Foundation | Gli eseguibili C17 minimi `agentd` e `agentctl` compilano | Nessuna sessione/PTYS reale |
| M0-05 | ICH-645 | Test Infrastructure | CTest, test rappresentativo, integrazione dei sanitizer | Nessun E2E via SSH |
| M0-05b | ICH-686 | Static Analysis | clang-tidy nella build, un warning blocca la build | Nessuna CI |
| M0-05c | ICH-815 | Performance Goals | Obiettivo di velocità, soglie e scopi delle milestone nei documenti | Nessun benchmark né codice |
| M0-06 | ICH-836 | GitHub Actions CI | Build, test e controlli sulle PR, main protetto configurato e validato | Nessuna pubblicazione di release |
| M0-07 | ICH-837 | M0 Closure | M0 dichiarata completata, governance congelata a `1.0.0`, termini dei documenti allineati | Nessun codice, nessuna release |

Le label di pianificazione `M0-xx` devono essere sostituite dagli ID `ICH-XXX` emessi da Linear. Dividi ogni issue troppo grande per essere atomica. Nota: il seed iniziale del repository e i documenti di governance potrebbero dover essere introdotti in via amministrativa prima della PR pilota. L'umano deve approvare come evitare di trattare i file preesistenti come un deliverable completato del pilota. **Un pilota che consiste solo nell'aggiungere README/.gitignore ha senso solo se quei file non sono già stati integrati nella baseline.** Un'alternativa pulita è predisporre prima un repository Git vuoto, poi eseguire il pilota, poi aggiungere la documentazione consolidata in M0-02/M0-03. Il proprietario ha scelto questa alternativa pulita: il pilota ICH-548 è stato eseguito su un repository vuoto, e ICH-566 e ICH-588 hanno aggiunto i documenti seed.

## Sequenza del pilota

1. Approvare la specifica atomica della issue, con AC e fuori perimetro esplicito.
2. Approvare il piano leggero indipendente.
3. Acquisire lo slot di esecuzione esclusivo; creare il worktree e il branch corrispondenti.
4. Eseguire l'Implementer con il contesto approvato; raccogliere prove di test limitate.
5. Eseguire il Reviewer indipendente in sola lettura (`docs/DEVELOPMENT_WORKFLOW.md` §4) sul commit esatto e sugli AC; correggere entro tre cicli.
6. Richiedere la review e l'approvazione umane e il merge; verificare la CI di main; pubblicare sulla issue il commento di chiusura CP06, che rilascia lo slot (`docs/DEVELOPMENT_WORKFLOW.md` §2).
7. Controllare l'esclusività del WIP, i permessi, l'isolamento della review, la tracciabilità, l'efficacia dei gate e la continuità della sessione, fermando e riprendendo di proposito una sessione non distruttiva durante il pilota.
8. Registrare i conflitti di governance scoperti e le correzioni approvate da un umano; congelare `1.0.0` solo dopo un'approvazione esplicita.

## Criteri di accettazione del pilota di continuità della sessione

- Il checkpoint conserva la issue, gli ID delle revisioni approvate, lo SHA del commit, le prove di test, i contatori del budget e la prossima azione.
- Una nuova sessione indipendente dell'agente ricostruisce lo stato senza bisogno della cronologia originale della chat.
- La nuova sessione si accorge di uno stato Git alterato e rifiuta di sovrascrivere modifiche in conflitto o non committate.
- Il recall di Hindsight è verificato e non prevale su un'approvazione di ADR, spec o Linear.
- Il reviewer riceve un proprio contesto; nessuno scratchpad dell'implementer viene trasferito.

## Note sul controllo tecnico (enforcement)

M0 ha introdotto la CI, il ruleset di `main` e le versioni fissate della toolchain: `docs/DEVELOPMENT_WORKFLOW.md` §9 e §14 dicono cosa controllano e cosa no. Il lock WIP atomico e il controllo tecnico del reviewer non esistono. Dove manca un controllo tecnico, usa la supervisione umana, controlli espliciti e permessi ristretti; non presentare mai una protezione procedurale come imposta da un controllo tecnico.

## Esito di M0

La riga «Stato» dice quando M0 è completata. Il commento di chiusura CP06 di ogni issue elencata in «Ordine proposto delle issue M0» prova il suo deliverable; quello di ICH-837 esiste solo quando M0 è completata. Gli SHA dei commit citati in quei commenti, da ICH-548 a ICH-836, sono di prima della riscrittura della storia di `main` del 2026-12-24. Il commit di merge di ogni issue si trova con `git log --merges --grep=<ID della issue>`. Il passo 8 della «Sequenza del pilota» è concluso: il proprietario ha approvato il congelamento a `1.0.0` con ICH-837. I controlli tecnici che mancano sono in `docs/DEVELOPMENT_WORKFLOW.md` §14.

La tabella riporta l'esito dei cinque criteri della sezione «Criteri di accettazione del pilota di continuità della sessione», numerati nell'ordine di quella sezione.

| Criterio | Esito |
|---|---|
| 1, 2 e 4 | soddisfatti nel pilota (ICH-548) |
| 3 | soddisfatto nel pilota con una modifica non committata; una modifica in conflitto non è stata provata |
| 5 | in parte nel pilota: il reviewer leggeva i checkpoint. ICH-559 ha fissato la regola (`docs/DEVELOPMENT_WORKFLOW.md` §4), con ICH-566. È una procedura: in ICH-645 un reviewer ha visto per errore i checkpoint e lo ha dichiarato |
