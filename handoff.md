# Handoff — prossima sessione

Aggiornato il 2026-12-22. Questo file dice solo cosa fare adesso: la procedura di ripresa è in
[CLAUDE.md](CLAUDE.md), la memoria del progetto in [memory/memory.md](memory/memory.md).

## Stato

Lo slot WIP è libero. L'ultima issue chiusa è ICH-815 (M0-05c): PR #7, merge `791e1bd`, commento
CP06 `759820fc`. Non ci sono worktree, branch di issue o PR aperte. Governance `2.20-draft`.

## Prossimo passo

La prossima issue la sceglie l'utente. Il passo successivo di `docs/BOOTSTRAP_PLAN.md` è M0-06
«GitHub Actions CI», l'ultimo di M0, ancora senza issue. Se l'utente la conferma, è la sessione 1
della issue (specifica, CP01 e CP02):

```text
/trinity:workflow:0_create-issue GitHub Actions CI (M0-06): build, test e controlli sulle PR, protezione di main configurata e validata
```

Input obbligatori della spec di M0-06, da [memory/punti-aperti.md](memory/punti-aperti.md):

- punto 2, rischio F6: `handoff.md`, `memory/` e `.claude/` si leggono alla ripresa e si possono
  scrivere senza review. La issue sceglie tra protezione di `main`, CODEOWNERS o una regola di diff
  visibile, e mantiene compatibile (oppure rivede) l'eccezione `docs(ripresa)`;
- punto 10, F-04: nel job CI `ctest --preset <preset>-sanitize -R '^sanitizer\.'`;
- punto 12: controllo che clang-tidy resti collegato al preset `clang`, e passo
  `clang-tidy --verify-config`;
- punto 14: lo status `trinity/review` è verde anche su un head non recensito, e il ruleset di
  `main` chiede solo quello status.

## Decisioni che servono all'utente

- Quale issue fare adesso: M0-06 oppure un'altra.
- Il corpo della PR #6 descrive ancora l'head `e554844` e il solo ciclo 1: aggiornarlo oppure
  lasciarlo (i cicli 2 e 3 sono nel commento CP06).
- Skill `verify`/`ncvt` da M2: resta da decidere se portarla (punto 9; i file in `.claude/`
  toccano il rischio F6).
- I termini non allineati dei documenti tradotti (punto 7, Low): correggerli in una issue a parte
  oppure lasciarli.
