---
status: draft
last_updated: 2026-11-23
phase: coding
related: [05-kernel/context.md, 05-kernel/changelog.md, 04-boot/context.md, 01-hardware/context.md]
---

# 05-kernel — Linux 6.12 di BeagleBoard

| | |
|---|---|
| Kernel | `linux-bb.org` **6.12.34** (`6.12.34-ti-arm32-r12`), base `bb.org_defconfig` |
| Fragment | `no-dht11.cfg`, `display-hdmi.cfg` (tilcdc, it66121, fbdev, fbcon rinviato, niente logo) |
| Patch | 0001–0003 HDMI Rev D ("purple line"), 0004 mt7601u senza tracce, 0005 tilcdc al primo probe |
| Device tree | `am335x-boneblack-revd.dtb` nel FIT come `board.dtb` |
| Moduli | tutti (`kernel-modules`, circa 33 MB) |
| Recipe | `recipes-kernel/linux/linux-bb.org_%.bbappend` |
| Stato | **provato sulla scheda** (display corretto il 2026-10-11) |

## Vedi

- [context.md](context.md); il manuale, capp. 8-10.
