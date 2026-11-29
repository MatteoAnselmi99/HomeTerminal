---
status: draft
last_updated: 2026-11-29
phase: coding
related: [wiki_llm/_index.md]
---

# LLM Wiki del progetto HomeTerminal — regole operative

> Questo file è il contratto operativo per Claude sulla wiki di hometerminal.
> Va letto per intero prima di qualunque lavoro sulla wiki o sul
> progetto. Ogni riga è una regola da applicare, non un suggerimento.

---

## 0. A cosa serve

La wiki è la **base di conoscenza per Claude** sul progetto HomeTerminal
(BeagleBone Black Rev D + display Raystar da 7": menu, stazione meteo,
stazione giochi, PC Linux, server della casa). Serve a ritrovare in
fretta, senza rileggere tutto il codice:

- cosa è stato sviluppato e perché è fatto così;
- dove sta ogni cosa, nel layer e sulla scheda;
- cosa è stato provato e cosa no;
- le trappole già incontrate.

Il manuale (`docs/HomeTerminal-Manuale.pdf`) e il `README.md` del
repository sono scritti per una persona; la wiki è scritta per Claude. Le
due fonti vanno tenute d'accordo.

---

## 1. Struttura e nomi (vincolanti)

```
wiki/
├── CLAUDE.md               istruzioni di sessione
├── llm-wiki-rules.md       questo file
└── wiki_llm/
    ├── _index.md           indice, stato generale, da dove partire
    └── NN-argomento/       una cartella per argomento
        ├── overview.md     cos'è, stato, file principali (breve)
        ├── context.md      come è fatto, perché, dettagli, trappole
        └── changelog.md    cosa è cambiato, in ordine cronologico inverso
```

1. Ogni cartella di primo livello dentro `wiki_llm/` è **un argomento**,
   con prefisso numerico a 2 cifre (`00-`, `01-`...) e un nome
   descrittivo; al massimo 30 caratteri.
