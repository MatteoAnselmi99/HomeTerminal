---
status: draft
last_updated: 2026-11-23
phase: coding
related: [05-kernel/overview.md, 01-hardware/context.md, 04-boot/context.md, 05-kernel/changelog.md]
---


# Contesto — 05-kernel: il kernel

Ricavato dal manuale (`docs/HomeTerminal-Manuale.pdf`) e completato con le note per Claude in fondo. La fonte che vince resta il codice del layer.

## Il kernel


### Versione e configurazione

`linux-bb.org` **6.12.34** (`6.12.34-ti-arm32-r12`), profilo BSP
`bb_org-6_12` della macchina beaglebone. Base: **`bb.org_defconfig`**, il
defconfig ufficiale di BeagleBoard, non sostituito. Sopra, due fragment
(in `KERNEL_CONFIG_FRAGMENTS`, con il percorso assoluto come vuole
`setup-defconfig.inc`):

- **`no-dht11.cfg`**: `# CONFIG_DHT11 is not set` (eredità del progetto di partenza);
- **`display-hdmi.cfg`**: la catena video della Rev D, tutta **built-in**:

| Opzione | A cosa serve |
|---|---|
| `CONFIG_DRM`, `CONFIG_DRM_TILCDC` | il controller video LCDC dell'AM335x |
| `CONFIG_DRM_ITE_IT66121` | il bridge HDMI (il driver gestisce anche l'IT66122) |
| `CONFIG_DRM_DISPLAY_CONNECTOR` | il nodo `hdmi-connector` del device tree |
| `CONFIG_DRM_FBDEV_EMULATION`, `CONFIG_FB` | il framebuffer `/dev/fb0` emulato da DRM (lo usano psplash, menu e meteo) |
| `CONFIG_FRAMEBUFFER_CONSOLE` (+ `_DETECT_PRIMARY`) | la console di testo sul display (il login di riserva) |
| `# CONFIG_LOGO is not set` | niente logo durante il kernel |
| `CONFIG_FRAMEBUFFER_CONSOLE_DEFERRED_TAKEOVER` | la console prende lo schermo solo alla prima scrittura su un terminale del display: niente testo né cursore durante l'avvio |

Le opzioni di DRM e fbcon sono già così in `bb.org_defconfig`: scriverle
serve a far avvisare `merge_config` se una dipendenza le spegnesse. Resta
attivo anche il driver del TDA998x, per le schede Rev A–C.

Opzioni utili già presenti: `TASK_IO_ACCOUNTING`, `TASK_DELAY_ACCT` (per
iotop), `IKCONFIG_PROC` (`/proc/config.gz`), `PSI`, `CGROUPS`,
`PERF_EVENTS`. **Manca `CONFIG_INPUT_MOUSEDEV`**: niente `/dev/input/mice`
(per questo il demone gpm è spento).

### Il device tree

Nel FIT entra **un** device tree, `am335x-boneblack-revd.dtb` (già nel
kernel 6.12 di BeagleBoard), che include `am335x-boneblack-ite-hdmi.dtsi`:
nodo `lcdc` attivo, bridge `ite,it66122` su I2C0 a 0x4c con reset su
GPIO1_9 e interrupt su GPIO1_25, connettore `hdmi-connector` di tipo "a",
audio HDMI via McASP0. La patch 0003 vi aggiunge le proprietà del
generatore di DE. Verificato nel FIT: c'è `ite,it66122` e il modello
"BeagleBone Black rev D", nessuna traccia di `nxp,tda998x`.

### Le patch

| Patch | Cosa fa |
|---|---|
| `0001-drm-tilcdc-inverted-pixel-clock-for-the-ITE-IT6612x-...` | per un bridge `ite,it66121`/`ite,it66122` tilcdc usa una configurazione sua: **clock dei pixel invertito**, sync sul fronte di DE, burst DMA 8, soglia FIFO 3. Prima usava quella generica, senza inversione, mentre il TDA998x delle Rev C, cablato allo stesso modo, ha sempre avuto il clock invertito |
| `0002-drm-bridge-it66121-DE-sync-generator-and-DVI-mode-...` | il chip **rigenera DE e sync** dai fronti dei sync in ingresso (registri 0x90–0xA6 e 0xB1 della guida di programmazione ITE) invece di fidarsi del DE dell'AM335x, e può uscire in **DVI**; tutto acceso da proprietà del device tree. A ogni impostazione del modo scrive in dmesg la riga `DE gen:` |
| `0003-ARM-dts-am335x-boneblack-ite-hdmi-IT66122-generates-...` | attiva quelle proprietà nel device tree della Rev D (`ite,generate-de`, `ite,generate-sync`, `ite,force-dvi`, `pghrs 2`, `pgvrs 8`, DE −1 riga) |
| `0004-wifi-mt7601u-no-WARN-for-out-of-range-EEPROM-power-...` | la EEPROM della chiavetta ha valori di potenza che usano più dei 6 bit previsti; il driver teneva già i 6 bit bassi ma con `WARN_ON` stampava circa 14 tracce dello stack a ogni inserimento e segnava il kernel "tainted". Ora una sola riga di avviso; la potenza è quella di prima |
| `0005-drm-tilcdc-no-atomic-shutdown-when-the-probe-is-defe...` | il primo probe di tilcdc si rinvia (il bridge su I2C0 arriva dopo); nello smontaggio chiamava `drm_atomic_helper_shutdown()` con il CRTC senza stato: un `WARN_ON` nascosto da `quiet` e l'errore "Disabling all crtc's during unload failed with -12". Ora si chiama solo se il device era registrato |

**Il "purple line"** (colonna viola a sinistra, riga bianca in basso) è
il difetto noto delle Rev D con l'IT66122, discusso nel forum di
BeagleBoard ("BBB RevD (and Industrial) IT66122 issues"). Le patch
0001–0003 sono ricavate da quelle del thread (Harshkumar per il 5.15,
Konstantin per meta-ti 6.12), ridotte all'essenziale (le originali
riscrivevano anche EDID, connettore, interrupt e audio: circa 600 righe).
**Una correzione voluta**: lì l'inizio verticale di DE era calcolato con il
*front porch*, mentre la guida ITE conta dal fronte del sync (*sync + back
porch*). Con le temporizzazioni del Raystar la formula del thread avrebbe
messo l'area attiva 16 righe fuori posto. Provato il 2026-10-11:
funziona. La riga di dmesg:

