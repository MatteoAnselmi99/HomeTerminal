---
status: draft
last_updated: 2026-11-29
phase: coding
related: [04-boot/context.md, 04-boot/changelog.md, 03-partizioni/context.md, 05-kernel/context.md, 07-init-systemd/context.md]
---

# 04-boot — dalla ROM al kernel

```
ROM → MLO → U-Boot 2025.10 (splash "HomeTerminal Boot 1.0", Ctrl+C: menu)
    → boot.scr (non firmato) → custom.itb (firmato RSA) → boot.cmd → bootm → kernel
```

| | |
|---|---|
| Bootloader | `u-boot-bb.org` 2025.10 con tre fragment, due patch (splash e display, bootmenu in italiano), l'ambiente del menu `am335x.env` |
| FIT | `custom.itb`: zImage, `board.dtb` (Rev D), `boot.cmd`; `conf-1` firmata `sha256,rsa2048` con `hometerminal-fit-key`, `required = "conf"` |
| Chiave pubblica | in tutti gli 11 device tree di `u-boot.img` (`hometerminal-fit-key.dtsi`, `CONFIG_DEVICE_TREE_INCLUDES`) |
| Bootargs | `console=ttyS0,115200n8 root=/dev/mmcblk<n>p2 rw rootfstype=ext4 rootwait quiet ${optargs}` |
| Recipe | `recipes-bsp/u-boot/u-boot-bb.org_%.bbappend`, `recipes-bsp/boot-scripts/boot-hometerminal.bb` |
| Stato | avvio e splash di U-Boot **visti sulla scheda** (lo splash nero del 2026-11-29 da vedere: prova 15bis); firma controllata **provata sul PC** (`fit_check_sign`, prova 17); menu Ctrl+C **costruito** (prova 20) |

## Vedi

- [context.md](context.md): ogni passo, le scelte, le regole degli script
  U-Boot, cosa si vede sul display.
- Il manuale, capp. 8-10.