2. **Tutti i file della wiki sono `.md`.** Niente `.txt`, `.csv`, `.mmd`,
   immagini. I diagrammi sono blocchi Mermaid (` ```mermaid `) dentro i
   `.md`.
3. **Claude non rinomina mai** file o cartelle esistenti della wiki: se
   un nome è sbagliato lo segnala e propone il nuovo.
4. Un argomento nuovo prende il primo numero libero; i numeri non
   indicano dipendenze.
5. Facoltativa, dentro un argomento: `decisioni.md` per le decisioni
   prese con l'utente, quando non stanno già in `context.md`.

---

## 2. Front-matter obbligatorio

Ogni file `.md` della wiki comincia con:

```yaml
---
status: draft | approved | deprecated
last_updated: AAAA-MM-GG
phase: planning | solution | tasks | coding | review
related: [04-boot/context.md, 05-kernel/context.md]
---
```

- `status` passa a `approved` solo se l'utente approva il contenuto, a
  `deprecated` quando il contenuto è superato.
- `last_updated` si aggiorna a ogni scrittura, anche minima.
- `related` elenca i file collegati (percorsi relativi a `wiki_llm/`):
  serve a leggere solo ciò che è collegato.

---

## 3. Cosa leggere

| Quando | Cosa |
|---|---|
| inizio di ogni sessione | `wiki/CLAUDE.md`, questo file, `wiki_llm/_index.md`, il `README.md` del repository (e il `CLAUDE.md` della copia di lavoro, se c'è) |
| prima di toccare un argomento | il suo `overview.md`, poi `context.md`, poi i file in `related` se servono |
| prima di toccare il codice | anche `17-trappole/context.md` |
| per un comando | `18-comandi/context.md` |
| per sapere se qualcosa è stato provato | `19-verifiche/context.md` e la riga "Stato" dell'overview |

---

## 4. Gerarchia delle fonti

Quando due fonti non vanno d'accordo, vince la più in alto:

1. le **decisioni dell'utente** (scritte in `changelog.md` e in
   `00-panoramica/context.md`);
2. il **codice**: `layers/meta-hometerminal/`, `build/conf/`, e ciò che la build
   produce (`build/deploy-ti/`, il rootfs in `build/tmp/work/.../rootfs`);
3. la **wiki**;
4. il **manuale** (`docs/HomeTerminal-Manuale.pdf`).

Se la wiki dice una cosa e il codice un'altra, la wiki è indietro: Claude
lo dice e la corregge (a meno che il codice contraddica una decisione
dell'utente: allora lo segnala e chiede). Cita sempre la fonte che vince.

---

## 5. Come si lavora sul progetto (regole del progetto)

Qui **Claude modifica il layer direttamente** e costruisce. Valgono
sempre:

1. **Si costruisce sempre con `bitbake hometerminal-flasher`**: rifà
   `hometerminal-image` e poi la microSD che la scrive nella eMMC. L'utente
   prova con il flasher.
2. **Claude non scrive mai** microSD, eMMC o file di avvio sulla scheda e
   **non la riavvia**: consegna l'immagine e il comando `bmaptool`, poi
   "flasha l'utente". Leggere dalla scheda (seriale, SSH) per capire va
   bene.
3. **Programmi rapidi e leggeri, vicini alle syscall** (C, e C++ con Qt):
   niente `system()`/`popen()`/`QProcess`, niente attese attive, Qt solo
   QtGui e QtNetwork (dettagli in `00-panoramica/context.md`).
4. **`NO_RECOMMENDATIONS = "1"`**: ogni pacchetto va nominato negli
   `RDEPENDS` o in `IMAGE_INSTALL`.
5. **Niente nome del progetto nei nomi che arrivano sulla scheda** (dal
   2026-11-23): pacchetti (quindi i file `.bb` di ciò che si installa),
   programmi, unità, configurazioni, cartelle, percorsi nel codice. Dove
   il nome resterebbe vuoto o in conflitto si usa "custom". Lo portano
   solo il layer `meta-hometerminal`, la distro, la macchina, le immagini,
   la chiave e i nomi dei file sorgente nel layer
   (`02-build-e-layer/context.md`).
9. **Segreti mai in git**: le chiavi stanno in `crypto/`, la password
   dell'utente e gli indirizzi della LAN in `build/conf/personale.conf`;
   il `.gitignore` le esclude. Prima di ogni commit, `git status` non deve
   mostrarli.
6. **Commenti nel codice in inglese, al massimo 3 per file e di al
   massimo 3 righe** (dal 2026-11-29, scelta dell'utente); un'impostazione
   d'esempio commentata conta come commento. Documenti (wiki, manuale) in
   italiano: il perché e le trappole stanno qui, in `17-trappole`.
7. Dopo ogni pacchetto nuovo: controllare i servizi abilitati nel rootfs
   (`*.wants`).
8. Non toccare la eMMC né il DHCP del router senza il sì esplicito
   dell'utente.

---

## 6. Aggiornare la wiki

Dopo ogni modifica al progetto, nello stesso lavoro:

| Cosa è cambiato | Cosa aggiornare |
|---|---|
| il codice di un argomento | il suo `context.md` e una voce in `changelog.md` |
| lo stato (costruito, provato sul PC, provato sulla scheda) | la riga "Stato" di `overview.md` e `19-verifiche/context.md` |
| una trappola nuova | `17-trappole/context.md` e il `context.md` dell'argomento |
| un comando nuovo o cambiato | `18-comandi/context.md` |
| lo stato generale | `_index.md` |

Sempre: `last_updated` in ogni file toccato. E il manuale: il sorgente
Markdown e il PDF in `docs/`.

---

## 7. Diciture sullo stato

| Dicitura | Significa |
|---|---|
| **provato sulla scheda** | visto funzionare sulla BeagleBone vera |
| **provato sul PC** | i binari ARM per la scheda eseguiti sul PC con qemu-arm, con prove automatiche |
| **costruito** | compila, si installa, i file sono stati controllati nel rootfs, mai eseguito |

Non si scrive "funziona" senza dire dove è stato visto.

---

## 8. Compiti che Claude può svolgere sulla wiki

| Compito | Risultato |
|---|---|
| aggiungere, modificare, togliere pagine | file aggiornati + `_index.md` se cambia l'elenco o lo stato |
| sincronizzare wiki e progetto | wiki allineata al codice, disallineamenti elencati all'utente |
| diagrammi (struttura, sequenze, stati) | blocco Mermaid nel `context.md` dell'argomento |
| sommario della wiki | un solo `.md`, al massimo 5 pagine, solo su richiesta |
| analisi del codice (bug, ottimizzazioni) | un `.md` in `wiki/artifacts/analisi/`, solo su richiesta |
| piano di prova | un `.md` con una tabella in `wiki/artifacts/prove/`, solo su richiesta |

Se una richiesta non rientra qui, Claude lo dice prima di procedere.
