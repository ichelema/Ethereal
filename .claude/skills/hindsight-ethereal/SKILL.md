---
name: hindsight-ethereal
description: Paragrafo «Stato del lavoro» del retain e configurazione del bank Hindsight di Ethereal (bank Ethereal, tag repo:Ethereal). Usala prima di mcp__hindsight__retain al punto 8 di «Chiusura della sessione», quando la chiusura ha completato CP06 o dopo un rilascio. Usala anche dopo una modifica di hindsight.config.json, per applicarla al bank.
---

# Hindsight per Ethereal: stato del lavoro e configurazione del bank

Recall, pagine, retain e reflect sono nelle sezioni «Memoria» e «Chiusura della sessione» di
`CLAUDE.md`. Per il formato generale di `context`, `content` e `tags` carica la skill
`trinity:hindsight`. Il reviewer indipendente non usa Hindsight (`docs/DEVELOPMENT_WORKFLOW.md`
§7): questa skill non vale per lui.

## Stato del lavoro

Quando «Chiusura della sessione» completa CP06 (punto 4), chiudi il `content` del retain del
punto 8 con un paragrafo datato sullo stato del lavoro. Le pagine del bank scrivono solo i fatti
dei retain: senza questo paragrafo «Feature Work» non conosce l'ultima issue chiusa né il lavoro
pianificato. Il 2026-12-19 la pagina elencava ancora ICH-588 e ICH-644, già chiuse, e la
governance `2.19-draft`. Scrivi queste righe, in quest'ordine, con ogni issue per esteso:

```text
Stato del lavoro di Ethereal al <AAAA-MM-GG>, dopo <ICH-XXX> (<M0-NN>).
Chiuso: <ICH-XXX> (<M0-NN>, <tema>), PR #<n>, merge <sha>, commento CP06 scritto.
Milestone in corso: M<n>, restano <voci di docs/BOOTSTRAP_PLAN.md o issue>.
Prossima issue: <ICH-XXX o voce del piano> (<tema>), oppure «la sceglie l'utente».
Iniziative pianificate: <ICH-XXX> (<tema>, milestone M<n>), <ICH-XXX> (<tema>, milestone M<n>).
Decisioni aperte: <decisione>, oppure «nessuna».
Governance: <N.NN>-draft.
Ultima versione: v<X.Y.Z> del <AAAA-MM-GG>, oppure «nessun rilascio».
[Unreleased] ha voci non rilasciate, oppure è vuota.
```

- Issue chiusa, PR e SHA del merge vengono dal commento CP06 e da `memory/storico.md`.
- La milestone in corso e le voci che restano vengono da `docs/BOOTSTRAP_PLAN.md` e dalle
  milestone del progetto Linear.
- La prossima issue la sceglie l'utente («Ripresa del lavoro», punto 2): scrivi una issue solo se
  l'utente l'ha già indicata.
- Le iniziative pianificate sono le issue aperte del progetto Linear «Ethereal», con la loro
  milestone: leggile con `linear.py` nella stessa chiusura, dopo il commento CP06.
- Le decisioni aperte vengono da `memory/punti-aperti.md` e da ciò che `handoff.md` chiede
  all'utente.
- La versione della governance è nella riga «Stato» di `CLAUDE.md`. Versione di prodotto e
  `[Unreleased]` vengono da `project(Ethereal VERSION …)` di `CMakeLists.txt`, dai tag `v*` di
  Git e da `CHANGELOG.md`.
- Scrivi il paragrafo anche nel retain dopo un rilascio: cambia le ultime due righe.
- Non scrivere il paragrafo quando la chiusura non completa CP06 (fine della sessione 1 o 2,
  contesto quasi pieno). Non scriverci lo stato di una issue attiva né un checkpoint: la fonte è
  Linear. Il paragrafo serve alle pagine del bank: non vale come stato della issue né come
  approvazione.

