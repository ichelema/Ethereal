---
name: rilascio
description: Regole di Ethereal per il rilascio con trinity:github-pr-release (build e test dei quattro preset, versione in CMakeLists.txt, bump e pubblicazione lanciati dall'utente dal terminale). Usala insieme a trinity:github-pr-release quando l'utente chiede un rilascio, un bump di versione o il tag.
---

# Rilascio di Ethereal

Il flusso è quello della skill `trinity:github-pr-release`. Questo file aggiunge le regole del
progetto ai suoi passi, e cambia i passi 6 e 7: l'agente non fa push su `main` (sezione «Regole»
di `CLAUDE.md`).

- **Verifica** (passo 3): l'agente esegue build e test dei quattro preset (`README.md`) e mostra
  all'utente l'esito, il numero proposto e le voci di `[Unreleased]`.
- **Numero** (passo 5): la versione di prodotto sta solo in `project(Ethereal VERSION …)` di
  `CMakeLists.txt`, da cui la leggono `agentd` e `agentctl`. È separata dalla versione dell'IPC e
  da quella della governance.
- **Bump e pubblicazione** (passi 6 e 7): li lancia l'utente dal terminale con `git bumpversion`,
  nel checkout di `main`. Lo script aggiorna versione e changelog, crea il commit
  `chore(release): X.Y.Z` e il tag annotato `vX.Y.Z`, poi chiede se pubblicare: push di `main` e
  del tag, e GitHub Release con le note della versione.
- **Protezione di `main`**: il bump è un push diretto. Il ruleset lo permette solo perché l'utente
  ha il ruolo admin, e `.github/scripts/direct-commits.sh` ammette il commit `chore(release): X.Y.Z`
  se cambia solo `CMakeLists.txt` e `CHANGELOG.md`.
- **Altri commit del rilascio** (passi 1 e 4, per esempio una correzione del changelog): sono
  commit diretti, quindi servono l'istruzione dell'utente e la riga `Owner-approved: AAAA-MM-GG`
  nel messaggio.
- **Prima di pubblicare**, dopo il bump, l'utente esegue `.github/scripts/direct-commits.sh HEAD`.
  Se esce con 1, non pubblica: dopo il push un commit non ammesso non si può più togliere e la CI
  di `main` resta rossa.
- Finché `release.yml` non esiste (§10 di `docs/DEVELOPMENT_WORKFLOW.md`) la GitHub Release
  contiene solo le note, senza artefatti né SHA256.
