---
status: draft
last_updated: 2026-11-23
phase: coding
related: [11-giochi/context.md]
---

# Changelog — 11-giochi

## 2026-11-23
- `hometerminal-giochi` → `giochi`; i collegamenti perdono il prefisso
  (`/usr/bin/tetris`...) e `giochi.c` riconosce il gioco dal nome esatto;
  record in `~/.local/share/giochi/`.

## 2026-10-21
- Un solo programma con la scelta; Tetris, Pac-Man, ping-pong; 60 passi
  al secondo dall'orologio; modo video riusato.

## 2026-10-13
- Un blocco totale della scheda nei passaggi menu ↔ giochi, non più visto
  dopo `PartOf` e la patch di LVGL; causa non chiara.

## 2026-10-12
- Space Invaders in C su DRM.