**Frase nella `retain_mission` (decisione dell'utente del 2026-12-19).** La `retain_mission`
nomina questo paragrafo e chiede un fatto per ogni sua riga, con la data. Senza quella frase
l'estrattore conserva solo una parte del paragrafo, perché la mission esclude lo stato della
issue e ciò che è già nel repository. In 9 prove con `POST /memories/dry-run-extract`, che non
salva nulla, le iniziative pianificate sono rimaste 9 volte, l'issue chiusa 4, la milestone in
corso 3, la prossima issue 2. Governance, versione e `[Unreleased]` non sono rimaste in nessuna
delle 6 prove che le contenevano. Con la frase tutte le righe sono rimaste in 3 prove su 3, e
in 1 prova con la mission già applicata al bank. La forma qui sopra, con la data solo nella
prima riga, è la migliore delle 3 provate. Non togliere la frase dalla mission e non cambiare
l'inizio della prima riga del paragrafo: la frase lo cita alla lettera.

## Configurazione del bank

`hindsight.config.json` non arriva da solo nel bank `Ethereal`. Dopo ogni modifica del file
applica al bank la parte cambiata, nello stesso lavoro. Lo script e le chiamate REST qui sotto
sono un'eccezione alla regola della skill `trinity:hindsight`, che chiede i tool
`mcp__hindsight__*`. Il file è tracciato da Git: applicarlo al bank non lo pubblica, e il commit
segue la sezione «Regole» di `CLAUDE.md`.

- **Mission** (`retain_mission`, `reflect_mission`, `observations_mission`): da `<repo-root>`
  lancia lo script di Trinity, che scrive le tre mission del file sul bank ricavato dal remote
  `origin`. Controlla che l'output nomini il bank `Ethereal`:

  ```bash
  bash ~/.claude/skills/trinity/hooks/hindsight/ops/hindsight-set-mission.sh
  ```

  Le mission nuove valgono per i retain, i consolidamenti e i reflect successivi.

- **Etichette** (`bank-config.json`, nella cartella di questa skill): con le etichette `knowledge`
  il server mette sui fatti dei retain successivi i tag `knowledge:feature-work`,
  `knowledge:decision`, `knowledge:convention`, `knowledge:component` e `knowledge:concept`, che 4
  pagine usano come filtro. `hindsight-set-mission.sh` non le scrive. La chiamata sovrascrive solo
  le chiavi che invia: gli altri override del bank non sono nel file e restano.

  ```bash
  curl -fsS -X PATCH http://127.0.0.1:8888/v1/default/banks/Ethereal/config \
    -H 'Content-Type: application/json' \
    --data-binary @.claude/skills/hindsight-ethereal/bank-config.json
  ```

  Fino al 2026-12-19 il bank aveva le descrizioni di `notcursesruby`, identiche byte per byte: i
  fatti salvati prima hanno i tag assegnati con quelle, e il cambio vale solo per i fatti nuovi.
  L'effetto misurato è piccolo (2 prove a secco per parte, sullo stesso testo): `WIP=1` riceve
  `concept` in 2 prove su 2, prima in 0 su 2, e le etichette `convention` scendono da 3 e 4 a 2 e
  2. Le descrizioni vecchie assegnavano già `component` e `concept`: lo squilibrio dei tag del
  bank (il 2026-12-19, su 422 fatti: convention 347, decision 227, component 58, feature-work 21,
  concept 14) non dipende dalle descrizioni.

- **Pagine** (`knowledge_pages`): `seed-kp` crea solo le pagine che mancano e non cambia una
  pagina esistente. Per una pagina esistente manda al bank i campi cambiati (`source_query`,
  `tags`), con il `page_id` della tabella di `CLAUDE.md`. Il cambio della `source_query` avvia da
  solo la riscrittura della pagina:

  ```bash
  curl -fsS -X PATCH http://127.0.0.1:8888/v1/default/banks/Ethereal/pages/nodes/<page_id> \
    -H 'Content-Type: application/json' --data-binary @<corpo.json>
  ```

- **Mental model** `recurring-learnings` (`mental_models`): `seed` crea solo un mental model che
  manca. Per quello esistente manda i campi cambiati con
  `PATCH /mental-models/recurring-learnings`: `source_query`, e `max_tokens` con il valore di
  `mental_model_max_tokens` del file. Qui il `PATCH` non avvia la riscrittura (prova del
  2026-12-18 sul bank `notcursesruby`, che sta sullo stesso server): avviala tu.

  ```bash
  curl -fsS -X POST \
    http://127.0.0.1:8888/v1/default/banks/Ethereal/mental-models/recurring-learnings/refresh \
    -H 'Content-Type: application/json' -d '{"mode": "full"}'
  ```

  Tieni `mental_model_max_tokens` sopra la misura del testo: oltre il limite il refresh `delta`
  toglie blocchi per liberare spazio, anche lezioni ancora valide (sul bank `notcursesruby`, il
  2026-12-18, 19 paragrafi su 35). Il 2026-12-19 qui il limite era 1024 e il testo 3700
  caratteri.

- **Mental model fuori dal file**: il bank ha anche `user-profile` e `project-conventions`. Non
  sono in `hindsight.config.json`: `seed` non li ricrea e le loro domande si leggono solo dal
  bank. Dal 2026-12-19 hanno `max_tokens` 2500 e modalità `full`, come `recurring-learnings`
  (scelta dell'utente). Per cambiarli usa lo stesso `PATCH /mental-models/<id>` e lo stesso
  `refresh`.

- **Modalità** (`trigger.mode`): le 5 pagine e i 3 mental model sono elenchi e stanno in modalità
  `full`, che riscrive la pagina da zero a ogni refresh. La modalità non sta in
  `hindsight.config.json`, e `seed` e `seed-kp` creano in `delta`: dopo un `seed` porta a `full`
  ogni pagina creata. `trigger` è una patch parziale: gli altri campi restano (prova del
  2026-12-19).

  ```bash
  curl -fsS -X PATCH http://127.0.0.1:8888/v1/default/banks/Ethereal/pages/nodes/<page_id> \
    -H 'Content-Type: application/json' -d '{"trigger": {"mode": "full"}}'
  curl -fsS -X PATCH \
    http://127.0.0.1:8888/v1/default/banks/Ethereal/mental-models/recurring-learnings \
    -H 'Content-Type: application/json' -d '{"trigger": {"mode": "full"}}'
  ```

  Con `delta` il refresh lavora per blocchi, e un elenco intero è un blocco solo: per cambiare una
  voce il refresh sostituisce o toglie tutto l'elenco. Sul bank `ratacharm` la pagina
  «Components» era scesa così a 1 voce (controllo del 2026-12-19).

- **Controllo**: rileggi dal bank il valore cambiato e confrontalo con il file. Le mission si
  leggono con `curl -fsS http://127.0.0.1:8888/v1/default/banks/Ethereal/config`, il testo di una
  pagina con `mcp__hindsight__get_page`. `max_tokens` e `trigger` si leggono con una richiesta GET
  a `/mental-models/<id>`: l'elenco `/mental-models` dà gli id `mm-...` delle pagine, ma lascia a
  null questi campi.
