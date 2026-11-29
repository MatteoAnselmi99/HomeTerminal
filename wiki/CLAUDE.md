---
status: draft
last_updated: 2026-11-29
phase: coding
related: [wiki_llm/_index.md]
---

# Istruzioni di sessione — wiki del progetto HomeTerminal

Prima di fare qualunque cosa, leggi **`llm-wiki-rules.md`** in questa
cartella e **`wiki_llm/_index.md`**. Valgono anche il `README.md` del
repository e, se c'è, il `CLAUDE.md` nella radice della copia di lavoro
(fuori da git).

In sintesi:

- La wiki sta in `wiki_llm/`: una cartella per argomento (`00-panoramica`
  ... `19-verifiche`), ognuna con `overview.md`, `context.md`,
  `changelog.md`. **Solo file `.md`**; i diagrammi sono blocchi Mermaid.
- Ogni file ha il front-matter (`status`, `last_updated`, `phase`,
  `related`). Non rinominare file o cartelle della wiki.
- Fonti, dalla più forte: decisioni dell'utente → codice del layer e
  build → wiki → manuale (`docs/HomeTerminal-Manuale.pdf`). Se la wiki è indietro rispetto
  al codice, dillo e correggila.
- Sul progetto: modifichi il layer `layers/meta-hometerminal`, costruisci
  **sempre** con `bitbake hometerminal-flasher`, **non scrivi mai** microSD o
  eMMC e non riavvii la scheda (lo fa l'utente).
- Codice C e C++: syscall dirette, niente programmi esterni, niente
  attese attive, Qt solo QtGui e QtNetwork.
- Commenti nel codice in inglese, al massimo 3 per file, di al massimo 3
  righe (dal 2026-11-29); wiki e manuale in italiano.
- **Niente nome del progetto nei nomi che finiscono sulla scheda** (dal
  2026-11-23); "custom" dove il nome resterebbe vuoto o in conflitto.
- Segreti mai in git: chiavi in `crypto/`, password e indirizzi in
  `build/conf/personale.conf` (entrambi in `.gitignore`).
- Dopo ogni modifica: `context.md` e `changelog.md` dell'argomento, lo
  stato in `overview.md`, `_index.md` se cambia lo stato generale, e il
  manuale (sorgente e PDF).

Se una regola non è chiara o sembra in conflitto con una richiesta,
chiedi prima di procedere.
