---
status: draft
last_updated: 2026-11-29
phase: coding
related: [04-boot/context.md]
---

# Changelog — 04-boot

## 2026-11-29
- Splash di U-Boot nero con la scritta bianca "HomeTerminal Boot 1.0"
  al centro (`crea-splash-uboot` senza foto: niente più immagine di
  partenza; `hometerminal-boot.png` per guardarla; in gzip circa 7 KB).
  Niente più invito a premere Ctrl+C sullo schermo: il menu si apre lo
  stesso.
- Titolo di `bootmenu` (patch 0002) "*** HomeTerminal Boot 1.0 ***",
  prompt `HomeTerminal-Bootloader > `, variabili dell'ambiente
  `hometerminal_*`, file `hometerminal_splash.c`; la chiave di firma si
  chiama `hometerminal-fit-key` (stessa coppia di chiavi, file
  rinominati in `crypto/fit-image`).

## 2026-11-23 (notte)
- **MLO prova prima la microSD** quando la ROM parte dalla eMMC (patch
  0003 di U-Boot, `board_boot_order()`; `microsd-prima.cfg` senza
  `SPL_RAW_IMAGE_SUPPORT` né `SPL_OS_BOOT`): una scheda già scritta si
  riscrive con la microSD del flasher senza S2. MLO da 110 976 a 104 032
  byte. Da provare: prova 21.

## 2026-11-23 (sera)
- Menu di avvio: `hometerminal_salva` e `hometerminal_ripristina` in `am335x.env`;
  le voci microSD, eMMC e "con i messaggi" non lasciano più cambiati
  `boot_targets` e `optargs` dopo un avvio non riuscito.

## 2026-11-23
- `hometerminal.itb` → **`custom.itb`** (nome sulla FAT: `boot-hometerminal.bb`,
  `boot-entry.cmd`, `IMAGE_BOOT_FILES`). Chiave invariata: il U-Boot già
  nella eMMC avvia anche la microSD nuova, senza S2.

## 2026-10-26
- Menu di avvio con **Ctrl+C**: tastiera USB (coda di interrupt per
  MUSB), console multipla nell'ambiente, `hometerminal_video` sul framebuffer
  dello splash, `bootmenu` in italiano, `bootdelay=-2` + `sleep 2`.

## 2026-10-25
- Splash di U-Boot con un'immagine propria, il nome del progetto e
  l'invito a premere Ctrl+C; via il logo del kernel e
  i suoi bootargs; `console=ttyS0,115200n8` scritto nei bootargs.

## 2026-10-24
- Splash in U-Boot (`hometerminal_splash.c`, IT66122 programmato a mano,
  `/memreserve/` per il framebuffer).
- **Firma davvero controllata**: la chiave pubblica non era in nessun
  device tree di `u-boot.img`; ora `hometerminal-fit-key.dtsi` incluso in tutti.
- `quiet` nei bootargs.

## Prima del 2026-10-10
- Catena firmata ereditata dal progetto di partenza.
