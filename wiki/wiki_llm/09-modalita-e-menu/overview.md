---
status: draft
last_updated: 2026-11-29
phase: coding
related: [09-modalita-e-menu/context.md, 09-modalita-e-menu/changelog.md, 07-init-systemd/context.md, 10-meteo/context.md, 11-giochi/context.md, 12-modalita-pc/context.md]
---

# 09-modalita-e-menu — un target per modalità, il menu all'avvio

| Target | Avvia | Esce con |
|---|---|---|
| `menu.target` (all'avvio) | `menu.service` → `/usr/bin/menu` | 20 meteo, 21 giochi, 22 PC |
| `meteo.target` | `meteo.service` → `/usr/bin/meteo` | 10 (Esc) → menu |
| `giochi.target` | `giochi.service` → `/usr/bin/giochi` | 10 (Esc) → menu |
| `pc.target` | `pc-grafica.service` (Weston); se non parte `getty@tty1` | icona Menu / `menu` |

| | |
|---|---|
| Chi decide | `ExecStopPost=+/usr/libexec/modalita/dopo` (root) dal codice d'uscita |
| Da SSH | `modalita [menu\|meteo\|giochi\|pc]` (con sudo); alias `menu` |
| Recipe | `recipes-core/modalita/modalita.bb`; il menu in `recipes-meteo/meteo` (`menu-main.cpp`) |
| Stato | meccanismo **provato sulla scheda** (2026-10-13, menu LVGL); menu Qt **provato sul PC** |

## Vedi

- [context.md](context.md): target, unità, codici, tty1, udev,
  `modalita`, diagramma degli stati, il programma `menu`.
