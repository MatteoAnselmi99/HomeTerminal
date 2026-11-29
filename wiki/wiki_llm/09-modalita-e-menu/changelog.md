---
status: draft
last_updated: 2026-11-29
phase: coding
related: [09-modalita-e-menu/context.md]
---

# Changelog — 09-modalita-e-menu

## 2026-11-29
- In alto a sinistra nel menu la scritta "HomeTerminal System 1.0", la
  stessa di psplash.

## 2026-11-23
- Target e servizi senza il nome del progetto (`menu.target`, `meteo.service`...);
  `modalita` e `dopo` avviano `<nome>.target`; `/usr/bin/menu`,
  `/usr/libexec/modalita/dopo`; recipe `modalita.bb`.

## 2026-10-24
- Menu in Qt6 su `/dev/fb0` (linuxfb), segnali da `signalfd` (uscita 0 a
  SIGTERM); aspetta `dev-fb0.device`.

## 2026-10-21
- `pc.target` avvia la scrivania Weston; voce Giochi con "Invaders,
  Tetris, Pac-Man, Pong".

## 2026-10-13
- `PartOf=` del target nei servizi e ordine fra loro (con `modalita` da
  SSH il menu restava acceso); attesa di `/dev/dri/card0`.

## 2026-10-12
- Menu "lista" stile "oceano" scelto dall'utente; target, `dopo`,
  `modalita`, login sul display solo nella modalità PC.
