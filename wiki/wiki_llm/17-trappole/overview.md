---
status: draft
last_updated: 2026-11-29
phase: coding
related: [17-trappole/context.md, 17-trappole/changelog.md]
---

# 17-trappole — errori già fatti o evitati

Da leggere **prima di toccare il codice**. Le dieci da ricordare sempre:

1. `NO_RECOMMENDATIONS`: ciò che manca non dà errori.
2. Rev D: device tree e patch HDMI.
3. Mai un file `defconfig` in `recipes-kernel/linux/files/`.
4. Script U-Boot: niente apostrofi, solo ASCII; `am335x.env` passa dal
   preprocessore C.
5. La chiave pubblica deve stare nei device tree **dentro** `u-boot.img`.
6. Un preset non spegne un servizio che la recipe abilita; guardare i
   `.wants`.
7. Servizi per dispositivi USB legati al device.
8. Qt: plugin da nominare, `QT_QPA_NO_SIGNAL_HANDLER`, limiti di
   parallelismo nella build.
9. qemu-arm non vede i terminali.
10. Niente nome del progetto nei nomi che vanno sulla scheda.

## Vedi

- [context.md](context.md): l'elenco completo, numerato come
  il manuale, cap. 7.9 (le principali).
