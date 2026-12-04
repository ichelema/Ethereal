# Handoff — prossima sessione

Aggiornato il 2026-12-04. Questo file dice solo cosa fare adesso: la procedura di ripresa è in
[CLAUDE.md](CLAUDE.md), la memoria del progetto in [memory/memory.md](memory/memory.md).

## Stato

Lo slot WIP è libero. L'ultima issue, ICH-644 (M0-04, build CMake/Ninja), ha il commento di
chiusura CP06; la PR #4 è in `main` con il merge `095de7a`. Su Linear l'unica issue aperta di
Ethereal è ICH-613 (ADR-0002 sulla variante di Notcurses), in Backlog, senza spec approvata e
senza checkpoint: non occupa lo slot. La governance è `2.18-draft`.

## Prossimo passo

1. Esegui «Ripresa del lavoro» di `CLAUDE.md` e controlla che lo slot sia ancora libero.
2. La prossima issue la sceglie l'utente. I candidati:
   - M0-05 «Test Infrastructure», il prossimo di `docs/BOOTSTRAP_PLAN.md`: CTest, un test
     rappresentativo e i sanitizer sui preset `clang` e `gcc` di M0-04. La spec deve scegliere
     il tipo di build (`CMAKE_BUILD_TYPE`, lasciato a M0-05 da ICH-644) e dove va `clang-tidy`
     (M0-05 o M0-06).
   - ICH-613 (ADR-0002, solo documenti). La issue esiste già: non serve `0_create-issue`.
     L'agente riscrive la descrizione come `spec-r1` nel template di
     `docs/DEVELOPMENT_WORKFLOW.md` §2, con la governance `2.18-draft` (oggi cita `2.15-draft`),
     poi chiede CP01.
   - Una issue per portare le skill di progetto di notcursesruby (punto 9 di
     [memory/punti-aperti.md](memory/punti-aperti.md)).
3. Se l'utente sceglie M0-05, proponi il command qui sotto e fermati: lo invoca l'utente. Dopo il
   command fermati al gate CP01.

```text
/trinity:workflow:0_create-issue M0-05 «Test Infrastructure»: CTest, un test rappresentativo e i sanitizer (ASan/UBSan) sui preset clang e gcc di M0-04, senza E2E via SSH, senza PTY, senza libghostty-vt o Notcurses (docs/BOOTSTRAP_PLAN.md, DEVELOPMENT_WORKFLOW §5, §10-§11). La spec sceglie il tipo di build (CMAKE_BUILD_TYPE) e dove va clang-tidy. Spec e piano richiedono l'approvazione dell'utente prima di qualsiasi lavoro.
```

## Decisioni che servono all'utente

- L'integrazione GitHub di Linear porta ancora la issue in Done al merge, prima di CP06: è
  successo anche con la PR #4 (punto 1 di [memory/punti-aperti.md](memory/punti-aperti.md)).
  Conviene impostarla su In Review prima del prossimo merge.
- Il prefisso del branch della prossima issue: `1_create-worktree` conosce solo `bug` e
  `improvments`; M0-02, M0-03 e M0-04 hanno usato `improvments` (punto 3).
- Le skill di progetto di notcursesruby: portarle in una issue separata oppure no (punto 9). I file
  in `.claude/` toccano il rischio F6, rinviato a M0-06 (punto 2).
- I termini non allineati dei documenti tradotti (punto 7, Low): correggerli in una issue a parte
  oppure lasciarli.
- Per M0-06 resta obbligatorio il rischio F6: la spec di M0-06 sceglie la protezione di `main`
  e mantiene compatibile l'eccezione `docs(ripresa)` (punto 2).
