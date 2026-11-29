---
status: draft
last_updated: 2026-11-29
phase: coding
related: [18-comandi/context.md, 18-comandi/changelog.md]
---

# 18-comandi — comandi sul PC e sulla scheda, tasti

| Dove | Il più usato |
|---|---|
| PC | `. ~/HomeTerminal/build/init-build-env` e `bitbake hometerminal-flasher` |
| PC | `bmaptool copy build/deploy-ti/images/beaglebone-hometerminal/hometerminal-flasher-beaglebone-hometerminal.rootfs.wic.xz /dev/sdX` (lo fa l'utente) |
| PC | `picocom -b 115200 /dev/ttyUSB0`, `ssh utente@192.168.1.50` |
| scheda | `modalita [menu\|meteo\|giochi\|pc]`, `wifi`, `journalctl -b -u menu -u meteo -u giochi -u pc-grafica` |

## Vedi

- [context.md](context.md): tutti i comandi e tutti i tasti.
