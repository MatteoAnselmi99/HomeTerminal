---
status: draft
last_updated: 2026-11-29
phase: coding
related: [00-panoramica/context.md]
---

# Changelog — 00-panoramica

Le tappe del progetto, dalla più recente. Il dettaglio di ogni argomento
sta nel suo `changelog.md`; la storia completa nei `changelog.md` di ogni argomento.

## 2026-11-29
- Commenti del codice in inglese, al massimo 3 per file e di 3 righe
  (scelta dell'utente); il perché e le trappole restano nella wiki.
- **Pubblicato come HomeTerminal**, progetto accademico, in un repository
  git pubblico: il layer `meta-hometerminal`, la configurazione della
  build (`build/conf`, `init-build-env`, `serve-feed`), la wiki e il
  manuale in PDF (`docs/HomeTerminal-Manuale.pdf`); i layer upstream sono
  submodule fissati ai commit usati (`git clone --recursive`). Licenza
  MIT, anche nelle recipe del progetto (prima `CLOSED`).
- Nomi generici ovunque: distro `hometerminal`, macchina
  `beaglebone-hometerminal`, immagini `hometerminal-image` e
  `hometerminal-flasher`, variabili `HOMETERMINAL_*`, utente `utente`,
  città predefinita del meteo Roma.
- Immagini di avvio nere con la scritta bianca al centro:
  "HomeTerminal Boot 1.0" in U-Boot, "HomeTerminal System 1.0" in
  psplash (scelta dell'utente).
- Fuori da git: chiavi (`crypto/`), password e indirizzi
  (`build/conf/personale.conf`), foto personali (`foto/`).

## 2026-11-23
- Notte: MLO che prova prima la microSD, per riscrivere le schede già
  scritte senza S2.
- Sera: documenti allineati al codice, menu di U-Boot corretto, le
  **foto** sulla scrivania (icona Foto).
- **Niente nome del progetto nei nomi sulla scheda** (scelta dell'utente: solo ciò
  che va sulla scheda; "custom" dove il nome resterebbe vuoto o in
  conflitto). Elenco in [06-filesystem](../06-filesystem/changelog.md).
- La **wiki per Claude** (questa).

## 2026-11-21
- Il manuale: tutto il progetto in un documento, con i tutorial (oggi `docs/HomeTerminal-Manuale.pdf`).

## 2026-10-26
- Scrivania **solo tastiera**, mouse escluso ovunque; **menu di avvio di
  U-Boot** con Ctrl+C.

## 2026-10-25
- **`hometerminal-flasher`**, provato dall'utente: la eMMC si scrive dalla
  microSD; da allora la scheda parte dalla eMMC con il nostro U-Boot.
- Splash di U-Boot con un'immagine propria, niente logo del
  kernel.
- **Server della casa**: file server, monitor, Pi-hole, firewall.
- Meteo configurabile dalla scrivania (`meteo-imposta`).

## 2026-10-24
- **Qt6** al posto di LVGL per menu, meteo e la finestra del WiFi
  (richiesta dell'utente).
- Firma del FIT controllata davvero (chiave nei device tree di
  `u-boot.img`).

## 2026-10-21
- Tetris, Pac-Man, ping-pong; la scrivania Weston; la finestra del WiFi;
  la regola "syscall" per il codice.

## 2026-10-12/13
- Menu delle modalità e target systemd; Space Invaders; hub e WiFi.

## 2026-10-10/11
- Visione, modalità PC, display e scoperta della Rev D, patch HDMI,
  psplash; prima accensione sul display (2026-10-11).

## Prima del 2026-10-10
- La base presa da un progetto precedente: avvio firmato, kernel, rootfs, rete
  statica, SSH a chiave, NTP.
