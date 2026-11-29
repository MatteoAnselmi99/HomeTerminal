---
status: draft
last_updated: 2026-11-23
phase: coding
related: [01-hardware/overview.md, 04-boot/context.md, 05-kernel/context.md, 01-hardware/changelog.md]
---


# Contesto — 01-hardware: l'hardware

Ricavato dal manuale (`docs/HomeTerminal-Manuale.pdf`) e completato con le note per Claude in fondo. La fonte che vince resta il codice del layer.

## Hardware


### La scheda: BeagleBone Black Rev D

| | |
|---|---|
| SoC | TI AM3358 (Sitara): Cortex-A8 a 1 GHz, ARMv7-A, NEON, hard-float |
| GPU | PowerVR SGX530, **non usata** (driver solo per il kernel di TI) |
| RAM | 512 MB DDR3L |
| eMMC | **16 GB** (le Rev C ne hanno 4, le Rev A/B 2: è da qui che si è capito di avere una Rev D) |
| HDMI | connettore micro-HDMI (tipo D); chip **ITE IT66122** su I2C0 all'indirizzo 0x4c, reset su GPIO1_9, interrupt su GPIO1_25 |
| Ethernet | 10/100 Mbit/s (switch CPSW dell'AM335x), in Linux `eth0` |
| USB | **una** porta host tipo A, al massimo **500 mA** (limitatore TPS2051, non regolabile); una mini-USB client |
| Alimentazione | jack 5 V (consigliati almeno 2 A) o mini-USB; PMIC TPS65217 (gestisce anche il pulsante POWER) |
| Console seriale | header J1, 3,3 V TTL, 115200 8N1; in Linux `ttyS0` |
| EEPROM | nome `A335BNLT`, revisione `00D0` (lo script di avvio stampa "Revisione rilevata: D") |
| LED | quattro LED utente USR0–USR3 vicino al connettore Ethernet |
| Pulsanti | **S2** (BOOT: avvio dalla microSD), **POWER** (vicino al jack), **RESET** |

**Perché la revisione conta.** Nella Rev D BeagleBoard ha sostituito il
chip HDMI: l'NXP TDA19988 delle Rev A–C (I2C 0x70) non si produce più ed
è diventato un ITE IT66122 (0x4c). Le due versioni vogliono device tree
diversi:

| Revisione | Device tree | Chip HDMI |
|---|---|---|
| A, B, C | `am335x-boneblack.dtb` | NXP TDA19988 |
| **D** | `am335x-boneblack-revd.dtb` | ITE IT66122 |

Con il device tree sbagliato la scheda parte lo stesso, ma l'HDMI no, e
a ogni avvio compare `tda998x 0-0070: failed to read version: -121`
(-121 = `EREMOTEIO`: il driver cerca un chip che non c'è). Agli inizi del
progetto quell'errore aveva fatto spegnere tutta la grafica del kernel;
il problema era il device tree.

**Pin occupati.** L'uscita video usa i pin LCD del connettore P8
(da P8.27 a P8.46): con l'HDMI attivo non sono disponibili come GPIO.

### Il display: Raystar RFF700G-1IW-DHN

| | |
|---|---|
| Diagonale e risoluzione | 7", **800×480**, 16:9 |
| Pannello | TFT TN, trasmissivo, anti-riflesso; area attiva 154,08 × 85,92 mm |
| Pixel | **non quadrati**: 0,193 × 0,179 mm |
| Ingresso | HDMI (scheda di controllo integrata) |
| Touch | nessuno (la "N" finale del codice) |
| Modo dichiarato via EDID | 800×480, pixel clock 32 MHz, orizzontale 40/48/40, verticale 13/3/29 (front porch / sync / back porch), sync negativi: circa **66 Hz** |
| Alimentazione | circa **2,4 A a 5 V** (0,9 A la scheda, 1,5 A la retroilluminazione) |
| Connettore a 40 poli sul retro | piedinatura del Raspberry Pi: **non va collegato alla BeagleBone** |

Dal codice: `F` = TFT, `F` = 800×480, `700` = 7"; `1` = pannello con
scheda di controllo, `I` = trasmissivo, `W` = LED bianchi, `N` = senza
touch. Da non confondere con il pannello nudo `RFF700G-A..` (ingresso
RGB parallelo, niente HDMI).

**Conseguenze sul software.**

- Il modo dell'EDID non ha 60 Hz esatti: se mai si forzasse un modo,
  **non** scrivere `video=HDMI-A-1:800x480@60`, il kernel ne calcolerebbe
  uno diverso da quello che usano U-Boot e il chip HDMI.
- Un'immagine 16:9 va **stretta** a 800×480 senza ritagli; un'immagine con
  altre proporzioni va prima ritagliata a 16:9. Se no a schermo appare
  allargata del 7%. Lo fanno gli script che generano gli splash.
- Il pin 18 dell'HDMI porta 5 V *dalla* scheda al display solo per
  leggere l'EDID: non lo alimenta.

### USB: hub, tastiera, chiavetta WiFi

**L'hub.** La porta host dà al massimo 500 mA: tastiera e chiavetta WiFi
(con picchi di qualche centinaio di mA in trasmissione) sarebbero al
limite, e quando interviene il limitatore la porta si spegne e si perdono
**tastiera e WiFi insieme**. Per questo un hub **alimentato**: scelto un
**ORICO a 7 porte** (CL7U-U3-05), USB 3.0 che sulla BBB va a velocità USB
2.0, alimentato da un caricatore USB-C, dichiarato **senza backfeeding**
(non rimanda 5 V verso la scheda, che altrimenti potrebbe restare mezza
accesa da spenta).

Consumi indicativi sull'hub: tastiera 50–100 mA, MT7601U fino a 300 mA,
chiavetta di memoria 100–200 mA, l'hub stesso 50–100 mA. Se
l'alimentazione non basta, la chiavetta WiFi è la prima a cadere (in
`dmesg` "USB disconnect" e reset della porta).

**La tastiera.** Qualsiasi tastiera USB HID, anche senza fili con
ricevitore (i Logitech Unifying sono nel kernel). Layout **italiano** su
console, Weston e Qt; in U-Boot il layout è **americano** (U-Boot non ha
la mappa italiana). Il mouse non si usa: collegato, non fa niente
([09-modalita-e-menu](../09-modalita-e-menu/context.md)). Niente Bluetooth: la scheda non ce l'ha.

**La chiavetta WiFi: MT7601U.**

- solo **2,4 GHz**, 802.11n a 150 Mbit/s;
- driver `mt7601u` (modulo del kernel), firmware `mt7601u.bin` dal
  pacchetto `linux-firmware-mt7601u` (senza, `wlan0` non compare);
- database regolatorio **firmato** (`wireless-regdb-static`): il kernel ha
  `CFG80211_REQUIRE_SIGNED_REGDB`, e senza resterebbe sulle regole
  "mondiali", senza i canali 12 e 13.

Le chiavette si scelgono per **chip**, non per marca (lo stesso modello
cambia chip fra una versione e l'altra). Altre che il kernel supporta già
(moduli installati): RT5370 (`rt2800usb`), AR9271 (`ath9k_htc`, per
esempio il TL-WN722N **solo v1**), MT7610U (`mt76x0u`, anche 5 GHz),
MT7612U (`mt76x2u`). Da evitare le Realtek RTL8812AU/8811AU (nessun
driver) e le chiavette WiFi 6. Cambiando chip vanno cambiati il pacchetto
del firmware in `wifi.bb`.

### Alimentazione

**Tre alimentatori separati** su una ciabatta con interruttore:

| Cosa | Alimentatore |
|---|---|
| BeagleBone | 5 V 3 A, spina 5,5×2,1 mm centrale positivo |
| Display | un altro 5 V 3 A identico (il display consuma 2,4 A) |
| Hub USB | caricatore USB-C da telefono, 5 V |

Perché separati e non uno solo: niente da montare, nessun rischio di
invertire la polarità, un guasto spegne un pezzo solo, e costa meno.
Le masse si uniscono già lungo i cavi HDMI e USB: è normale.

- **Mai** alimentare il display o l'hub dalla USB della BeagleBone, né la
  scheda dall'hub.
- **Accensione**: l'ordine non conta.
- **Spegnimento**: mai togliere corrente con la scheda accesa (l'ext4 si
  può rovinare). Prima `sudo poweroff` (o una pressione breve del
  pulsante POWER, che dovrebbe fare lo stesso: non ancora provato), poi,
  a LED spenti, la ciabatta.

Per un futuro montaggio in un contenitore è stato valutato un
alimentatore unico 5 V da almeno 5 A con distribuzione su morsetti Wago e
cavetti 5,5×2,1 da 18 AWG (il manuale, cap. 6, ha i modelli).

### microSD ed eMMC

| | microSD | eMMC |
|---|---|---|
| ROM dell'AM335x | tentata **dopo** la eMMC, o per prima tenendo premuto **S2** | tentata per prima |
| In U-Boot | `mmc 0` | `mmc 1` |
| In Linux | `/dev/mmcblk0` | `/dev/mmcblk1` (con `mmcblk1boot0`, `mmcblk1boot1`) |
| Rootfs | `/dev/mmcblk0p2` | `/dev/mmcblk1p2` |

Lo script di avvio firmato usa il numero di U-Boot per scegliere
`root=/dev/mmcblk<n>p2`: la stessa immagine funziona da tutte e due. Per
sapere quale disco è quale senza fidarsi dei numeri:

```bash
for d in /sys/block/mmcblk?; do echo "$d: $(cat $d/device/type) $(cat $d/device/name)"; done
```

`type` vale `SD` per la microSD e `MMC` per la eMMC. `lsblk` conta in
GiB: una eMMC da 16 GB appare come circa 14,5–14,9G.

## Per Claude: dove l'hardware entra nel codice

| Fatto dell'hardware | Dove conta |
|---|---|
| Rev D, IT66122 | `HOMETERMINAL_DTB_NAME` (macchina), patch 0001–0003 del kernel, `hometerminal_splash.c` nella patch 0001 di U-Boot (il bridge programmato a mano) |
| 800×480, EDID 32 MHz, h 40/48/40, v 13/3/29, sync negativi | `hometerminal_splash.c` (LCDC di U-Boot), patch 0003 (valori del generatore di DE), nessun `video=` nei bootargs |
| 16 linee, cablaggio "straight" | RGB565 ovunque: Qt linuxfb, `gbm-format=rgb565` in `weston.ini`, i giochi in `schermo.c`, gli script delle immagini (retino) |
| pixel non quadrati | `crea-splash`, `crea-splash-uboot`, `crea-risorse`, `crea-icone`: ritaglio a 16:9 e poi 800×480 |
| LED `beaglebone:green:usr0..3` | `hometerminal-onda.c` (programma `onda`) e `scrivi` del flasher |
| seriale `ttyS0` a 115200 | `console=ttyS0,115200n8` in `boot.cmd`, `serial-getty@ttyS0` |
| una USB da 500 mA, MUSB | hub alimentato; in U-Boot la tastiera vuole la coda di interrupt (`hometerminal-menu-avvio.cfg`) |
| MT7601U | firmware `linux-firmware-mt7601u` in `wifi.bb`, patch 0004 del kernel |
| tastiera americana in U-Boot | i comandi da dare nella riga di comando di U-Boot |
| pulsante POWER (TPS65217) | `HandlePowerKey=poweroff` di logind (predefinito), mai provato |

Per un'altra revisione o un altro display: cambiano device tree, patch
0003, `hometerminal_splash.c` (che non legge l'EDID) e le immagini.
