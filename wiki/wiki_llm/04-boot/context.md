---
status: draft
last_updated: 2026-11-29
phase: coding
related: [04-boot/overview.md, 03-partizioni/context.md, 05-kernel/context.md, 07-init-systemd/context.md, 04-boot/changelog.md]
---


# Contesto — 04-boot: la catena di avvio

Ricavato dal manuale (`docs/HomeTerminal-Manuale.pdf`) e completato con le note per Claude in fondo. La fonte che vince resta il codice del layer.

## La catena di avvio


### Panoramica

```
ROM dell'AM335x            (prima la eMMC; con S2 premuto, la microSD)
 └─ MLO                    SPL, dai settori grezzi a 128 KiB
     │                     partito dalla eMMC: u-boot.img prima dalla microSD (patch 0003)
     └─ u-boot.img         dai settori grezzi a 384 KiB: U-Boot 2025.10 + 11 device tree
         ├─ board_late_init: splash "HomeTerminal Boot 1.0" sul display     (patch 0001)
         └─ bootcmd = run hometerminal_bootcmd                          (am335x.env)
             ├─ usb start            la tastiera USB diventa un ingresso, anche dietro l'hub
             ├─ sleep 2              Ctrl+C (tastiera o seriale) → menu di avvio
             └─ hometerminal_avvio → distro_bootcmd: mmc0 (microSD), poi mmc1 (eMMC)
                 └─ boot.scr         sulla FAT "bootable" (boot-entry.cmd, NON firmato)
                     ├─ fit_addr_r = kernel_addr_r (0x82000000)
                     ├─ load custom.itb
                     └─ source ${fit_addr_r}#conf-1     ← verifica RSA della configurazione
                         └─ boot.cmd (script-1, FIRMATO, dentro il FIT)
                             ├─ stampa supporto, scheda, revisione, memoria
                             ├─ bootargs (root= deciso qui)
                             └─ bootm ${fit_addr_r}#conf-1   ← verifica RSA → kernel
```

### Quale U-Boot parte

All'accensione la ROM prova **prima la eMMC**, poi la microSD; tenendo
premuto **S2** salta la eMMC. Se la eMMC ha un `MLO` valido, senza S2
parte il **suo** U-Boot.

- Fino al 2026-10-25 nella eMMC c'era il sistema di fabbrica: per usare la
  microSD serviva S2.
- **Dal 2026-10-25** la eMMC è stata scritta con `hometerminal-flasher`: senza S2
  parte il **nostro** U-Boot dalla eMMC. Questo cerca **prima la microSD**
  (`mmc0`): se ne trova una con `boot.scr` parte da lì (firma e splash
  compresi), altrimenti avvia `hometerminal-image` dalla eMMC.
- Conseguenza pratica, fino al MLO del 2026-11-23: una microSD con
  `hometerminal-image` o con il flasher, inserita, viene avviata anche senza S2,
  **ma dal U-Boot della eMMC**, con la sua chiave pubblica. Se si cambia
  la chiave di firma, quel U-Boot rifiuta i FIT nuovi: serve S2 («Per Claude» in fondo a questa pagina; manuale, cap. 24.6).
