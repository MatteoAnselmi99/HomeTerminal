---
status: draft
last_updated: 2026-11-29
phase: coding
related: [10-meteo/context.md]
---

# Changelog — 10-meteo

## 2026-11-29
- Città predefinita Roma (41.8919, 12.5113) in `meteo.conf` e in
  `conf_predefinita()`; il resto invariato.

## 2026-11-23
- Nomi: `hometerminal-meteo` → `meteo`, `hometerminal-meteo-imposta` →
  `meteo-imposta`, `/etc/meteo.conf`, `~/.config/meteo.conf`,
  `~/.cache/meteo`, `/usr/share/meteo`.

## 2026-10-25
- `hometerminal-meteo-imposta`: città dal geocoding, undici caselle dei dati,
  tema, anteprima; i temi si adattano; numeri sempre con il punto
  (`uselocale`); cache legata alle coordinate.

## 2026-10-24
- Riscritto in Qt6 (prima C con LVGL, libcurl, cJSON).

## 2026-10-12
- Scelti tema prato e Roma.

## 2026-10-11
- Quattro temi Frutiger Aero, dati Open-Meteo, cache, fondi e icone da
  script.
