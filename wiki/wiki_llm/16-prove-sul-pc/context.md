---
status: draft
last_updated: 2026-11-23
phase: coding
related: [16-prove-sul-pc/overview.md, 19-verifiche/context.md, 16-prove-sul-pc/changelog.md]
---


# Contesto — 16-prove-sul-pc: le prove sul PC

Ricavato dal manuale (`docs/HomeTerminal-Manuale.pdf`) e completato con le note per Claude in fondo. La fonte che vince resta il codice del layer.

## Le prove sul PC

Gran parte del software è stata provata senza la scheda, eseguendo sul PC
**i binari ARM costruiti per la scheda** con **qemu-arm in modalità
utente** (emula la CPU, non la macchina), con le librerie del rootfs o
del sysroot:

```bash
R=~/HomeTerminal/build/tmp/work/beaglebone_hometerminal-poky-linux-gnueabi/hometerminal-image/1.0/rootfs
Q=~/HomeTerminal/build/tmp/sysroots-components/x86_64/qemu-native/usr/bin/qemu-arm
env -i HOME=/tmp TERM=xterm LANG=it_IT.UTF-8 LC_NUMERIC=C.UTF-8 PATH=/usr/bin:/usr/sbin \
    QEMU_LD_PREFIX=$R $Q -L $R $R/usr/bin/nvim --version
```

**Limiti** di questo metodo:

- **nessun terminale**: glibc 2.43 usa l'ioctl `TCGETS2`, che questo
  qemu-user non traduce; ogni programma crede di non avere un terminale.
  Le interfacce da terminale (ranger, nvim, htop, mc) si provano solo in
  modo non interattivo o sulla scheda;
- i link simbolici assoluti del rootfs puntano al PC: si lancia il binario
  vero (`ls.coreutils`, `bash.bash`);
- un programma che ne lancia altri (gcc con cc1, as, ld) non funziona da
  solo: i figli partono senza qemu (si aggira con `gcc -###` o con script
  che fanno `exec qemu-arm`);
- qemu non emula l'AM335x: U-Boot, il display, la tastiera USB, il WiFi
  vero si provano solo sulla scheda.

Le prove pronte:

| Prova | Cosa fa |
|---|---|
| `recipes-meteo/meteo/files/pc/prova-sul-pc <dati> [png] [ora]` | meteo e menu con la piattaforma "offscreen" di Qt: screenshot di ogni tema con sei scelte dei dati, del menu, e la prova di `meteo-imposta` (15 controlli, anche in italiano); risultati in `build/meteo-pc/` |
| `make -C recipes-giochi/giochi/files/src pc` | i giochi compilati per il PC con i sanitizer (address, undefined), schermo in memoria salvato in PPM, un giocatore automatico; risultato in `build/giochi-pc/` |
| `recipes-networking/reti/files/pc/prova-sul-pc` | `reti-pc` sotto qemu con un wpa_supplicant e un orologio finti: password corta, sbagliata, giusta, rete WEP, rete che non risponde |
| `recipes-core/servizi/files/pc/prova-sul-pc` | le quattro finestre sotto qemu con i copioni di `pc/copioni/` (righe "premi id", come da tastiera), su una radice finta, con un finto pihole-FTL; e lo script `applica` |
| `HOMETERMINAL_RADICE=/tmp/r sh .../servizi/files/applica <nome>` | lo script su una radice finta, che stampa i comandi invece di darli |
| `recipes-graphics/wayland/files/pc/prova-scrivania` | un Weston dagli stessi sorgenti con il backend headless e il plugin di test (una tastiera finta), sotto qemu a 800×480, con icone che sono script del PC: 12 controlli su frecce, apertura, Maiusc+Esc, Alt+F4, tastiera staccata e riattaccata. Ha trovato due bug veri prima della scheda |

## Per Claude: regole delle prove

- Le prove usano **i binari costruiti per la scheda**: prima
  `bitbake <recipe>` (e `hometerminal-image` per il rootfs con le librerie e
  l'archivio delle lingue).
- I risultati vanno in `build/` (`build/meteo-pc`,
  `build/giochi-pc`, `build/reti-pc`,
  `build/servizi-pc`): mai in `files/src`, che entra nei sorgenti
  della recipe.
- Per misurare il codice d'uscita di un programma fermato con un segnale:
  `timeout --preserve-status`.
- Le TUI (ranger, nvim, htop) non si provano sotto qemu-user.
- U-Boot, display, tastiera USB, WiFi vero, eMMC: solo sulla scheda, con
  le prove numerate di [19-verifiche](../19-verifiche/context.md).