- **Dal 2026-11-23 la scelta la fa già MLO** (patch
  `0003-board-ti-am335x-SPL-loads-U-Boot-from-the-microSD-first.patch`):
  partito dalla eMMC, carica `u-boot.img` **prima dalla microSD** (settori
  grezzi a 384 KiB, poi la FAT) e solo se non c'è dalla eMMC. Una microSD
  con il suo U-Boot (il flasher, un'altra `hometerminal-image`) parte quindi
  **tutta da sé**: U-Boot, ambiente, chiave, kernel e rootfs; della eMMC
  si usa solo MLO, che accende la RAM. È il modo di **riscrivere una
  scheda già scritta senza S2**: microSD del flasher dentro e accendere.
  Senza microSD, o con una senza `u-boot.img`, MLO passa alla eMMC (sulla
  seriale `Trying to boot from MMC1`, un errore, `Trying to boot from
  MMC2`).
- Per questo `SPL_RAW_IMAGE_SUPPORT` è spento: acceso, MLO prenderebbe
  per un U-Boot qualunque dato trovato a 384 KiB di una microSD normale e
  ci salterebbe dentro, e la scheda non partirebbe più finché la microSD
  resta dentro.
- Il prezzo: una microSD con un U-Boot qualsiasi parte senza premere S2,
  e la firma del FIT protegge solo finché parte il nostro U-Boot. Con la
  scheda in mano lo si poteva fare comunque, con S2 (l'AM335x GP non ha
  avvio sicuro in ROM).

### La configurazione di U-Boot

`u-boot-bb.org` 2025.10, con quattro fragment di configurazione:

| Fragment | Opzioni | Perché |
|---|---|---|
| `enable-bootscr.cfg` | `LEGACY_IMAGE_FORMAT`, `BOOTMETH_SCRIPT`, prompt `HomeTerminal-Bootloader > ` | `boot.scr` è un'immagine legacy |
| `enable-fit-verify.cfg` | `FIT_SIGNATURE`, `RSA`, `RSA_VERIFY`, `RSA_SOFTWARE_EXP`, `FIT_SIGNATURE_MAX_SIZE=0x10000000`, `DEVICE_TREE_INCLUDES="hometerminal-fit-key.dtsi"` | verifica della firma, con la chiave in tutti i device tree |
| `hometerminal-menu-avvio.cfg` | `USB_KEYBOARD`, `USB_KEYBOARD_FN_KEYS`, `SYS_USB_EVENT_POLL_VIA_INT_QUEUE`, `CONSOLE_MUX`, `SYS_CONSOLE_IS_IN_ENV`, `VIDEO` con il font 12×22, `VIDEO_ANSI`, niente logo, `CMD_BOOTMENU`, `CMD_PAUSE`, `BOOTDELAY=-2`, `BOOTCOMMAND="run hometerminal_bootcmd"` | il menu di avvio con Ctrl+C |
| `microsd-prima.cfg` | niente `SPL_RAW_IMAGE_SUPPORT`, niente `SPL_OS_BOOT` | MLO che prova prima la microSD senza eseguire i dati di una microSD qualunque; Falcon mai usato, e MLO aveva 136 byte di margine |

Note sulle scelte meno ovvie:

- **Coda di interrupt per la tastiera USB**: con il controller MUSB della
  BBB il polling normale fa aspettare ogni lettura della console fino a un
  secondo. Con la coda di interrupt (come sunxi, anch'esso MUSB) no.
- **Console nell'ambiente** (`stdout=serial`): senza, U-Boot aprirebbe il
  display come console all'avvio e lo pulirebbe, cancellando lo splash.
  Così il display diventa console solo quando il menu lo chiede.
- **`BOOTDELAY=-2`**: U-Boot non fa il conto alla rovescia (che si
  fermerebbe con *qualunque* tasto e lascerebbe un prompt invisibile
  sulla seriale); l'attesa la fa `sleep 2` nel bootcmd, che si interrompe
  **solo con Ctrl+C**.
- L'ambiente **non viene mai salvato**: all'avvio
  `Loading Environment from FAT... using default environment` è atteso.

### Lo splash "HomeTerminal Boot 1.0"

Circa un secondo dopo l'accensione il display mostra, su sfondo nero, la
scritta bianca **"HomeTerminal Boot 1.0"** al centro. U-Boot **non ha un driver per l'IT66122**: la patch
`0001-board-ti-am335x-HomeTerminal-boot-splash-on-the-Rev-D-HDMI.patch` aggiunge
`board/ti/am335x/hometerminal_splash.c`, che da `board_late_init()` fa a mano,
una volta, ciò che in Linux fanno tilcdc e it66121, **con gli stessi
valori** (letti dai registri della scheda accesa con Linux):

1. mux dei pin LCD e del reset del bridge (GPIO1_9);
2. `DPLL_DISP` a 64 MHz;
3. reset dell'IT66122 (20 ms basso) e controllo degli ID su I2C0, 0x4c;
4. accensione del bridge, uscita DVI, ingresso RGB, AFE per meno di
   80 MHz, generatore di DE (registri 0x90–0xB1, gli stessi della riga
   `DE gen:` di Linux);
5. LCDC a 32 MHz con le temporizzazioni del Raystar (800×480, h 40/48/40,
   v 13/3/29, sync negativi, clock invertito);
6. decompressione dell'immagine nel framebuffer e via il "mute".

L'immagine è `hometerminal_splash.rgb565.gz` (800×480 RGB565 grezzo, circa 7 KB in
gzip), incorporata in `u-boot.img` con `.incbin` e decompressa
direttamente nel framebuffer (750 KB, da `malloc`, allineato a 4 KiB).
Un solo modo video, niente EDID: con un altro display l'immagine potrebbe
non venire, l'avvio sì. Ogni errore stampa una riga `hometerminal: ...` sulla
seriale e l'avvio prosegue; se va tutto bene la riga è
`hometerminal: immagine sul display ..., video stabile`.

**Il framebuffer resta in uso dopo U-Boot**: l'LCDC continua a mostrarlo
finché tilcdc non lo riprogramma. `ft_board_setup()` aggiunge al device
tree passato a Linux un `/memreserve/` con quell'indirizzo, altrimenti il
kernel riuserebbe quella memoria mentre è ancora sullo schermo (752 KB
persi per sempre: accettato).

L'immagine la genera `recipes-bsp/u-boot/files/crea-splash-uboot` (Python
con Pillow, sul PC): 800×480, sfondo nero, la scritta (40 px, DejaVu Sans
Bold) stretta in larghezza per i pixel non quadrati del Raystar, RGB565
con retino ordinato. `hometerminal-boot.png` è la stessa immagine, da
guardare. Sullo schermo non c'è l'invito a premere Ctrl+C: il menu di
avvio (9.5) si apre lo stesso, nei 2 s dopo l'accensione della USB. Lo splash c'è
solo con **il nostro** U-Boot.

