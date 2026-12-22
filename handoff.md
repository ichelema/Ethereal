# Handoff — prossima sessione

Aggiornato il 2026-12-22. Questo file dice solo cosa fare adesso: la procedura di ripresa è in
[CLAUDE.md](CLAUDE.md), la memoria del progetto in [memory/memory.md](memory/memory.md).

## Stato

Lo slot WIP è occupato da ICH-815 (M0-05c, obiettivo di velocità nei documenti e nelle milestone).
La sessione 1 è finita: `spec-r1` (CP01) e `plan-r1` (CP02, classe A0) sono approvate il
2026-12-22, sotto `governance 2.20-draft`. L'ultimo checkpoint è il commento `7f13b7c3` sulla
issue. La issue è in Backlog: branch, worktree e PR non esistono ancora. Cicli di review usati:
0 su 3.

## Prossimo passo

Sessione 2 di ICH-815. Esegui «Ripresa del lavoro» di `CLAUDE.md`, poi proponi all'utente, uno
alla volta, questi command:

```text
/trinity:workflow:1_create-worktree main ICH-815
```

```text
/trinity:workflow:2_work-issue ICH-815
```

```text
/trinity:workflow:2_work-simplify ICH-815
```

Alla fine della sessione 2 esegui «Chiusura della sessione» e chiedi il riavvio.

Punti di memoria che toccano la issue:

- misure e proposte tecniche: punto 13 di [memory/punti-aperti.md](memory/punti-aperti.md);
- scelte dell'utente: punto 31 di [memory/decisioni.md](memory/decisioni.md);
- le milestone M1–M6 su Linear si allineano dopo il merge e prima del commento CP06 (AC-14).

Dopo ICH-815 il passo successivo di `docs/BOOTSTRAP_PLAN.md` è M0-06 «GitHub Actions CI», ancora
senza issue. I suoi input obbligatori sono i punti 2 (rischio F6), 10 (F-04) e 12 di
[memory/punti-aperti.md](memory/punti-aperti.md).

## Decisioni che servono all'utente

Nessuna blocca ICH-815.

- Il corpo della PR #6 descrive ancora l'head `e554844` e il solo ciclo 1: aggiornarlo oppure
  lasciarlo (i cicli 2 e 3 sono nel commento CP06).
- Skill `verify`/`ncvt` da M2: resta da decidere se portarla (punto 9; i file in `.claude/`
  toccano il rischio F6).
- I termini non allineati dei documenti tradotti (punto 7, Low): correggerli in una issue a parte
  oppure lasciarli.
