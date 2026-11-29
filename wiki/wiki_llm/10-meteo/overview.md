---
status: draft
last_updated: 2026-11-29
phase: coding
related: [10-meteo/context.md, 10-meteo/changelog.md, 09-modalita-e-menu/context.md, 12-modalita-pc/context.md]
---

# 10-meteo — la stazione meteo e le sue impostazioni

| | |
|---|---|
| Programmi | `/usr/bin/meteo` (display, `/dev/fb0`), `/usr/bin/meteo-imposta` (finestra della scrivania) |
| Dati | Open-Meteo (previsioni, qualità dell'aria, pollini), ogni 30 min, ogni minuto se fallisce; fase lunare calcolata |
| Temi | cielo, prato (scelto), acqua, aurora; si adattano ai dati scelti |
| Configurazione | `/etc/meteo.conf` (Roma, prato), sopra `~/.config/meteo.conf` (da `meteo-imposta`) |
| Cache | `~/.cache/meteo/` (anche per il menu) |
| Risorse | `/usr/share/meteo/` (fondi, vetri, icone, da `crea-risorse`) |
| Tecnica | C++ Qt6, solo QtGui e QtNetwork, `QRasterWindow` + QPainter; vetro Frutiger Aero con fondi già sfocati |
| Recipe | `recipes-meteo/meteo/meteo_1.0.bb` |
| Stato | **provato sul PC** (anche https dal rootfs); versione LVGL vista sulla scheda |

## Vedi

- [context.md](context.md); il manuale, capp. 15, 29 e 30.
