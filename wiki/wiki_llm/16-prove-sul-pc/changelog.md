---
status: draft
last_updated: 2026-11-23
phase: coding
related: [16-prove-sul-pc/context.md]
---

# Changelog — 16-prove-sul-pc

## 2026-11-23
- Gli script di prova cercano le cartelle di lavoro delle recipe con i
  nomi nuovi (`.../work/*/meteo/1.0`, `reti`, `servizi`); la prova dei
  servizi lancia `custom-pihole`. Le cartelle dei risultati
  (`build/hometerminal-*-pc`) e i binari di prova (`meteo-imposta-pc`,
  `reti-pc`, `giochi-pc`) hanno i nomi di prima: non vanno
  sulla scheda.

## 2026-10-26
- `prova-scrivania`: Weston headless sotto qemu con la tastiera finta.

## 2026-10-25
- Prove delle finestre dei servizi con i copioni; `applica` su radice
  finta; FTL sotto qemu.

## 2026-10-21
- `make pc` dei giochi con sanitizer; prova di `hometerminal-reti`.

## 2026-10-10
- Il metodo qemu-arm sul rootfs; scoperto il limite dei terminali.
