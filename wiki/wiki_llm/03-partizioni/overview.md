---
status: draft
last_updated: 2026-11-23
phase: coding
related: [03-partizioni/context.md, 03-partizioni/changelog.md, 04-boot/context.md, 15-flasher/context.md]
---

# 03-partizioni — disposizione della memoria e rootfs che si allarga

| Zona | Contenuto |
|---|---|
| settori grezzi a 128 KiB | `MLO` |
| settori grezzi a 384 KiB | `u-boot.img` |
| p1 `boot`, FAT, 64 MiB, da 4 MiB, "bootable" | `boot.scr`, `custom.itb` |
| p2 `rootfs`, ext4 | il sistema; **ultima partizione**, si allarga al primo avvio |

| | |
|---|---|
| File | `recipes-images/prod-image/wks/hometerminal.wks` (tabella GPT) |
| Allargamento | `grow-rootfs.service` + `/usr/libexec/grow-rootfs`, una volta sola (`/var/lib/grow-rootfs/fatto`) |
| Stato | layout **provato sulla scheda**; allargamento provato sul PC su un file, da vedere a sistema acceso |

## Vedi

- [context.md](context.md); [15-flasher](../15-flasher/context.md) per
  la scrittura della eMMC; il manuale, capp. 8-10.
