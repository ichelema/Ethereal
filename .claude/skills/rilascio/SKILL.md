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
- Il commit di bump è un push diretto su `main`: M0-06 deve tenerlo possibile con la protezione di
  `main` che configura, oppure portare il bump in una PR. Finché `release.yml` non esiste (§10 di
  `docs/DEVELOPMENT_WORKFLOW.md`) la GitHub Release contiene solo le note, senza artefatti né
  SHA256.