```
it66121 0-004c: DE gen: 800x480 clk 32000 h 40/48/40 v 13/3/29 -hsync -vsync -> HDE 88-888 HRS 2-50 VDE 31-511 VRS 8-11 sync regenerated, video NOT stable
```

Se mai restasse un difetto, è questa riga a dire di quanto spostare
(`ite,de-hofs`, `ite,de-vofs` nella patch 0003). "video NOT stable" è
innocuo: il driver legge lo stato subito dopo aver scritto i registri.

### I moduli

L'immagine installa **tutti i moduli** (`kernel-modules`, circa 33 MB su
disco; si caricano solo quando servono). Prima non ce n'era nessuno:
`NO_RECOMMENDATIONS` butta via `MACHINE_EXTRA_RRECOMMENDS`. Fra quelli
usati: `zram`; `nf_tables` e `nft_*` (firewall); `tun`, `bridge`, `veth`,
`wireguard`; `mt7601u`, `cfg80211`, `mac80211` e i driver delle altre
chiavette; `usb-storage`, `exfat`, `ntfs3` (chiavette e dischi);
`cp210x`, `ch341`, `ftdi_sio`, `cdc-acm` (adattatori USB-seriale);
`evdev`.

### Messaggi del kernel che sembrano errori e non lo sono

Con `quiet` sulla seriale restano solo avvisi ed errori. Quelli noti e
innocui:

| Messaggio | Cos'è |
|---|---|
| `omap_voltage_late_init: Voltage driver support not added` | il vecchio strato di tensioni di mach-omap2 non ha un driver per l'AM335x: le tensioni le tiene il PMIC TPS65217 |
| `ti-sysc 44e31000.target-module: probe ... failed with error -16` (e `48040000`) | i due timer sono già del timer di sistema e ti-sysc li lascia stare. Cambiare `-EBUSY` in `-ENXIO` per zittirlo cambierebbe il comportamento: lasciato |
| `...mpu@0:fck: device ID is greater than 24` (e `pmu@0`) | un alias di clock con un nome troppo lungo per clkdev; quei due device non lo usano |
| `debugfs: Directory '49000000.dma' with parent 'dmaengine' already present!` | l'EDMA registra due dispositivi con lo stesso nome: manca solo una cartella di debug |
| `l3-aon-clkctrl:0000:0: failed to disable` | il clock del modulo di debug, nel dominio sempre acceso, non si spegne |
| `wkup_m3_ipc ... -517` seguito da `CM3 Firmware Version` | `-EPROBE_DEFER`: riprova e riesce |
| `PM: bootloader does not support rtc-only!` | una modalità di sospensione non usata |
| `Cannot find any crtc or sizes` (due volte) | il framebuffer viene creato prima che l'EDID sia letto |
| `mt7601u: EEPROM power value 0x.. out of range` | la riga lasciata dalla patch 0004 |

Le "martian source" delle risposte DHCP in broadcast non compaiono più:
`procps_%.bbappend` mette `log_martians=0` nel `sysctl.conf`.

**Attenzione a `quiet`**: un errore può avere sotto una traccia
`WARN_ON` nascosta (livello avviso). Per vederla `dmesg`, e
`cat /proc/sys/kernel/tainted` deve dire 0.

## Per Claude: cambiare il kernel

- Le opzioni si cambiano con un **fragment `.cfg`** nuovo in
  `recipes-kernel/linux/files/`, aggiunto a `SRC_URI` e a
  `KERNEL_CONFIG_FRAGMENTS` (con `${UNPACKDIR}/`) nel bbappend. **Mai** un
  file chiamato `defconfig`.
- Controllo: `grep CONFIG_<OPZIONE> build/tmp/work/beaglebone_hometerminal-poky-linux-gnueabi/linux-bb.org/6.12.34+git/build/.config`.
- Le patch HDMI 0001–0003 vanno tenute insieme; i valori del generatore
  di DE si correggono nella 0003 (`ite,de-hofs`, `ite,de-vofs`) leggendo
  la riga `DE gen:` di `dmesg`.
- Il device tree entra nel FIT come `board.dtb`: cambiarlo vuol dire
  rifirmare il FIT (lo fa bitbake).
- Un messaggio d'errore con `quiet` può nascondere una traccia
  `WARN_ON`: guardare `dmesg` e `/proc/sys/kernel/tainted`.
