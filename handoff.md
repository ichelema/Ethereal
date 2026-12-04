# Handoff — prossima sessione

Aggiornato il 2026-12-04. Questo file dice solo cosa fare adesso: la procedura di ripresa è in
[CLAUDE.md](CLAUDE.md), la memoria del progetto in [memory/memory.md](memory/memory.md).

## Stato

Lo slot WIP è libero. L'ultima issue, ICH-645 (M0-05, CTest e preset dei sanitizer), ha il
commento di chiusura CP06; la PR #5 è in `main` con il merge `4022677`. Su Linear l'unica issue
aperta di Ethereal è ICH-613 (ADR-0002 sulla variante di Notcurses), in Backlog, senza spec
approvata e senza checkpoint: non occupa lo slot. La governance è `2.18-draft`.

## Prossimo passo

1. Esegui «Ripresa del lavoro» di `CLAUDE.md` e controlla che lo slot sia ancora libero.
2. La prossima issue la sceglie l'utente. I candidati:
   - Una issue per `clang-tidy`: l'utente ha deciso (OQ-2 di ICH-645) di farla prima di M0-06.
     Oggi non esiste (punto 11 di [memory/punti-aperti.md](memory/punti-aperti.md)).
   - M0-06 «GitHub Actions CI», il prossimo di `docs/BOOTSTRAP_PLAN.md`: build, test e controlli
     sulle PR, `main` protetto. La spec ha due input obbligatori: il rischio F6 (punto 2) e il
     controllo del finding F-04 di ICH-645 nel job dei preset `*-sanitize` (punto 10).
   - ICH-613 (ADR-0002, solo documenti). La issue esiste già: non serve `0_create-issue`.
     L'agente riscrive la descrizione come `spec-r1` nel template di
     `docs/DEVELOPMENT_WORKFLOW.md` §2, con la governance `2.18-draft` (oggi cita `2.15-draft`),
     poi chiede CP01.
   - Una issue per portare le skill di progetto di notcursesruby (punto 9).
3. Se l'utente sceglie `clang-tidy`, proponi il primo command; se sceglie M0-06, il secondo.
   Poi fermati: il command lo invoca l'utente. Dopo il command fermati al gate CP01.

```text
/trinity:workflow:0_create-issue clang-tidy sulla build di agentd e agentctl, prima di M0-06 (OQ-2 di ICH-645): configurazione dei controlli, modo di eseguirlo sui preset di M0-04 e M0-05, versione in docs/TOOLCHAIN.md. La spec sceglie i controlli attivi e se un avviso blocca la build. Spec e piano richiedono l'approvazione dell'utente prima di qualsiasi lavoro.
```

```text
/trinity:workflow:0_create-issue M0-06 «GitHub Actions CI»: build, test e controlli sulle PR con i preset clang, gcc, clang-sanitize e gcc-sanitize, main protetto configurato e validato, senza pubblicazione di release (docs/BOOTSTRAP_PLAN.md). Input obbligatori della spec: il rischio F6 e l'eccezione docs(ripresa) (punto 2 di memory/punti-aperti.md), il controllo dei test di controllo dei sanitizer nel job *-sanitize (punto 10), il pin della toolchain per la CI. Spec e piano richiedono l'approvazione dell'utente prima di qualsiasi lavoro.
```

## Decisioni che servono all'utente

- L'integrazione GitHub di Linear porta ancora la issue in Done al merge, prima di CP06: è
  successo anche con la PR #5 (punto 1 di [memory/punti-aperti.md](memory/punti-aperti.md)).
  Conviene impostarla su In Review prima del prossimo merge.
- Il prefisso del branch della prossima issue: `1_create-worktree` conosce solo `bug` e
  `improvments`; da M0-02 a M0-05 le issue hanno usato `improvments` (punto 3).
- Le skill di progetto di notcursesruby: portarle in una issue separata oppure no (punto 9). I file
  in `.claude/` toccano il rischio F6, rinviato a M0-06 (punto 2).
- I termini non allineati dei documenti tradotti (punto 7, Low): correggerli in una issue a parte
  oppure lasciarli.
- Per M0-06 resta obbligatorio il rischio F6: la spec di M0-06 sceglie la protezione di `main`
  e mantiene compatibile l'eccezione `docs(ripresa)` (punto 2). Vale anche il punto 10: il job
  dei preset `*-sanitize` controlla che i due test di controllo esistano.