### Il bootcmd e il menu di avvio

L'ambiente del menu sta in `recipes-bsp/u-boot/files/am335x.env`, che la
recipe copia in `board/ti/am335x/` (U-Boot lo unisce da sé a quello della
scheda). Passa dal preprocessore C: commenti `/* */`, solo ASCII, niente
apostrofi.

| Variabile | Contenuto |
|---|---|
| `stdin` | `serial,usbkbd`: seriale e tastiera USB insieme |
| `stdout`, `stderr` | `serial`: durante un avvio normale il display mostra solo lo splash |
| `hometerminal_bootcmd` | `usb start; if sleep 2; then run hometerminal_avvio; fi; run hometerminal_menu` |
| `hometerminal_avvio` | l'avvio di sempre: `run findfdt; run init_console; run finduuid; run distro_bootcmd` |
| `hometerminal_menu` | mette `vidconsole` in `stdout`/`stderr`, poi `bootmenu -1` (senza tempo limite), poi due righe di aiuto |
| `hometerminal_fallito` | dopo un avvio dal menu non riuscito: i messaggi restano, `pause`, e si torna al menu |
| `bootmenu_0` … `bootmenu_4` | le voci (sotto) |

Le voci, numerate da 1 da `bootmenu`:

| N. | Voce | Comando |
|---|---|---|
| 1 | Avvio normale | `run hometerminal_avvio` |
| 2 | Avvio dalla microSD | `setenv boot_targets mmc0` e l'avvio |
| 3 | Avvio dalla eMMC | `setenv boot_targets mmc1` e l'avvio |
| 4 | Avvio con i messaggi del kernel sul display | `setenv optargs console=tty0 loglevel=7` e l'avvio |
| 5 | Riavvia | `reset` |
| 0 | Riga di comando di U-Boot | (la voce di uscita che `bootmenu` aggiunge sempre; la sceglie anche Esc) |

- Se un avvio scelto dal menu non riesce, o se non riesce l'avvio normale,
  si torna al menu.
- Il display come console di U-Boot è `hometerminal_video` (sempre nella patch
  0001): un dispositivo video che usa **lo stesso framebuffer dello
  splash**, con LCDC e IT66122 già accesi; si apre solo quando `stdout`
  nomina `vidconsole`, e allora pulisce lo schermo. Font 12×22: 66 colonne
  per 21 righe.
