# Handoff — prossima sessione

Aggiornato il 2026-12-11. Questo file dice solo cosa fare adesso: la procedura di ripresa è in
[CLAUDE.md](CLAUDE.md), la memoria del progetto in [memory/memory.md](memory/memory.md).

## Stato

Lo slot WIP è libero. L'ultima issue, ICH-686 (M0-05b, clang-tidy nella build), è chiusa: PR #6
mergiata dall'utente in `38e778b`, commento CP06 `a9bd670e`, issue in Done. Nessun worktree di
issue o di review esiste. La governance è `2.18-draft`.

## Prossimo passo

1. Esegui «Ripresa del lavoro» di `CLAUDE.md`: non c'è una issue di lavoro, quindi chiedi
   all'utente la prossima issue e non indovinarla.
2. Il passo successivo di `docs/BOOTSTRAP_PLAN.md` è M0-06 «GitHub Actions CI» (nessuna issue
   Linear ancora). L'altra candidata aperta è ICH-613 (ADR-0002 su Notcurses, milestone M3), la
   cui descrizione cita ancora la governance `2.15-draft` (punto 8 di
   [memory/punti-aperti.md](memory/punti-aperti.md)).
3. La nuova issue parte dalla sessione 1: `0_create-issue`, CP01 e CP02, poi chiusura della
   sessione e riavvio.

```text
/trinity:workflow:0_create-issue <descrizione della prossima issue>
```

Se la prossima issue è M0-06, la sua spec deve prendere come input obbligatori questi punti di
[memory/punti-aperti.md](memory/punti-aperti.md):

- rischio F6 (punto 2): `handoff.md`, `memory/` e `.claude/` si scrivono senza review; M0-06
  sceglie protezione di `main`, CODEOWNERS o una regola di diff visibile, e mantiene compatibile
  l'eccezione `docs(ripresa)`;
- F-04 (punto 10): il job CI deve fallire se un preset `*-sanitize` perde i test di controllo;
- gli input di ICH-686 (punto 12): un controllo che clang-tidy resti collegato al preset
  `clang` e un passo `clang-tidy --verify-config` (insidia 21).

## Decisioni che servono all'utente

- Done al merge resta (decisione del 2026-12-11, punto 28 di
  [memory/decisioni.md](memory/decisioni.md)). Il testo di `docs/DEVELOPMENT_WORKFLOW.md` §2 e
  il passo 4 della chiusura in `CLAUDE.md` vanno allineati (punto 1): con una issue di
  governance oppure con un commit diretto su istruzione dell'utente.
- Il corpo della PR #6 descrive ancora l'head `e554844` e il solo ciclo 1: aggiornarlo oppure
  lasciarlo (i cicli 2 e 3 sono nel commento CP06).
- Skill `verify`/`ncvt` da M2: resta da decidere se portarla (punto 9; i file in `.claude/`
  toccano il rischio F6).
- I termini non allineati dei documenti tradotti (punto 7, Low): correggerli in una issue a parte
  oppure lasciarli.
- Prefisso del branch della prossima issue (punto 3): `1_create-worktree` conosce solo `bug` e
  `improvments`.
