---
status: draft
last_updated: 2026-11-29
phase: coding
related: [15-flasher/context.md]
---

# Changelog — 15-flasher

## 2026-11-29
- Nomi nuovi: `hometerminal-flasher` scrive `hometerminal-image`; la
  sorgente di `onda` è `hometerminal-onda.c`.

## 2026-11-23 (notte)
- Per riscrivere una scheda già scritta basta infilare la microSD del
  flasher e accendere, **senza S2**: il MLO che il flasher scrive nella
  eMMC carica U-Boot prima dalla microSD (04-boot). Le schede scritte
  prima: ci pensa il loro U-Boot, che cerca prima la microSD (da
  provare, prova 21).

## 2026-11-23
- Nomi: `scrivi-emmc` (recipe e servizio), `/usr/libexec/flasher/scrivi`,
  `/usr/share/flasher/image.wic.*`, `onda`, `10-flasher.preset`. Il nome
  dell'immagine `hometerminal-flasher` resta.

## 2026-10-25
- Creato; provato dall'utente (funziona); poi la scrittura parte subito,
  senza i 10 s di attesa.
