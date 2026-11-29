---
status: draft
last_updated: 2026-11-23
phase: coding
related: [11-giochi/context.md, 11-giochi/changelog.md, 09-modalita-e-menu/context.md]
---

# 11-giochi — la stazione giochi

| | |
|---|---|
| Programma | `/usr/bin/giochi` (la scelta), con i collegamenti `invaders`, `tetris`, `pacman`, `pong` |
| Giochi | Space Invaders (Taito 1978), Tetris (NES 1989), Pac-Man (Namco 1980), ping-pong (Pong 1972, 1 o 2 giocatori) |
| Tecnica | C, solo libc, libm, libdrm: due dumb buffer RGB565 con page flip, tastiera da evdev, 60 passi al secondo misurati |
| Record | `~/.local/share/giochi/<gioco>.record` |
| Recipe | `recipes-giochi/giochi/giochi_1.0.bb` |
| Stato | Space Invaders **provato sulla scheda**; Tetris, Pac-Man, ping-pong **provati sul PC** (sanitizer, giocatore automatico) |

## Vedi

- [context.md](context.md); il manuale, capp. 16 e 31 (tutte le regole).
