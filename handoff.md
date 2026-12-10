# Handoff — prossima sessione

Aggiornato il 2026-12-10. Questo file dice solo cosa fare adesso: la procedura di ripresa è in
[CLAUDE.md](CLAUDE.md), la memoria del progetto in [memory/memory.md](memory/memory.md).

## Stato

Lo slot WIP è occupato da ICH-686 (M0-05b, `clang-tidy` nella build del preset `clang`), in
Backlog su Linear. `spec-r1` è approvata (CP01, commento `6b918c83`); `plan-r1` è approvato con
classificazione A0 (CP02, commento `4b844993`, approvazione nel commento `2b35ca2a`). L'ultimo
checkpoint `ethereal.handoff.v1` è il commento `c136af0a`. Branch e worktree della issue non
esistono ancora; nessuna PR aperta. La sessione 1 della issue (regola delle tre sessioni in
«Workflow» di `CLAUDE.md`) è chiusa. La governance è `2.18-draft`.

## Prossimo passo

1. Esegui «Ripresa del lavoro» di `CLAUDE.md` e controlla il checkpoint `c136af0a` su Git e
   Linear.
2. Questa è la sessione 2 di ICH-686. Proponi il primo command e fermati. L'utente invoca,
   nell'ordine, `1_create-worktree`, `2_work-issue` (implementazione di `plan-r1` e PR, CP03) e
   `2_work-simplify`; `2_work-verify` è facoltativo.
3. Alla fine della sessione 2 esegui «Chiusura della sessione» e chiedi all'utente di riavviare
   Claude Code (non `/clear`). La review indipendente sta nella sessione 3.

```text
/trinity:workflow:1_create-worktree main ICH-686
```

## Decisioni che servono all'utente

- L'integrazione GitHub di Linear porta ancora la issue in Done al merge, prima di CP06 (punto 1
  di [memory/punti-aperti.md](memory/punti-aperti.md)). Conviene impostarla su In Review prima
  del merge di ICH-686.
- Skill `verify`/`ncvt` da M2: resta da decidere se portarla (punto 9; i file in `.claude/`
  toccano il rischio F6).
- I termini non allineati dei documenti tradotti (punto 7, Low): correggerli in una issue a parte
  oppure lasciarli.
