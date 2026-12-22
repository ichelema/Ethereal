# Handoff — prossima sessione

Aggiornato il 2026-12-22. Questo file dice solo cosa fare adesso: la procedura di ripresa è in
[CLAUDE.md](CLAUDE.md), la memoria del progetto in [memory/memory.md](memory/memory.md).

## Stato

Lo slot WIP è occupato da ICH-815 (M0-05c, obiettivo di velocità nei documenti e nelle milestone).
La sessione 2 è finita: la PR #7 è aperta con head `d46eec3` (CP03) e `2_work-simplify` non ha
applicato fix. Valgono `spec-r1` e `plan-r2` (classe A0), sotto `governance 2.20-draft`. L'ultimo
checkpoint è il commento `3c678bda` sulla issue. Branch `improvments/ICH-815`, worktree
`.claude/worktrees/improvments+ICH-815`. Cicli di review usati: 0 su 3.

## Prossimo passo

Sessione 3 di ICH-815. Esegui «Ripresa del lavoro» di `CLAUDE.md`, poi proponi all'utente la
review indipendente (CP04). Il command e i modelli li sceglie l'utente:

```text
/trinity:workflow:3_independent-review ICH-815 model=fable-xhigh verify=gpt-sol-high
```

```text
/trinity:workflow:4_review-fix-loop ICH-815
```

Dopo la review: CP05, merge dell'utente, poi

```text
/trinity:workflow:5_remove-worktree improvments+ICH-815
```

Punti che toccano la sessione 3:

- nel prompt del reviewer escludi i commenti di checkpoint con la loro prima riga esatta e
  `handoff.md` dalle ricerche ricorsive (insidie 15 e 19 di
  [memory/insidie.md](memory/insidie.md));
- il controllo di AC-01 va fatto prima del merge (insidia 22);
- dopo il merge e prima del commento CP06, aggiorna su Linear la sola riga «Scopo» di M1–M6 con il
  testo della tabella di `main` e l'iniziale maiuscola (AC-14). `projectMilestoneUpdate`
  sostituisce l'intera descrizione: salva prima quelle attuali e mantieni la riga «Fonte».

Dopo ICH-815 il passo successivo di `docs/BOOTSTRAP_PLAN.md` è M0-06 «GitHub Actions CI», ancora
senza issue. I suoi input obbligatori sono i punti 2 (rischio F6), 10 (F-04) e 12 di
[memory/punti-aperti.md](memory/punti-aperti.md).

## Decisioni che servono all'utente

Per ICH-815: quale command di review usare e con quali modelli.

Non bloccano ICH-815:

- Il corpo della PR #6 descrive ancora l'head `e554844` e il solo ciclo 1: aggiornarlo oppure
  lasciarlo (i cicli 2 e 3 sono nel commento CP06).
- Skill `verify`/`ncvt` da M2: resta da decidere se portarla (punto 9; i file in `.claude/`
  toccano il rischio F6).
- I termini non allineati dei documenti tradotti (punto 7, Low): correggerli in una issue a parte
  oppure lasciarli.
