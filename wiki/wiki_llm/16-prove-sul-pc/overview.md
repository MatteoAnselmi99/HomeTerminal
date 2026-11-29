---
status: draft
last_updated: 2026-11-23
phase: coding
related: [16-prove-sul-pc/context.md, 16-prove-sul-pc/changelog.md, 19-verifiche/context.md]
---

# 16-prove-sul-pc — provare senza la scheda

| | |
|---|---|
| Metodo | i binari ARM della build eseguiti con **qemu-arm** in modalità utente, con le librerie del rootfs o del sysroot |
| Limiti | niente terminali (TCGETS2), niente figli ARM senza aiuto, niente hardware (U-Boot, display, USB, WiFi) |
| Prove pronte | meteo e menu (`prova-sul-pc`), giochi (`make pc`), reti (`prova-sul-pc`), servizi (`prova-sul-pc`, `HOMETERMINAL_RADICE` per `applica`), scrivania (`prova-scrivania`) |
| Uscite | in `build/` (mai in `files/src` della recipe) |

## Vedi

- [context.md](context.md).
