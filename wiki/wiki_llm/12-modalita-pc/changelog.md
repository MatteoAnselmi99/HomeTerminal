---
status: draft
last_updated: 2026-11-29
phase: coding
related: [12-modalita-pc/context.md]
---

# Changelog — 12-modalita-pc

## 2026-11-29
- Le foto di `foto` nel repository sono cinque immagini d'esempio (gli
  sfondi generati del meteo): le foto personali restano in `foto/`
  della radice, fuori da git, e `crea-foto` le rimette nel layer solo in
  locale.

## 2026-11-23 (sera)
- Icona **Foto** (la dodicesima): `foto`, visore Qt6 a tutto schermo,
  frecce e Esc; le foto della cartella `foto/` del progetto ridotte sul PC
  da `crea-foto`. Recipe `recipes-graphics/foto`.

## 2026-11-23
- Nomi: `pc-grafica.service`, `/etc/pam.d/pc-grafica`,
  `/usr/libexec/pc-grafica/apri`, `/usr/share/pc-grafica/icone`; le icone
  aprono `/usr/bin/reti`, `meteo-imposta`, `file-server`, `monitor`,
  `custom-pihole`, `firewall`; `packagegroup-pc`, `pc-config`.
- Questa build porta anche la patch 0001 cambiata il 2026-10-26 sera:
  **Invio da solo** apre l'icona (prima solo Ctrl+Invio).

## 2026-10-26
- Solo tastiera: frecce e Ctrl+Invio sulle icone (patch 0001), tastiera
  allo sfondo e Maiusc+Esc (patch 0002); mouse escluso; `prova-scrivania`
  trova due bug (`WAYLAND_SOCKET` ereditato, tastiera non restituita).

## 2026-10-25
- foot al posto di weston-terminal; icone sullo sfondo.

## 2026-10-24
- Scrivania provata sulla scheda: RGB565 (`gbm-format`), `shell=desktop`,
  `Restart=on-success`.

## 2026-10-21
- Prima scrivania Weston (pam, Mesa normale, senza EGL e Xwayland).

## 2026-10-10
- Modalità PC da terminale: packagegroup, neovim con PUC Lua, ranger.
