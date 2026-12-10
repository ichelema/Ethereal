# Handoff — prossima sessione

Aggiornato il 2026-12-11. Questo file dice solo cosa fare adesso: la procedura di ripresa è in
[CLAUDE.md](CLAUDE.md), la memoria del progetto in [memory/memory.md](memory/memory.md).

## Stato

Lo slot WIP è occupato da ICH-686 (M0-05b, `clang-tidy` nella build del preset `clang`), In
Progress su Linear. `spec-r2` è approvata (CP01, commento `91b70088`); `plan-r2` è approvato con
classificazione A0 (commento `789c2d5c`, approvazione CP02 nel commento `22ab8cd5`). Sostituiscono
`spec-r1` e `plan-r1` dopo il ciclo 1 di review. L'ultimo checkpoint `ethereal.handoff.v1` è il
commento `59305eab`. Branch `improvments/ICH-686`, worktree
`.claude/worktrees/improvments+ICH-686`, PR #6 con head `e554844`. Review: 1 ciclo su 3 usato
(su `593a053`); i quattro finding sono corretti, e l'head `e554844` non ha ancora una review. La
sessione 2 della issue è chiusa. La governance è `2.18-draft`.

## Prossimo passo

1. Esegui «Ripresa del lavoro» di `CLAUDE.md` e controlla il checkpoint `59305eab` su Git,
   GitHub e Linear.
2. Questa è la sessione 3 di ICH-686. Proponi la review del ciclo 2 sull'head `e554844` e
   fermati: l'utente sceglie il command e il modo (`hard` o `soft`). Nel prompt del reviewer
   chiedi di escludere `handoff.md` anche dalle ricerche ricorsive (insidia 19).
3. Poi CP05, merge dell'utente e `5_remove-worktree` (CP06). Nella chiusura CP06 aggiorna la
   riga 23 di `memory/ambiente.md` e i conteggi del punto 10 di `memory/punti-aperti.md`
   (punto 11).

```text
/trinity:workflow:3_independent-review ICH-686
```

## Decisioni che servono all'utente

- L'integrazione GitHub di Linear porta ancora la issue in Done al merge, prima di CP06 (punto 1
  di [memory/punti-aperti.md](memory/punti-aperti.md)). Conviene impostarla su In Review prima
  del merge di ICH-686.
- Skill `verify`/`ncvt` da M2: resta da decidere se portarla (punto 9; i file in `.claude/`
  toccano il rischio F6).
- I termini non allineati dei documenti tradotti (punto 7, Low): correggerli in una issue a parte
  oppure lasciarli.
