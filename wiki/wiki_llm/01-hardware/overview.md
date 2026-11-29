---
status: draft
last_updated: 2026-11-23
phase: coding
related: [01-hardware/context.md, 01-hardware/changelog.md, 04-boot/context.md, 05-kernel/context.md]
---

# 01-hardware — scheda, display, USB, alimentazione

| | |
|---|---|
| Scheda | BeagleBone Black **Rev D**: AM3358 Cortex-A8 1 GHz, 512 MB, eMMC 16 GB, HDMI con **ITE IT66122** (I2C0, 0x4c) |
| Display | **Raystar RFF700G-1IW-DHN**: 7", 800×480 a 16:9 con pixel non quadrati, HDMI, senza touch, 2,4 A a 5 V con alimentatore suo |
| USB | una porta host da 500 mA → **hub ORICO 7 porte alimentato**, senza backfeeding |
| WiFi | chiavetta **MT7601U**, solo 2,4 GHz |
| Input | tastiera USB qualsiasi (italiana); **mouse non usato** |
| Alimentazione | tre alimentatori separati su ciabatta (scheda e display 5 V 3 A, hub con caricatore USB-C) |
| Seriale | header J1, 3,3 V, 115200 8N1, `ttyS0` |
| Stato | tutto in uso sulla scheda; pulsante POWER mai provato |

## In breve

- La **revisione conta**: la Rev D vuole `am335x-boneblack-revd.dtb`; con
  quello delle Rev A–C niente HDMI (`tda998x ... -121`).
- L'uscita LCD ha **16 linee**: tutto a RGB565.
- Le immagini vanno strette da 16:9 a 800×480 (pixel non quadrati).
- microSD = `mmc 0` / `mmcblk0`, eMMC = `mmc 1` / `mmcblk1`; S2 all'accensione
  fa partire dalla microSD. Con la eMMC scritta dal flasher S2 non serve:
  dal 2026-11-23 il nostro MLO carica U-Boot prima dalla microSD.

## Vedi

- [context.md](context.md); il manuale, cap. 6 (modelli,
  datasheet, alimentatore unico per un contenitore).
