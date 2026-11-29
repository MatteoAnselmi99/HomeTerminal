---
status: draft
last_updated: 2026-11-29
phase: coding
related: [12-modalita-pc/context.md, 12-modalita-pc/changelog.md, 09-modalita-e-menu/context.md, 13-wifi-utente/context.md, 14-servizi-casa/context.md]
---

# 12-modalita-pc — la scrivania Weston e il Linux da terminale

| | |
|---|---|
| Scrivania | Weston 15 con pixman, RGB565, come `utente` senza password (`pc-grafica.service`, PAM `pc-grafica`) |
| Icone | dodici, con le patch 0001 e 0002 a Weston: frecce, **Invio o Ctrl+Invio** apre, Esc chiude le finestre grafiche, Maiusc+Esc qualunque; fra queste **Foto** (`foto`, le foto di `/usr/share/foto`) |
| Terminale | foot 1.28 (DejaVu Sans Mono 15 px) |
| Strumenti | `packagegroup-pc`: shell, processi, memoria, permessi, dischi, rete, internet, sviluppo C, librerie, Python, elettronica, collaudo |
| Recipe | `recipes-graphics/pc-grafica/pc-grafica.bb`, `recipes-graphics/wayland/`, `recipes-graphics/foot/`, `recipes-core/packagegroups/packagegroup-pc.bb`, neovim, ranger |
| Stato | versione del 2026-10-24 (senza icone) **provata sulla scheda**; icone, foot, solo tastiera **provati sul PC** (`prova-scrivania`, 12 controlli) |

## Vedi

- [context.md](context.md); il manuale, capp. 17, 32 e 33.
