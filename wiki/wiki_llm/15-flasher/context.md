---
status: draft
last_updated: 2026-11-29
phase: coding
related: [15-flasher/overview.md, 03-partizioni/context.md, 04-boot/context.md, 15-flasher/changelog.md]
---


# Contesto — 15-flasher: il flasher

Ricavato dal manuale (`docs/HomeTerminal-Manuale.pdf`) e completato con le note per Claude in fondo. La fonte che vince resta il codice del layer.

## hometerminal-flasher

L'immagine che mette il sistema nella eMMC (dal 2026-10-25; **provata
dall'utente: funziona**).

- **Avvio**: lo stesso di `hometerminal-image` (stesso `hometerminal.wks`, `MLO`,
  `u-boot.img`, `boot.scr`, `custom.itb` firmato): splash di U-Boot,
  kernel.
- **Rootfs minimo**: `packagegroup-core-boot`, bmaptool con Python e `xz`
  (bmaptool per i `.xz` lancia `xz -d -c`, che la sua recipe non porta),
  `kbd` e il carattere Terminus 12×24, il servizio di scrittura. Niente
  rete, niente SSH, niente allargamento; la seriale resta (root senza
  password).
- **L'immagine da scrivere** è dentro, in `/usr/share/flasher/`:
  `image.wic.xz`, `image.wic.bmap`, e in `nome` il nome del
  file con la data. La copia la fa `hometerminal_flasher_immagine` dal
  `DEPLOY_DIR_IMAGE`; la dipendenza su `hometerminal-image:do_image_complete` fa
  costruire prima l'immagine, e un'immagine nuova rifà il flasher.
- Il preset `10-flasher.preset` accende `scrivi-emmc.service`
  e spegne `getty@`: il display è della scrittura.

**Il lavoro** (`scrivi-emmc.service`, oneshot su tty1 con
`StandardOutput=tty`: bmaptool mostra l'avanzamento solo se stdout e
stderr sono un terminale; `TimeoutStartSec=infinity`). Lo script
`/usr/libexec/flasher/scrivi`:

1. trova la eMMC: il disco di tipo `MMC` che non è quello da cui è partita
   la microSD (dal `root=` della riga del kernel); controlla che
   l'immagine ci stia;
2. scrive sul display (carattere Terminus 12×24) immagine e destinazione
   (modello e dimensione), e **comincia subito** (fino al 2026-10-25
   aspettava 10 s per dare il tempo di staccare la corrente: tolti su
   richiesta dell'utente);
3. `bmaptool copy --bmap ... /dev/mmcblk1`: scrive solo i blocchi usati
   (circa 1 GB) e li verifica con le somme SHA-256 del `.bmap`;
   l'avanzamento ("bmaptool: info: 37% copied") resta sulla stessa riga;
4. intanto i **quattro LED utente fanno l'onda** (`onda`, in C:
   0 1 2 3 2 1…, 120 ms per passo; `timerfd`, `signalfd`, `pwrite` su
   sysfs);
5. **riuscita**: LED tutti accesi, il tempo impiegato sullo schermo, e dopo
   20 s la scheda si spegne. **Fallita**: i quattro LED lampeggiano
   insieme, l'errore resta sullo schermo ("La eMMC NON è scritta (o lo è a
   metà): non avviare dalla eMMC").

Le righe importanti vanno anche sulla seriale (`hometerminal-flasher: ...`).

**Perché si spegne**: con la eMMC scritta, il nostro U-Boot cerca prima la
microSD; se quella del flasher restasse dentro, al riavvio riscriverebbe
la eMMC da capo, senza preavviso. **La microSD del flasher va tolta prima
di riaccendere.**

## Diagramma: il lavoro del flasher

```mermaid
flowchart TD
    A["accensione con la microSD del flasher"] --> B["U-Boot, custom.itb, kernel"]
    B --> C["scrivi-emmc.service su tty1"]
    C --> D{"eMMC trovata e grande abbastanza?"}
    D -- no --> E["errore sullo schermo, LED che lampeggiano"]
    D -- si --> F["bmaptool copy image.wic.xz su /dev/mmcblk1, LED a onda (onda)"]
    F -- riuscito --> G["LED accesi, 20 s, poweroff"]
    F -- fallito --> E
    G --> H["togliere la microSD, riaccendere: parte la eMMC"]
```

## Per Claude: come si usa e cosa ricordare

- Si costruisce **sempre** `bitbake hometerminal-flasher`: rifà `hometerminal-image`
  e copia il suo `.wic.xz` nel rootfs del flasher.
- All'utente si dà il comando
  `bmaptool copy build/deploy-ti/images/beaglebone-hometerminal/hometerminal-flasher-beaglebone-hometerminal.rootfs.wic.xz /dev/sdX`:
  la microSD la scrive lui.
- La microSD del flasher va tolta a scheda spenta: se resta dentro, il
  nostro MLO nella eMMC la riavvia e la eMMC si riscrive. È lo stesso
  meccanismo che serve all'utente per riscrivere schede già scritte
  senza S2 (dal 2026-11-23): non toglierlo.
- Dopo un cambio della chiave di firma serve S2 la prima volta solo con
  le schede scritte prima del 2026-11-23 (il loro U-Boot della eMMC ha
  la chiave vecchia).
- Il flasher cancella tutta la eMMC: ricordarlo all'utente se sulla
  scheda c'è qualcosa da salvare.