- La patch `0002` traduce `bootmenu`: il titolo "HomeTerminal Boot 1.0", la voce di
  uscita e la riga dei tasti.
- Costo: `usb start` a ogni avvio, 1–2 secondi in più.
- **Stato**: costruito, mai provato sulla scheda (prova 20 di
  [19-verifiche](../19-verifiche/context.md)): tastiera USB in U-Boot dietro l'hub e display come
  console sono le incognite. Ctrl+C dalla seriale apre lo stesso menu.

### `boot.scr` e `custom.itb`: due script, uno solo firmato

Il lavoro è diviso in due script U-Boot:

- **`boot.scr`** (da `boot-entry.cmd`, formato legacy) sta sulla FAT e
  **non è firmato**: per questo non decide niente di importante. Crea
  `fit_addr_r` (non esiste nell'ambiente di questa U-Boot) uguale a
  `kernel_addr_r` (0x82000000), carica `custom.itb`, **controlla l'esito
  del `load`** e fa `source ${fit_addr_r}#conf-1`.
- **`boot.cmd`** sta **dentro** il FIT come `script-1`, coperto dalla
  firma: stampa supporto (microSD o eMMC), partizione, nome, revisione e
  seriale della scheda (dall'EEPROM), memoria e MAC, costruisce i
  bootargs e chiama `bootm ${fit_addr_r}#conf-1`.

Regole per questi script (il parser hush **vecchio** di questa U-Boot):

- **niente apostrofi** dentro le stringhe fra virgolette (vengono presi
  per l'inizio di una stringa: "syntax error", "data abort", reset); nei
  commenti vanno bene;
- **niente caratteri non ASCII** in tutto il file;
- controllare il `load` prima del `source`: `source` senza un indirizzo
  valido ricade su `$loadaddr` ed esegue ciò che trova;
- `fit_addr_r` deve essere `kernel_addr_r`, non `scriptaddr` (0x80000000):
  il kernel si carica a 0x80008000 e sovrascriverebbe il FIT mentre lo
  copia ("new format image overwritten").

### La firma: cosa è firmato e dove sta la chiave

Il FIT (`recipes-bsp/boot-scripts/files/hometerminal.its`):

| Nodo | Contenuto | Hash |
|---|---|---|
| `kernel-1` | `zImage`, load ed entry 0x80008000 | sha256 |
| `fdt-1` | `board.dtb` (copia del dtb scelto da `HOMETERMINAL_DTB_NAME`) | sha256 |
| `script-1` | `boot.cmd` | sha256 |
| `conf-1` (predefinita) | kernel-1 + fdt-1 + script-1, con `signature-1`: `sha256,rsa2048`, chiave `hometerminal-fit-key`, firma di kernel, fdt e script, `required = "conf"` | |

`boot-hometerminal.bb` lo assembla con `mkimage -k <cartella della chiave> -f
hometerminal.its custom.itb`.

**La chiave pubblica in U-Boot.** Con `CONFIG_SPL_LOAD_FIT` il file
`u-boot.img` è a sua volta un FIT con il binario di U-Boot e **11 device
tree** (`CONFIG_OF_LIST`, da `am335x-evm` a `am335x-bonegreen-eco`); `MLO`
sceglie quello giusto (`am335x-boneblack` per la BBB, Rev D compresa) e
U-Boot lo usa per tutto, firma compresa. La classe `uboot-sign` metteva la
chiave solo in `u-boot.dtb`, che a runtime non si usa. La correzione, nel
bbappend di U-Boot:

1. `hometerminal_chiave_dtsi()`, chiamata in `do_configure`, crea un device tree
   vuoto, ci aggiunge la chiave con `mkimage -f auto-conf -K` (come fa
   `uboot-sign`), controlla che abbia `required = "conf"` e lo riscrive in
   sorgente come `arch/arm/dts/hometerminal-fit-key.dtsi` (fermando la build se
   qualcosa va storto: un `.dtsi` vuoto vorrebbe dire U-Boot senza chiave
   e senza errori);
2. `CONFIG_DEVICE_TREE_INCLUDES="hometerminal-fit-key.dtsi"` lo fa includere in
   **ogni** device tree che U-Boot compila, qualunque scelga `MLO` (anche
   il predefinito, se l'EEPROM non si leggesse).

Costo: circa 800 byte per device tree. `uboot-sign` resta acceso: il suo
`fit_check_sign` fa da controllo in più.

**Se la chiave cambia** bitbake ricostruisce da solo sia U-Boot sia
`custom.itb`: tutte e due le recipe hanno il `.crt` nei `file-checksums`.

**Stato**: verificato sul PC con `fit_check_sign` (lo stesso codice di
U-Boot): `custom.itb` passa; un FIT senza firma, firmato con un'altra
chiave, senza il nodo della firma o con un byte cambiato nel kernel viene
rifiutato. Sulla scheda da vedere (prova 17): dopo
`Using 'conf-1' configuration` deve comparire
`sha256,rsa2048:hometerminal-fit-key+`. Comandi in manuale, cap. 27.5, e in [18-comandi](../18-comandi/context.md).

### I bootargs

```
console=ttyS0,115200n8 root=/dev/mmcblk<n>p2 rw rootfstype=ext4 rootwait quiet ${optargs}
```

| Parte | Perché |
|---|---|
| `console=ttyS0,115200n8` | i messaggi solo sulla seriale. Scritto così e non con `${console}` di U-Boot, che vale `ttyO0` (il vecchio driver omap-serial): il kernel 6.12 lo correggeva con un avviso a ogni avvio |
| `root=/dev/mmcblk<n>p2` | `<n>` è il numero del supporto da cui è partito U-Boot: 0 microSD, 1 eMMC |
| `rootwait` | aspetta che la memoria sia pronta |
| `quiet` | sulla seriale solo avvisi ed errori: a 115200 baud il log completo allungava l'avvio di oltre 2 s. Tutto resta in `dmesg` e `journalctl` |
| `${optargs}` | vuota di solito; il menu di avvio ci mette `console=tty0 loglevel=7` (messaggi anche sul display); a mano si può dare `setenv optargs loglevel=8; boot` |

### Cosa si vede sul display, fase per fase

| Fase | Sul display |
|---|---|
| ROM e SPL (circa 1 s) | nessun segnale (il display può mostrare un suo messaggio) |
| U-Boot | **"HomeTerminal Boot 1.0"**, durante l'attesa di Ctrl+C e il caricamento del FIT |
| kernel, fino al driver HDMI | ancora "HomeTerminal Boot 1.0": l'LCDC legge ancora il framebuffer di U-Boot, che Linux non tocca |
| tilcdc e it66121 prendono l'uscita | **nero**: niente logo del kernel, e la console di testo non prende lo schermo finché nessuno ci scrive |
| `splash` | **psplash** con "HomeTerminal System 1.0", almeno 5 s e finché udev non ha preparato `/dev/fb0` |
| poi | il **menu delle modalità** |

I messaggi del kernel e di systemd vanno solo sulla seriale. La storia
(il logo del kernel provato e tolto, il nero fra psplash e il menu
risolto) è nel changelog di questo argomento.

## Diagramma: la sequenza di avvio

```mermaid
sequenceDiagram
    participant ROM as ROM AM335x
    participant SPL as MLO (SPL)
    participant UB as U-Boot
    participant FAT as FAT di boot
    participant K as Kernel
    ROM->>SPL: settori grezzi a 128 KiB (eMMC, o microSD con S2)
    SPL->>SPL: partito dalla eMMC: prima la microSD (board_boot_order)
    SPL->>UB: u-boot.img a 384 KiB, device tree am335x-boneblack
    UB->>UB: board_late_init, splash HomeTerminal Boot 1.0 (IT66122 a mano)
    UB->>UB: usb start, sleep 2 (Ctrl+C apre il bootmenu)
    UB->>FAT: distro_bootcmd, mmc0 poi mmc1: boot.scr (non firmato)
    FAT->>UB: load custom.itb a 0x82000000
    UB->>UB: source conf-1 di custom.itb, verifica RSA
    UB->>UB: boot.cmd firmato: bootargs con root=/dev/mmcblkNp2
    UB->>K: bootm conf-1, verifica RSA, zImage + board.dtb
    K->>K: tilcdc + it66121, il framebuffer di U-Boot resta riservato
```

## Per Claude: i file e come si cambiano

| File | Cosa |
|---|---|
| `recipes-bsp/boot-scripts/files/boot-entry.cmd` | diventa `boot.scr` (non firmato): carica `custom.itb` e fa `source ...#conf-1` |
| `recipes-bsp/boot-scripts/files/boot.cmd` | lo script firmato dentro il FIT: bootargs e `bootm` |
| `recipes-bsp/boot-scripts/files/hometerminal.its` | la struttura del FIT (nodi, hash, firma) |
| `recipes-bsp/boot-scripts/boot-hometerminal.bb` | assembla e firma `custom.itb` (`mkimage -k`), `.crt` nei `file-checksums` |
| `recipes-bsp/u-boot/u-boot-bb.org_%.bbappend` | fragment, `uboot-sign`, `hometerminal_chiave_dtsi()`, splash, ambiente del menu |
| `recipes-bsp/u-boot/files/*.cfg` | `enable-bootscr.cfg`, `enable-fit-verify.cfg`, `hometerminal-menu-avvio.cfg` |
| `recipes-bsp/u-boot/files/am335x.env` | l'ambiente: `hometerminal_bootcmd`, `hometerminal_avvio`, `hometerminal_menu`, `hometerminal_fallito`, `bootmenu_0..4` |
| `recipes-bsp/u-boot/files/0001-...patch` | `hometerminal_splash.c` (splash, `/memreserve/`, `hometerminal_video`) |
| `recipes-bsp/u-boot/files/0002-...patch` | `bootmenu` in italiano |
| `recipes-bsp/u-boot/files/crea-splash-uboot` | genera `hometerminal_splash.rgb565.gz` (sfondo nero, "HomeTerminal Boot 1.0") |

Regole:

- Script U-Boot e `am335x.env`: niente apostrofi nelle stringhe, solo
  ASCII; in `am335x.env` commenti `/* */` e `;` fra i comandi.
- `root=` e gli altri bootargs solo in `boot.cmd` (firmato), mai in
  `boot-entry.cmd`.
- Dopo una modifica a U-Boot controllare sul file costruito che la chiave
  ci sia ancora in tutti i device tree (comandi in
  [18-comandi](../18-comandi/context.md)).
- Le voci 2, 3, 4 del menu cambiano `boot_targets` o `optargs`:
  `hometerminal_salva` tiene i valori dell'accensione, `hometerminal_ripristina` li
  rimette prima di ogni voce e dopo un avvio non riuscito (dal
  2026-11-23). Una voce nuova che cambia una variabile deve fare lo
  stesso, se no un "Avvio normale" successivo la eredita.
- **Se cambia la chiave di firma** (`crypto/fit-image/hometerminal-fit-key.*`):
  bitbake rifà U-Boot e `custom.itb`. Con il MLO del 2026-11-23 nella
  eMMC non succede niente di strano: MLO carica il U-Boot della microSD,
  con la chiave nuova. Con una eMMC scritta prima, il U-Boot della eMMC
  ha la chiave vecchia e rifiuta il flasher nuovo: la prima volta va
  avviato con **S2** premuto. Dirlo all'utente.
- **MLO sceglie la microSD** (dal 2026-11-23, patch 0003 di U-Boot,
  `board_boot_order()`): partito dalla eMMC prova prima la microSD; è ciò
  che permette di riscrivere una scheda già scritta senza S2 (richiesta
  dell'utente). Non riaccendere `SPL_RAW_IMAGE_SUPPORT` (una microSD
  qualunque bloccherebbe l'avvio) e guardare la misura di
  `spl/u-boot-spl.bin` dopo ogni aggiunta a MLO (limite 0x1b000, circa
  7 KB liberi). Non provato sulla scheda: prova 21.
