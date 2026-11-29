---
status: draft
last_updated: 2026-11-29
phase: coding
related: [15-flasher/context.md, 15-flasher/changelog.md, 03-partizioni/context.md, 04-boot/context.md]
---

# 15-flasher — la microSD che scrive la eMMC

| | |
|---|---|
| Immagine | `hometerminal-flasher` (stesso avvio di `hometerminal-image`, rootfs minimo) |
| Dentro | `/usr/share/flasher/image.wic.xz`, `image.wic.bmap`, `nome` |
| Lavoro | `scrivi-emmc.service` → `/usr/libexec/flasher/scrivi`: bmaptool sulla eMMC, avanzamento su tty1, LED a onda (`/usr/bin/onda`), alla fine si spegne |
| Uso | `bitbake hometerminal-flasher`; `bmaptool copy ...hometerminal-flasher...wic.xz /dev/sdX`; accendere (senza S2 se la eMMC ha già il nostro sistema: MLO prova prima la microSD); togliere la microSD a scheda spenta |
| Recipe | `recipes-images/prod-image/hometerminal-flasher.bb`, `recipes-core/scrivi-emmc/scrivi-emmc_1.0.bb` |
| Stato | **provato dall'utente** il 2026-10-25: funziona |

## Vedi

- [context.md](context.md).
