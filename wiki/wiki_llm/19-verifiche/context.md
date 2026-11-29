---
status: draft
last_updated: 2026-11-29
phase: coding
related: [19-verifiche/overview.md, 16-prove-sul-pc/context.md, 19-verifiche/changelog.md]
---


# Contesto — 19-verifiche: le verifiche

Le verifiche fatte, i metodi e le prove da fare sulla scheda; il manuale ne riassume lo stato (cap. 22).

## Stato delle verifiche

Al 2026-11-29 (l'elenco completo delle prove da fare è più sotto):

| Componente | Stato |
|---|---|
| Avvio dalla microSD e dalla eMMC, kernel, rootfs | **provato sulla scheda** |
| Display HDMI senza "purple line" | **provato sulla scheda** (2026-10-11) |
| psplash | **provato sulla scheda** con l'immagine di allora; quella nera con "HomeTerminal System 1.0" (2026-11-29) da vedere (prova 15bis) |
| Splash di U-Boot | visto nella prova del flasher del 2026-10-25 con l'immagine di allora; quello nero con "HomeTerminal Boot 1.0" (2026-11-29) da vedere (prove 15 e 15bis) |
| Firma del FIT controllata da U-Boot | provato sul PC (`fit_check_sign`); da vedere sulla scheda (prova 17) |
| Menu di avvio di U-Boot (Ctrl+C) | costruito (prova 20) |
| `hometerminal-flasher` | **provato dall'utente**: funziona |
| Riscrittura della eMMC senza S2 (MLO che prova prima la microSD, 2026-11-23) | costruito (prova 21) |
| Allargamento del rootfs | provato sul PC su un file; a sistema acceso da vedere |
| Utente (oggi `utente`), root solo dalla seriale, SSH a chiave | **provato sulla scheda** (anche dopo PAM, 2026-10-24) |
| WiFi: firmware, associazione, DHCP con l'hub | **provato sulla scheda** (2026-10-13) |
| `~/wifi` | provato sul PC con un `wpa_cli` finto |
| Menu e modalità | **provati sulla scheda** nella versione LVGL (2026-10-13); la versione Qt provata sul PC |
| Meteo | versione LVGL sulla scheda; versione Qt e dati a scelta provati sul PC (anche https dal rootfs) |
| `meteo-imposta` | provato sul PC |
| Space Invaders | **provato sulla scheda** (prima versione); Tetris, Pac-Man, ping-pong provati sul PC |
| Scrivania Weston | **provata sulla scheda** nella versione del 2026-10-24 (senza icone); la versione con icone, foot e solo tastiera provata sul PC (`prova-scrivania`) |
| `reti` | avviato nella scrivania sulla scheda (versione LVGL, 2026-10-24); la versione Qt provata sul PC |
| Server della casa | provati sul PC |
| Foto (`foto`, 2026-11-23) | provato sul PC (prova 13quater) |
| Nomi generici, immagini di avvio nere, licenza MIT (2026-11-29) | costruiti; rootfs, FAT di boot e firma controllati |
| opkg | il feed risponde dal PC; `opkg update` sulla scheda da provare |
| zram, NTP, DNS reale, GPIO, I2C, adattatori seriali, pulsante POWER | da provare |

## Verifiche, metodi e prove da fare

Cosa è stato verificato, con quale metodo, cosa no, e cosa provare sulla
scheda. Stato al **2026-10-10**: l'immagine si costruisce senza errori né
warning (a parte quello sulla distribuzione host non validata), **ma non
è mai stata avviata sulla BeagleBone**.

### Metodo: i binari ARM eseguiti sul PC

Senza la scheda, i programmi del rootfs costruito si possono lanciare
sul PC con **qemu-arm in modalità utente** (emula la CPU, non la
macchina). qemu-arm è quello costruito da Yocto:

```bash
R=~/HomeTerminal/build/tmp/work/beaglebone_hometerminal-poky-linux-gnueabi/hometerminal-image/1.0/rootfs
Q=~/HomeTerminal/build/tmp/sysroots-components/x86_64/qemu-native/usr/bin/qemu-arm
env -i HOME=/tmp TERM=xterm LANG=it_IT.UTF-8 LC_NUMERIC=C.UTF-8 PATH=/usr/bin:/usr/sbin \
    QEMU_LD_PREFIX=$R $Q -L $R $R/usr/bin/nvim --version
```

`-L` e `QEMU_LD_PREFIX` fanno trovare a qemu il loader e le librerie
ARM dentro il rootfs. Limiti da conoscere (anche in
[17-trappole](../17-trappole/context.md)):

- **nessun terminale**: glibc 2.43 usa l'ioctl `TCGETS2` per
  `isatty`/`tcgetattr`, e questo qemu-user non lo traduce. Ogni programma
  crede di non avere un terminale ("Must run ranger from terminal"). Le
  interfacce a schermo (ranger, nvim, htop, mc) non si possono provare
  così; i test vanno fatti in modo non interattivo;
- i **link simbolici assoluti** del rootfs (`/usr/bin/ls ->
  /usr/bin/ls.coreutils`) puntano al PC: si lancia il binario vero
  (`ls.coreutils`, `bash.bash`);
- qualche apertura di file non viene rediretta nel rootfs (figlet non
  trova i suoi caratteri se non gli si passa `-d $R/usr/share/figlet`);
- un programma che lancia **altri programmi ARM** (gcc che lancia cc1,
  as, ld) non funziona da solo: il sottoprocesso parte senza qemu. Si
  aggira chiedendo a gcc i comandi (`gcc -###`) ed eseguendoli uno per
  uno con qemu davanti (al posto di `collect2` si lancia direttamente
  `ld`).

### Cosa è stato verificato

#### Nomi senza il nome del progetto sulla scheda (2026-11-23)

Build `bitbake hometerminal-flasher` del 2026-11-23, con le recipe e i file
rinominati (elenco nel changelog di [02-build-e-layer](../02-build-e-layer/changelog.md)).

| Cosa | Come | Esito |
|---|---|---|
| nessun nome con il nome del progetto | `find <rootfs> -iname '*hometerminal*'` nei rootfs di `hometerminal-image` e `hometerminal-flasher` | nessuno |
| programmi, unità, preset, utente | `ls`, `/etc/passwd` nel rootfs | `/usr/bin/menu`, `meteo`, `meteo-imposta`, `giochi` (e i collegamenti `invaders`, `tetris`, `pacman`, `pong`), `reti`, `file-server`, `monitor`, `custom-pihole`, `firewall`, `/usr/sbin/monitord`; `menu.target` e `applica@*` abilitati come prima; `10-custom.preset`, `98-<pacchetto>.preset`; utente `monitor` |
| feed opkg | `/etc/opkg/base-feeds.conf` | `uri-beaglebone-0` (l'indirizzo resta `.../ipk/beaglebone_hometerminal`) |
| FAT di boot | `mdir` sui primi 72 MB dei due `.wic.xz` | `MLO`, `boot.scr`, `custom.itb`, `u-boot.img`; `boot.scr` carica `custom.itb` |
| firma | `fit_check_sign -f custom.itb -k <dtb di am335x-boneblack>` | `sha256,rsa2048:hometerminal-fit-key+`, uscita 0 |
| flasher | rootfs | `/usr/share/flasher/image.wic.xz`, `.bmap`, `nome`; `/usr/libexec/flasher/scrivi`, `/usr/bin/onda` |
| meteo, menu, impostazioni | `recipes-meteo/meteo/files/pc/prova-sul-pc` | tutte le prove OK, screenshot come prima |
| `reti` | `recipes-networking/reti/files/pc/prova-sul-pc` | OK |
| le quattro finestre dei server e `applica` | `recipes-core/servizi/files/pc/prova-sul-pc` | tutte le prove OK (con `custom-pihole`), regole `nft -c` valide, `smb.conf` giusto |
| giochi | `make pc`, Tetris e la scelta per 3000 fotogrammi | OK; record in `~/.local/share/giochi/` |
| scrivania | `recipes-graphics/wayland/files/pc/prova-scrivania` | tutte le prove OK, comprese **Invio** e Ctrl+Invio che aprono una volta sola: la patch 0001 cambiata il 2026-10-26 sera è in questa immagine |

**Non provato**: niente sulla scheda; serve scrivere il flasher nuovo.

#### MLO che prova prima la microSD (2026-11-23, notte)

Build `bitbake hometerminal-flasher` del 2026-11-23 notte, con la patch 0003 di
U-Boot e `microsd-prima.cfg`.

| Cosa | Come | Esito |
|---|---|---|
| la scelta in MLO | `objdump -d spl/u-boot-spl`, `board_boot_order` | se la ROM dice 9 (MMC2, la eMMC) la lista è 8 (MMC1, la microSD) e poi 9; da ogni altro dispositivo solo quello della ROM |
| opzioni | `.config` e `nm` di `u-boot-spl` | `SPL_RAW_IMAGE_SUPPORT` e `SPL_OS_BOOT` spenti (niente `spl_set_header_raw_uboot`); i caricatori MMC1, MMC2 e MMC2_2 ci sono |
| misura | `spl/u-boot-spl.bin` | 103 512 byte su 110 592 di `CONFIG_SPL_MAX_SIZE` (prima 110 456); `MLO` 104 032 |
| immagini | MLO grezzo a 128 KiB e nella FAT, `u-boot.img` a 384 KiB, dei due `.wic.xz` | uguali a quelli costruiti; il flasher contiene l'`hometerminal-image` nuova |
| firma | `fit_check_sign` | `sha256,rsa2048:hometerminal-fit-key+` |
| nomi | `find <rootfs> -iname '*hometerminal*'` | nessuno |

**Non provato**: niente sulla scheda (non c'è un AM335x in qemu): prova 21.

#### Foto e menu di U-Boot (2026-11-23, sera)

Build `bitbake hometerminal-flasher` del 2026-11-23 sera.

| Cosa | Come | Esito |
|---|---|---|
| foto nel rootfs | `ls` | `/usr/bin/foto`, `/usr/share/foto/foto-01.png`...`05` (1,8 MB), `foto-64.png`; in `weston.ini` l'icona Foto prima di Menu |
| il visore | `qemu-arm -L <rootfs> <rootfs>/usr/bin/foto -o f.png -n N` per N da 1 a 6 | le cinque foto centrate su nero, mai ingrandite, "N / 5" in basso a destra; la sesta torna alla prima |
| nomi | `find <rootfs> -iname '*hometerminal*'` | nessuno |
| menu di U-Boot | l'ambiente iniziale nel deploy (`u-boot-bb.org-initial-env`) | `hometerminal_salva`, `hometerminal_ripristina` e le voci 0-3 che li usano |

**Non provato**: il menu di U-Boot su una scheda vera (niente AM335x in
qemu); le foto sul Raystar (prova 13quater).

#### Sotto emulazione (qemu-arm)

| Cosa | Esito |
|---|---|
| `nvim --version` | NVIM v0.12.6, Release, Lua 5.1 |
| nvim headless: `vim.treesitter.language.add` per c, lua, vim, vimdoc, query, markdown, markdown_inline | tutti caricati |
| nvim headless: `:help` | si apre (filetype help, 157 righe) |
| ranger: import di **tutti gli 80 moduli** (`pkgutil.walk_packages`) | 0 falliti |
| `ranger --version` | 1.9.4 su Python 3.14.6, senza SyntaxWarning (bytecode precompilato) |
| gcc della scheda: programma con `math.h`, `pthread.h`, `zlib.h`, `curl/curl.h`, `json-c/json.h`, compilato `-Wall -O2`, linkato con `-lm -lz -lcurl -ljson-c` | compila, linka, gira: `sqrt(2)=1.414 zlib=1.3.2 curl=8.19.0 "Roma"` |
| Python: `import requests, sqlite3, ssl, json, venv, asyncio, http.server` | requests 2.32.5, OpenSSL 3.5.7 |
| `pip --version` | pip 26.0.1 |
| `ls /nonesiste` con `LANG=it_IT.UTF-8` | "impossibile accedere a '/nonesiste': No such file or directory" (la seconda metà viene da glibc, non tradotta) |
| `date` | "giovedì 09 ottobre 2025" |
| bash `printf "%.1f" 3.5` con `LC_NUMERIC=C.UTF-8` | `3.5` |
| nmap, stress-ng, tio, btop, weechat, irssi, vnstat, wg, figlet, mc, links `--version` | rispondono tutti |

#### Sul rootfs e sull'immagine

| Cosa | Come | Esito |
|---|---|---|
| ~60 programmi attesi (bash, ranger, nvim, gcc, gdb, valgrind, htop, lsof, ip, dig, tcpdump, nft, sudo, setfacl, setcap, lsblk, zramctl, man, opkg, wpa_cli...) | `ls` nel rootfs | tutti presenti |
| ~30 header di librerie (`stdio.h`, `curl/curl.h`, `gpiod.h`, `sqlite3.h`...) | `ls usr/include/...` | tutti presenti |
| pagine man (`ls.1`, `printf.3`, `nvim.1`, `ranger.1`) | `ls` | presenti |
| moduli `zram`, `nf_tables`, `mt7601u`, `cfg80211`, `mac80211` | `ls usr/lib/modules` | presenti |
| terminfo `xterm-256color`, `tmux-256color`, `alacritty`, `linux` | `ls` | presenti (`xterm-kitty` no) |
| permessi nel `.wic` finale: `/etc/sudoers` 0440, `sudoers.d` 0750, `10-sudo` 0440, `/usr/bin/sudo` 04111, `authorized_keys` 0600, `/etc/shadow` 0400 | partizione 2 estratta dal `.wic` (`sfdisk -d` per l'offset, `dd`), poi `debugfs -R "stat <file>"` | corretti |
| shell di root `/bin/bash`, `/etc/localtime` → Europe/Rome, `DNS=` nel file di rete | `/etc/passwd`, `ls -l`, `cat` | corretti |
| servizi abilitati | `ls rootfs/etc/systemd/system/*.wants/` | quelli attesi; gpm spento; `wpa_supplicant@wlan0` solo nei `.wants` del device |
| `/etc/opkg/base-feeds.conf` | `cat` | tre righe verso `http://192.168.1.4:8000/ipk/...` |
| locale `it_IT.UTF-8`, 37 file di traduzioni italiane, `ter-v16n.psf.gz`, keymap `it.map.gz` | `ls` | presenti |
| firmware `mt7601u.bin`, `regulatory.db` + `.p7s` | `ls usr/lib/firmware` | presenti |
| modalità (2026-10-12): target e servizi `hometerminal-{menu,meteo,giochi,pc}`, `Conflicts=` incrociati, `dopo` e `modalita` con giochi, `invaders` ARM | `ls`, `grep`, `file` nel rootfs | presenti e corretti |
| login sul display spento all'avvio: `10-custom.preset` presente, `getty.target.wants` con solo `serial-getty@ttyS0` e `splash`, `multi-user.target.wants` con `menu.target` | `ls` nel rootfs dopo il `preset-all` | corretto (con il solo `rm` di prima `getty@tty1` tornava) |
| `invaders` sotto qemu-arm | lanciato senza display | trova le librerie, si ferma pulito su "/dev/dri/card0: No such file or directory" (uscita 1) |

#### FIT firmato

| Cosa | Come | Esito |
|---|---|---|
| contenuto e firma di `custom.itb` | `dumpimage -l` (da u-boot-tools-native) | kernel, `board.dtb`, script; `sha256,rsa2048:hometerminal-fit-key (required)` |
| **la firma controllata sulla scheda** (2026-10-24, immagine delle 19:23) | log di `bootm` sulla seriale; `dtc` sui device tree dentro `u-boot.img` | **NO**: a "Using 'conf-1' configuration" segue solo `Verifying Hash Integrity ... OK`, senza `rsa2048:hometerminal-fit-key`; nessuno degli 11 device tree di `u-boot.img` (`CONFIG_OF_LIST`) contiene la chiave. `uboot-sign` la mette solo in `u-boot.dtb`, che non è quello usato. Il FIT è firmato, ma U-Boot controlla solo gli hash. **Corretto** (righe sotto, [04-boot](../04-boot/context.md)); sulla scheda: prova 17 |
| la chiave nei device tree di `u-boot.img` corretto (2026-10-24) | blob `d00dfeed` estratti dal file, `fdtget` | tutti gli 11 device tree (`am335x-boneblack` compreso) hanno `/signature/key-hometerminal-fit-key` con `required = "conf"`, `algo = "sha256,rsa2048"`; prima nessuno. `u-boot.img` da 1 870 280 a 1 879 160 byte, `MLO` invariato, le stringhe `hometerminal:` dello splash ancora nel binario |
| la verifica con il device tree di `am335x-boneblack` (2026-10-24) | `fit_check_sign -f <itb> -k <dtb>` (u-boot-tools-native: lo stesso codice di U-Boot) | con il dtb nuovo: `custom.itb` **passa** (`sha256,rsa2048:hometerminal-fit-key+`); FIT senza firma, firmato con un'altra chiave chiamata `hometerminal-fit-key`, senza il nodo `signature-1` o con il valore della firma cambiato: **rifiutati** (`Failed to verify required signature 'key-hometerminal-fit-key'`); `custom.itb` con un byte cambiato nel kernel: **rifiutato** (`Bad hash value for 'hash-1' hash node in 'kernel-1'`). Con il dtb vecchio passavano tutti tranne l'ultimo |
| device tree della Rev D dentro il FIT | ricerca di stringhe nel file | `ite,it66122` presente, `nxp,tda998x` assente, modello "BeagleBone Black rev D" |
| kernel | `.config` della build | DRM, TILCDC, ITE_IT66121, DISPLAY_CONNECTOR, FBDEV_EMULATION, FB, FRAMEBUFFER_CONSOLE tutti `=y` |

#### Allargamento del rootfs (sul PC)

Copia del `.wic` decompressa e allungata a 4 GB (`truncate -s 4G`),
poi gli stessi comandi dello script, su file:

- prima: "GPT PMBR size mismatch", "The backup GPT table is not on the
  end of the device";
- `sfdisk --relocate gpt-bak-std` e `echo ", +" | sfdisk -N 2`:
  partizione 2 da 1,4 a 3,9 GB, **inizio, UUID e nome invariati**,
  partizione 1 ancora `LegacyBIOSBootable`;
- ext4 estratto: `resize2fs` da 372214 a 1031163 blocchi, `e2fsck -fn`
  pulito (ha `resize_inode` con 181 blocchi GDT di riserva: online può
  crescere ben oltre 16 GB);
- la ricerca del disco del rootfs via `MAJ:MIN` provata sul PC (dove ha
  rivelato gli spazi in coda di `findmnt`).

#### Feed opkg

`build/serve-feed` avviato, interrogato con curl dall'IP di LAN del PC:
6149 pacchetti `armv7at2hf-neon`, 2768 `beaglebone_hometerminal`, 57 `all`;
`neovim 0.12.6-r0` presente.

#### Calcolo del PSK WiFi

La derivazione del PSK del file di partenza (PBKDF2-HMAC-SHA1, 4096, 32 byte)
coincide con il vettore di prova dello standard IEEE 802.11i
(passphrase "password", SSID "IEEE").

#### Meteo sul PC (2026-10-11)

`meteo` compilato per il PC con la stessa LVGL a 16 bit
(`pc/prova-sul-pc`), con le risposte vere di Open-Meteo per Milano
(notte, coperto) e con un giorno inventato (ora finta 14:20, sole e
pioggia in arrivo): i quattro temi disegnati senza sovrapposizioni.
Per la scheda compila con bitbake senza avvisi. Download, cache e
tastiera girano solo sulla scheda: non provati.

#### Space Invaders sul PC (2026-10-12)

`invaders` compilato per il PC (`make pc`, con
`-fsanitize=address,undefined`), con lo schermo in memoria e il
giocatore automatico di `pc.c`: 60000 fotogrammi (circa 17 minuti di
gioco, più partite di fila) senza errori di memoria né comportamenti
indefiniti; record salvato e riletto. Screenshot del titolo e delle
partite: formazione, scudi che si sbriciolano, esplosioni, vite, pausa,
fine partita. Per la scheda compila con bitbake senza avvisi
(binario di 26 kB, solo libc e libdrm). DRM, page flip e tastiera
girano solo sulla scheda: non provati.

#### Tetris, Pac-Man e la scelta sul PC (2026-10-21)

`giochi` compilato per il PC (`make pc`, sanitizer address e
undefined), con il giocatore automatico di `pc.c`:

- i tre giochi per 20000 fotogrammi ciascuno, e la scelta per 6000 con
  quattro Esc (gioco → scelta e scelta → gioco), senza errori; i tre
  record salvati e riletti;
- **Pac-Man** con una copia "invincibile" (in `scratchpad`, non nel
  layer) per 150000 fotogrammi: livello 1 finito e livello 2 iniziato,
  fantasmi mangiati (tutti e quattro) e rinati, frutta di due livelli
  a lato; con la copia normale vite perse e fantasmi che escono dalla
  casa a turno;
- **Tetris** con una prova a parte che include `tetris.c` e prepara il
  campo: una riga (40 punti, la riga sopra scende), quattro righe (1200),
  livello 1 a 10 righe con i punti per 2, T contro il muro che non gira,
  DAS a 16, 22, 28, 34 fotogrammi, estrazione con lo stesso pezzo due
  volte di fila nel 3,6% dei casi (come la NES);
- screenshot di scelta, titoli e partite: labirinto, casa, fantasmi,
  frutta, celle di Tetris, lati.

Space Invaders dopo il passaggio a `gioco.h` e a 60 passi al secondo:
stesso aspetto, stesse regole. Sulla scheda non ancora provati: DRM,
tastiera, fluidità.

Il **ping-pong** (aggiunto lo stesso giorno): 30000 fotogrammi contro il
computer, e la scelta con i quattro giochi e quattro Esc, senza errori
dei sanitizer; screenshot di titolo, partita e scelta. Gli altri tre
giochi rifatti girare dopo le modifiche comuni (tasti W/S, virgola nel
font).

#### `reti` sul PC (2026-10-21)

PSK confrontato con i vettori di prova IEEE 802.11i ("password"/"IEEE",
"ThisIsAPassword"/"ThisIsASSID") e con `hashlib.pbkdf2_hmac` di Python su
30 coppie a caso: tutti uguali. Il programma compilato per il PC (`make
pc`, sanitizer, LVGL in memoria, wpa_supplicant finto in `wpa-pc.c`) con
un copione di tasti: elenco (antenne doppie unite, rete nascosta
saltata, SSID con virgolette), password troppo corta (errore nella
finestra), password sbagliata (rete aggiunta tolta, si resta sulla
rete di prima), password giusta (collegato, indirizzo, copia vecchia
con lo stesso nome tolta, precedenza 1, `SAVE_CONFIG` una volta), rete
WEP (nessun tentativo), rete che non risponde (dopo 30 s di nuovo la
rete di prima), Esc che chiude. Per la scheda compila con bitbake
(binario di 342 kB, librerie: libwayland-client, libwayland-cursor,
libxkbcommon, libc). Wayland, wpa_supplicant e netlink veri: non
provati.

#### Qt6 sul PC (2026-10-25)

I binari per la scheda (ARM, Qt 6.12) lanciati sul PC con qemu-arm, le
librerie dal sysroot della recipe o dal rootfs dell'immagine, Qt con la
piattaforma "offscreen":

| Cosa | Come | Esito |
|---|---|---|
| meteo, quattro temi, dati veri di Roma | `recipes-meteo/meteo/files/pc/prova-sul-pc` | schermate come quelle LVGL: vetro, ombre, grafico delle 24 ore, arco del sole, aria, settimana, rosa dei venti con la freccia giusta (vento da NE, freccia verso SO) |
| menu oceano, con l'anteprima del meteo | stesso script | come lo stile scelto il 2026-10-12 |
| dal rootfs dell'immagine | `qemu-arm -L rootfs .../meteo -o` | gira: librerie, plugin e font ci sono tutti |
| download https | `meteo` dal rootfs, piattaforma offscreen, 40 s | `previsioni.json` e `aria.json` scritti nella cache: QtNetwork, backend OpenSSL e certificati funzionano |
| `reti`, sei prove | `recipes-networking/reti/files/pc/prova-sul-pc` | tutte OK, come la versione LVGL; screenshot per passo |
| uscita con SIGTERM | `menu` dal rootfs sotto qemu, `timeout --preserve-status -s TERM` | esce con **0** (il `signalfd` funziona; senza `QT_QPA_NO_SIGNAL_HANDLER` Qt uscirebbe con 1) |

#### `hometerminal-flasher` sul PC (2026-10-25)

| Cosa | Come | Esito |
|---|---|---|
| immagine dentro il rootfs | `cmp` con il `.wic.xz` del deploy | identica; `nome` = `hometerminal-image-beaglebone-hometerminal.rootfs-20261025103031.wic.xz` |
| `.wic.xz` e `.wic.bmap` vanno d'accordo | bmaptool-native, `copy` in un file di 2 GB, con le somme | 250394 blocchi su 419810 (978 MiB), verificati |
| servizi del rootfs | `.wants` | `scrivi-emmc` acceso, `getty@tty1` no, `serial-getty@ttyS0` sì |
| `onda` | sotto qemu, con file finti al posto di `/sys/class/leds` | 0001 → 0010 → 0100 → 1000 → 0100…, trigger a `none`; a SIGTERM tutti spenti, uscita 0 |
| `scrivi` | `dash -n`, le due estrazioni su dati veri | sintassi a posto; `mmcblk0` dalla riga del kernel, 1639 MiB dal `.bmap` |

Non provato sulla scheda: la scrittura vera della eMMC, i LED veri, lo
schermo, lo spegnimento (prova 18).

#### Scrivania con le icone e foot sul PC (2026-10-25)

| Cosa | Come | Esito |
|---|---|---|
| patch delle icone a `weston-desktop-shell` | compilazione di weston | nessun errore né avviso |
| foot, fcft, tllist | `bitbake foot` | costruiti, QA a posto |
| rootfs | `ls`, `strings` | foot, `/etc/xdg/foot/foot.ini`, `apri`, le sette icone, lo sfondo, `weston.ini` con sei `[desktop-launcher]`, la scrivania con la patch, `/etc/tmux.conf` |
| aspetto | anteprima con Pillow (stessa disposizione della patch) | sei icone in due colonne sul mare, nomi leggibili |

**Non provato**: Weston, la scrivania e foot non si lanciano sul PC
(Weston fa partire la scrivania come programma figlio, e sotto
qemu-user i figli ARM non partono senza binfmt). Tutto da vedere sulla
scheda: prova 13. (Dal 2026-10-26 la scrivania sì, con uno script che
fa partire il figlio sotto qemu: `prova-scrivania`, sotto.)

#### Dati a scelta e `meteo-imposta` sul PC (2026-10-25)

| Cosa | Come | Esito |
|---|---|---|
| compilazione | `bitbake meteo` | tre programmi (più la prova), nessun avviso |
| temi con i dati scelti | `pc/prova-sul-pc`: 4 temi × 6 scelte (predefiniti, tutti, pochi, solo dettagli, solo giorni, niente), screenshot guardati uno per uno | ogni tema riempie lo spazio, niente sovrapposizioni; con i predefiniti prato è uguale a prima |
| impostazioni | `meteo-imposta-pc` (copione di tasti, rete finta con le risposte vere di geocoding e previsioni per Bologna), in **italiano** con l'archivio delle lingue del rootfs | 15 prove OK: anteprima dalla cache, ricerca, scelta, caselle (dal 2026-10-26 solo con la tastiera, rifatta: 15 OK), tema, avviso di Esc, salvataggio, file riletto, numeri con il punto, cache del meteo di Bologna |
| rootfs | `ls`, `grep` | `/usr/bin/meteo-imposta`, `meteo-64.png`, la settima icona in `weston.ini`, `libqwayland.so` |

**Non provato**: la finestra vera in Weston (sul PC Weston non gira), la
ricerca con la rete vera dalla scheda, il meteo che legge il file
salvato. Prova 13ter.

#### Scrivania solo tastiera e menu di U-Boot sul PC (2026-10-26)

| Cosa | Come | Esito |
|---|---|---|
| scrivania: icone con frecce e Ctrl+Invio, Maiusc+Esc | `recipes-graphics/wayland/files/pc/prova-scrivania`: Weston 15 dagli stessi sorgenti con le patch 0001 e 0002, backend headless 800x480 e plugin di test (tastiera finta), sotto qemu-arm; la scrivania e `weston-simple-shm` partono da script del PC (qemu-user passa gli exec all'host); 11 icone che sono script che lasciano un segno | **12 controlli OK**: all'avvio la tastiera è dello sfondo; Invio senza Ctrl non apre; giù, destra (4 righe per colonna), Inizio, Fine; una finestra vera aperta da un'icona prende la tastiera e le frecce non arrivano alle icone; Maiusc+Esc la chiude e la tastiera torna allo sfondo con la scelta dov'era; Ctrl+Invio tenuto 2 s apre una volta sola; Alt+F4 sullo sfondo non chiude la scrivania; tastiera tolta e rimessa con la finestra aperta: torna alla finestra |
| bug trovati dalla prova | la prima versione | 1) i programmi lanciati dalle icone ricevevano `WAYLAND_SOCKET` della scrivania (icone lette prima di collegarsi): nessun programma sarebbe partito, foot compreso; 2) chiusa una finestra con Maiusc+Esc la tastiera non tornava allo sfondo (il grab della scorciatoia era ancora attivo). Corretti tutti e due, la prova li vede sui sorgenti vecchi |
| finestre Qt senza mouse | `servizi/files/pc/prova-sul-pc` (copioni con "premi id": fuoco e tasto), `meteo/files/pc/prova-sul-pc` | tutte OK; il fuoco si vede (bordo e colore più chiaro) negli screenshot |
| Pi-hole: NTP di FTL spento | `sh -x applica pihole` con la radice finta | `ntp.ipv4.active`, `ntp.ipv6.active`, `ntp.sync.active` a false |
| regola udev dei mouse | `udevadm verify` | valida |
| U-Boot con il menu | `bitbake u-boot-bb.org`, `.config`, `strings u-boot.bin`, `dumpimage` + `fdtget` | opzioni attive (manca solo `BOOTMENU_DISABLE_UBOOT_CONSOLE`, che vuole `AUTOBOOT_MENU_SHOW`: la voce di uscita resta e la patch 0002 la traduce); `bootcmd=run hometerminal_bootcmd`, `bootdelay=-2`, le voci del menu e `hometerminal_video` nel binario; chiave della firma ancora in tutti e 11 i device tree; `u-boot.img` 2 078 608 byte |
| flasher | `cmp` | il `.wic.xz` dentro è l'`hometerminal-image` nuova; il suo `u-boot.img` è quello nuovo |

**Non provato** (non si può sul PC: qemu non emula l'AM335x): il menu di
U-Boot, la tastiera USB in U-Boot (MUSB, hub), il display come console di
U-Boot; la scrivania sulla scheda con la tastiera vera. Prove 13 e 20.

#### Server della casa sul PC (2026-10-25)

| Cosa | Come | Esito |
|---|---|---|
| compilazione | `bitbake servizi pihole-ftl pihole samba` | tutto costruito, QA a posto, nessun avviso nelle finestre e nel demone |
| quattro finestre | `pc/prova-sul-pc` di servizi: i binari ARM sotto qemu, copione di clic e tasti per ognuna, radice finta (dispositivi, vnStat, `/proc/net/dev`), finto pihole-FTL in Python | 26 controlli sui file scritti OK; 15 screenshot guardati |
| Pi-hole: login e API | il finto FTL vuole la password (401, poi `/api/auth`, poi `X-FTL-SID`) | la finestra si autentica e sospende, riattiva, aggiorna le liste |
| script applica | stessa radice finta, tutto spento e tutto acceso; valori sbagliati (MAC, porte, intervallo DHCP, nome della condivisione, DNS) | esiti giusti, i valori sbagliati rifiutati con il motivo; le regole nftables passano `nft -c` (in un namespace di rete dell'utente) |
| pihole-FTL vero | il binario ARM sotto qemu, come utente normale, porta 5300, API sulla 8380 | `pihole-FTL -v` = v6.8; risponde al DNS (inoltra a 1.1.1.1, `localhost` dai file host), l'API dice blocco attivo e conta le richieste. Errori del database: solo della prova (qemu non crea file nuovi sotto il prefisso) |
| rootfs | `ls`, `/etc/group` | finestre, demone, script, `pihole-FTL`, `smbd`, pannello web, undici icone; utente nel gruppo servizi; abilitati solo gli `applica@*` |

**Non provato**: niente sulla scheda; gravity (lo scarico delle liste)
non è stato eseguito; Samba non è stato avviato (solo il suo
`smb.conf` generato); il demone del monitor non ha fatto una scansione
vera (sul PC non ha `CAP_NET_RAW`). Prova 19.

#### Splash di U-Boot e kernel senza logo sul PC (2026-10-25)

| Cosa | Come | Esito |
|---|---|---|
| immagine di U-Boot | il PNG di controllo guardato; `hometerminal_splash.rgb565.gz` cercato dentro `u-boot.img` | le due scritte al loro posto; l'immagine c'è, `u-boot.img` 2 051 416 byte (sotto i 4 MiB della FAT) |
| firma | `key-hometerminal-fit-key` in `u-boot.img` | in tutti e 11 i device tree |
| bootargs | lo script dentro `custom.itb` | `... rootwait quiet ${optargs}`, senza `fbcon=` né `video=` |
| kernel | `.config` | `# CONFIG_LOGO is not set`, `DEFERRED_TAKEOVER=y` |
| flasher | `cmp` del `.wic.xz` dentro il suo rootfs | è l'`hometerminal-image` appena costruita |

#### Sulla scheda (2026-10-25, seconda prova dell'utente)

- Il flasher (con lo splash di U-Boot) funziona. Log della seriale con `quiet`
  (righe e spiegazioni in [05-kernel](../05-kernel/context.md), "Le
  patch"): `console=ttyO0` sostituito da `ttyS0` (corretto
  nei bootargs), l'errore `-12` di tilcdc al primo probe (patch 0005),
  e cinque messaggi innocui del kernel (tensioni, timer di ti-sysc,
  alias "fck" troppo lunghi, debugfs dell'EDMA, clock di DEBUGSS),
  lasciati.
- Richiesto: la scrittura della eMMC senza i 10 s e senza le due righe
  di avviso (fatto).

#### Sulla scheda (2026-10-25, prova dell'utente)

- **`hometerminal-flasher` funziona**: la eMMC è scritta e la scheda parte da
  lì (detto dall'utente, senza log). Da allora l'utente prova sempre con
  il flasher.
- Richieste dopo la prova: via l'immagine durante il kernel (il logo,
  tolto); in U-Boot un'immagine propria con la scritta per
  CTRL+C (fatto, da riprovare: prova 15).

#### Sulla scheda (2026-10-24, dalla seriale e via SSH)

- **Scrivania Weston**: con l'immagine del 2026-10-21 non partiva
  (XRGB8888 rifiutato da tilcdc, poi il nome della shell) e girava in
  un ciclo di riavvii che alternava login e schermo nero (17-trappole,
  24undecies e 24duodecies). Corretto su `weston.ini` della scheda:
  Weston parte con `Type=notify`, 800×480 RGB565, desktop-shell,
  terminale massimizzato con `bash -l`; Weston 15 MB, terminale 13 MB,
  in tutto 96 MB usati su 476. Le correzioni (anche nel servizio) sono
  nell'immagine del 2026-10-24.
- **PAM**: root dalla seriale senza password sì; `sudo`, `usermod` ok.
  **SSH** rifiutato per la shell `/bin/bash` fuori da `/etc/shells`
  (24terdecies): corretto con `usermod` sulla scheda e nel layer; poi
  utente entra con la chiave.
- **WiFi**: la scheda era solo in WiFi (192.168.1.12, DHCP). Gruppo
  `netdev` e permessi del socket giusti (`root:netdev`, 0750 e 0770).
- **`reti`** nella sessione di Weston: parte senza errori,
  3,6 MB; a finestra ferma uno o due risvegli ogni 10 s dopo la
  correzione di input e cursore (24quattuordecies). Elenco, password e
  collegamento con la tastiera vera: **da provare a mano**.

#### Scrivania della modalità PC (2026-10-21)

Solo costruita: `pam` nella distro, Mesa normale al posto di
`mesa-pvr`, Weston senza EGL/Xwayland, `pc-grafica`. I tasti e le
opzioni usate sono stati controllati nei sorgenti di Weston 15
(`weston-terminal --maximized` vale anche per Ctrl+Shift+N, le
scorciatoie della desktop-shell, `[autolaunch]` senza argomenti, le
chiavi di `weston.ini`). Sulla scheda non provata (prove 13 e 14
sotto). Dal 2026-10-25 il terminale è foot, non più weston-terminal
(vedi sopra).

#### Sulla scheda (2026-10-11)

- **Boot** dalla microSD e login come root sulla seriale.
- **Display**: niente colonna viola né riga bianca; schermo nero, la
  schermata per 5 secondi, poi il login.
- **Utente `utente`**, root rifiutato su display e SSH, SSH con la chiave.
- **LVGL**: `lvglsim` gira sul Raystar a **30 FPS**, cioè il massimo
  con il periodo di ridisegno di default di LVGL (`LV_DEF_REFR_PERIOD`
  = 33 ms), con la **CPU al 52%** circa: a 30 FPS resta circa metà
  della CPU. **Problema aperto**: `lvglsim` non si chiude (Ctrl-C dalla
  tastiera della scheda e da terminale); da capire se il processo resta
  bloccato nel kernel uscendo (DRM) o non riceve il segnale. Valori della riga `DE gen:` e
  messaggi innocui di dmesg in [05-kernel](../05-kernel/context.md).

#### Sulla scheda (2026-10-13, con l'hub)

- **WiFi**: la chiavetta MT7601U dietro l'hub carica il firmware
  (`Firmware Version: 0.1.00 Build: 7640`), `wlan0` si associa
  all'access point al primo tentativo e il router risponde al DHCP.
  Con l'immagine del 2026-10-12 il driver stampava ~14 tracce
  `s6_validate` (EEPROM della chiavetta, innocue) e il log dei
  "martian source": tolti nell'immagine del 2026-10-13. **Verificato**:
  ora c'è una sola riga `EEPROM power value 0xf4 out of range`, nessun
  "martian".
- **Menu all'avvio**: il servizio partiva, ma sullo schermo restava
  l'immagine di psplash. Con `systemctl restart menu` il menu
  compare. Era una gara con udev sui permessi di `/dev/dri/card0`
  ([17-trappole](../17-trappole/context.md), 17decies), corretta nell'immagine
  successiva: da riprovare con un avvio normale, e provare la tastiera
  nel menu subito dopo l'avvio, senza restart. **Verificato**: con
  l'immagine corretta il menu compare all'avvio; meteo e PC funzionano.
- **Giochi**: dal menu (Invio) la scheda **si blocca del tutto** (kernel
  fermo: il LED heartbeat non lampeggia, la seriale non risponde),
  qualche volta all'apertura del gioco e qualche volta al ritorno al
  menu, mai durante la partita. Ultima riga del kernel prima del blocco:
  `fbcon: Taking over console`. Causa da trovare: le prove in corso
  sono passaggi ripetuti giochi/menu e meteo/menu, guardando le righe
  `DE gen:` (cambio di modo), e gli stessi con `mpu_gate`
  (cpuidle) spento.
- **`modalita` da SSH**: gioco e meteo non comparivano, perché il menu
  restava acceso ([17-trappole](../17-trappole/context.md), 17undecies). Corretto
  nell'immagine successiva.
- **Con quell'immagine (PartOf e patch 0002 di LVGL) il blocco dei
  giochi non si è più visto** finora. Causa non capita, quindi da
  tenere d'occhio: se torna, ripetere le prove sopra.
- **ranger** partiva lentissimo, con un `SyntaxWarning` ([17-trappole](../17-trappole/context.md),
  24bis): corretto, da riprovare.

### Cosa NON è stato verificato

- **Sulla scheda vera**, a parte boot e display (sopra): tutto il
  resto.
- Le interfacce interattive (ranger, nvim, htop, btop, mc, tmux, weechat)
  in un terminale vero.
- Il **WiFi**: indirizzo e DNS su `wlan0`, `~/wifi`, funzionamento
  senza cavo Ethernet, chiavetta inserita dopo l'avvio (firmware,
  associazione e DHCP fatti il 2026-10-13).
- L'**allargamento del rootfs a sistema acceso** (partx e resize2fs
  online).
- zram, DNS reale, NTP, sudo con un utente vero, `opkg update` dalla
  scheda, GPIO/I2C, adattatori seriali.

### Prove da fare sulla scheda, in ordine

1. **Avvio** dalla seriale (115200): U-Boot stampa "Revisione rilevata:
   D" e la verifica della firma (prova 17); login come root senza
   password.
2. **Rootfs**: `df -h /` deve mostrare quasi tutta la memoria;
   `journalctl -u grow-rootfs`; `ls /var/lib/grow-rootfs/`.
3. **SSH** con la chiave: `ssh utente@192.168.1.50`, poi `sudo -i`
   (password di `utente`); `ssh root@192.168.1.50` deve essere rifiutato,
   e anche la password. Sul display: login come `utente` sì, come root
   no ("Login incorrect"); sulla seriale root entra senza password.
4. **Rete**: `ping -c3 1.1.1.1`, `ping -c3 example.com` (DNS),
   `curl -I https://example.com` (certificati), `timedatectl` (NTP).
5. **Modalità PC**: `ranger`, `nvim prova.lua` e `:help` (tree-sitter),
   `tmux`, `htop`, `man 3 printf`, `gcc hello.c && ./a.out`,
   `python3 -c "import requests"`, `swapon --show` (zram), `ls
   /nonesiste` (italiano), un utente nel gruppo `sudo` e `sudo -l`.
6. **Display** (**fatto il 2026-10-11**, manca solo il login con la
   tastiera USB; alimentato a parte, vedi [01-hardware](../01-hardware/context.md)):
   all'accensione **nessuna scritta e nessun pinguino**, poi
   l'immagine di psplash **per 5 secondi**, poi il login su tty1 (dal
   2026-10-24 la foto arriva già da U-Boot e dal kernel: prova 15);
   **niente colonna viola a sinistra né riga bianca in basso**;
   `dmesg | grep -i "DE gen\|it66121\|ITE IT6612x"` (modo usato e
   valori scritti nel chip: se resta un difetto, questa riga serve a
   correggerlo);
   `dmesg | grep -i -E "it6612|tilcdc|drm"`,
   `cat /sys/class/drm/card*-HDMI-A-1/modes` (deve esserci 800x480),
   `journalctl -b -u splash` (avvio e chiusura della
   schermata), login con la tastiera USB.
7. **WiFi** (hub alimentato): `~/wifi` (elenco delle reti, una password
   sbagliata, poi quella giusta, la rete salvata dopo un riavvio, `s`
   per dimenticarne una), `iw dev`, `wpa_cli -i wlan0 status`,
   `networkctl status wlan0`, `ip route`; poi staccare il cavo Ethernet e
   rifare `ping`; poi togliere e reinserire la chiavetta.
8. **opkg**: `build/serve-feed` sul PC, `opkg update` e un
   `opkg install` sulla scheda.
9. **Qt6 sul display** (dal 2026-10-24, al posto di LVGL e di
   `lvglsim`, tolti): menu e meteo su `/dev/fb0`, colori giusti (niente
   rosso e blu scambiati), testi e vetro come negli screenshot del PC;
   quanto ci mette a comparire il menu dopo psplash; `top` a menu fermo:
   CPU a 0 fra un minuto e l'altro; memoria (`ps -o rss,cmd -C
   menu,meteo`); tasti dalla tastiera dell'hub, anche
   collegata dopo l'avvio (libinput). `systemctl stop menu`
   deve chiudere con 0 (nel journal niente "exit-code", e non deve
   partire la modalità PC): sul PC sotto qemu esce con 0, qui va visto
   con systemd (17-trappole, 24sexdecies).
10. **Meteo**: `meteo` da `utente` con la rete: i dati compaiono
    entro qualche secondo, la riga di stato dice "Aggiornato alle…";
    parte con il tema prato e Roma; frecce per gli altri temi; Esc chiude e torna la
    console. Senza cavo: alla partenza i dati salvati e "Senza rete",
    poi un tentativo al minuto. `ls ~/.cache/meteo`. Nel journal
    nessun errore di TLS (`meteo: ...`).
11. **Menu e modalità**: all'accensione la schermata di avvio, poi il
    menu (oceano), **nessun login** sul display; frecce e Invio; Meteo
    → la dashboard, Esc → di nuovo il menu; Giochi → la scelta del
    gioco, Esc → il menu; PC → il login sul display; da SSH `modalita` (dice
    la modalità), `modalita menu` dal PC (la sessione sul display si
    chiude), `modalita meteo`, `modalita giochi`; Ctrl-Alt-F6 → login
    di riserva; `journalctl -b -u menu -u meteo -u
    giochi`; dopo un `kill -9` del menu deve comparire il login
    (modalità PC).
12. **Giochi** (vedi [11-giochi](../11-giochi/context.md)): dal menu, voce Giochi →
    la scelta con i record; frecce e Invio per ogni gioco, Esc dal
    gioco torna alla scelta, Esc dalla scelta al menu. **Tetris**:
    DAS (tenendo una freccia il pezzo parte dopo un attimo e poi scorre),
    su/X/Z girano, giù scende, Spazio fa cadere, livello di partenza
    sul titolo, in pausa il campo sparisce. **Pac-Man**: la direzione
    premuta prima di un incrocio viene presa all'incrocio, i fantasmi
    escono uno alla volta dalla casa, la pillola li fa blu, gli occhi
    tornano a casa, il tunnel. **Ping-pong**: 1 giocatore (frecce o
    W/S) contro il computer e 2 giocatori (W/S e frecce), la palla che
    accelera, partita fino a 11, "VINTE" nella scelta. Fluidità e `top` da SSH per la CPU di
    `giochi` in ciascun gioco. **Space Invaders**: frecce e
    Spazio rispondono subito, tenendo premuto Spazio non spara a
    raffica; P mette in pausa; una partita fino alla fine, poi Esc e di
    nuovo il gioco: il record è rimasto (`cat
    ~/.local/share/giochi/*.record`). Staccare e
    riattaccare la tastiera a metà partita: entro 2 s risponde di nuovo.
13. **Scrivania della modalità PC** (Weston, vedi
    [12-modalita-pc](../12-modalita-pc/context.md); dal 2026-10-26 solo tastiera, con
    le icone e foot; provata sul PC, non sulla scheda): dal menu, voce
    PC → il mare di sfondo, le dodici icone in tre colonne, il pannello
    con l'orologio, nessun puntatore (anche con un mouse collegato:
    `sudo udevadm info /dev/input/eventN | grep LIBINPUT_IGNORE` sul
    mouse). La prima icona scelta (riquadro chiaro); frecce, Inizio,
    Fine; Invio (e Ctrl+Invio) apre (Terminale, File, Editor, Sistema, Reti WiFi,
    Meteo, i quattro servizi, Foto, Menu), una volta sola anche tenuto premuto. In una finestra
    grafica Esc la chiude; in ranger, nvim, htop Esc resta al programma
    e Maiusc+Esc chiude il terminale; chiusa la finestra le frecce
    tornano alle icone, la scelta dov'era. Tastiera italiana (à è ì ò ù,
    @ #); `echo $LANG`, `alias` (deve esserci `menu`); Ctrl+Maiusc+N
    (secondo terminale), Super+Tab, Super+Maiusc+frecce (due terminali
    affiancati), Ctrl+Maiusc+R e Invio (copia), Maiusc+Ins, Ctrl+Maiusc+V;
    tastiera staccata e riattaccata all'hub con un terminale aperto: si
    torna a scrivere nel terminale; icona Menu → password → menu; `top`
    da SSH: memoria e CPU di `weston` e `foot` a riposo e scrivendo, e
    della scrivania mentre si muovono le frecce (ridisegna lo sfondo);
    `journalctl -u pc-grafica` senza errori. Fermare Weston a
    forza più volte (`sudo kill -9 $(pidof weston)` 5 volte di fila):
    deve comparire il login di testo.
13bis. **`reti`** nella scrivania: `id` mostra `netdev`;
    `ls -l /run/wpa_supplicant` (cartella e socket del gruppo
    netdev); `reti` apre la finestra, l'elenco corrisponde a
    `iw dev wlan0 scan`, una password sbagliata dà "password
    sbagliata" e si resta collegati alla rete di prima, quella giusta
    collega e salva (`sudo grep -c network= /etc/wpa_supplicant/wpa_supplicant-wlan0.conf`,
    `sudo ls -l` dello stesso file: deve restare `-rw-------`); `top`
    a finestra ferma: CPU a 0.
13ter. **Meteo dalla scrivania** (`meteo-imposta`, dal
    2026-10-25): icona Meteo (la sesta, in seconda colonna) e Invio
    → la finestra con l'anteprima (prato, Roma, gli ultimi dati del
    meteo). Scrivere una città, Invio: l'elenco dei luoghi; sceglierne uno
    con frecce e Invio: l'anteprima riparte con i suoi dati ("scarico i
    dati..." e poi "con i dati appena scaricati"). Togliere e rimettere
    caselle con Tab, frecce e Spazio:
    l'anteprima cambia ogni volta, senza ritardi fastidiosi (`top` da
    SSH: quanto ci mette ogni ridisegno, CPU a 0 a finestra ferma).
    Esc con modifiche: avvisa; Salva; `cat ~/.config/meteo.conf`
    (numeri con il punto). Poi icona Menu → Meteo: la città e i dati
    scelti, il tema salvato; il menu stesso mostra la nuova città con
    il suo tempo. Togliere aria e pollini: nel journal di meteo
    niente più richieste al servizio dell'aria. Senza rete: la ricerca
    dice che non riesce, il resto funziona.
13quater. **Foto** (dal 2026-11-23): l'icona Foto apre la prima foto a
    tutto schermo, su fondo nero, con "1 / 5" in basso a destra; frecce,
    Spazio, PagSu/PagGiu, Inizio e Fine; dopo l'ultima si torna alla
    prima; Esc chiude e si torna alle icone. Le foto **non devono
    sembrare allargate** (le persone come nelle foto vere: la correzione
    per i pixel del Raystar); niente bande nei cieli. Quanto ci mette a
    passare da una foto all'altra (legge un PNG da 0,2-0,5 MB); `top` a
    foto ferma: CPU a 0; memoria di `foto`.
14. **Dopo PAM** (dal 2026-10-21): root senza password dalla seriale
    sì; root sul display (Ctrl-Alt-F6) no; utente sul display (login di
    riserva) con la password; `sudo -i` chiede la password di `utente`;
    `ssh utente@...` con la chiave sì, senza chiave no, root no;
    `loginctl` mostra le sessioni (seriale, SSH, Weston).
15. **Splash di U-Boot, kernel e psplash** (dal 2026-11-29: in U-Boot
    "HomeTerminal Boot 1.0" su sfondo nero, niente logo del kernel; vedi
    [04-boot](../04-boot/context.md)): circa 1 s dopo l'accensione la
    scritta bianca "HomeTerminal Boot 1.0" al centro, nelle proporzioni
    giuste (non allargata); sulla seriale `hometerminal: immagine sul display
    (framebuffer a 0x...), video stabile` (se `NON stabile` o `IT66122
    non trovato`, la riga dice dove si è fermato). (Ctrl+C: dal
    2026-10-26 apre il menu, prova 20.) L'immagine deve restare durante
    il caricamento del FIT e
    l'inizio del kernel, senza righe né colori sbagliati (se si rovina,
    il `/memreserve/` non è arrivato. U-Boot stampa l'indirizzo del
    framebuffer; nel device tree che Linux ha ricevuto deve esserci lo
    stesso, come prima voce della tabella delle riserve (indirizzo e
    lunghezza a 64 bit):
    `sudo python3 -c 'import struct; d=open("/sys/firmware/fdt","rb").read(); o=struct.unpack(">I",d[16:20])[0]; print(d[o:o+16].hex())'`).
    Sulla seriale niente più `console=ttyO0 has been replaced` né
    `Disabling all crtc's during unload`; `cat /proc/sys/kernel/tainted`
    deve dire 0 (se no `sudo dmesg | grep -A12 "cut here"` dice chi).
    Poi **nero** (niente logo, niente cursore) fino a psplash con
    "HomeTerminal System 1.0", e psplash fino al menu. Sulla seriale con `quiet`
    solo avvisi ed errori: controllare che si veda ancora il login, e che
    `setenv optargs loglevel=8; boot` dalla riga di comando di U-Boot
    riporti tutti i messaggi. (Prima prova, 2026-10-24, con l'immagine di psplash anche in
    U-Boot e come logo: U-Boot sì, logo no, nero fra psplash e menu;
    seconda, 2026-10-25 con il flasher: l'utente ha chiesto di togliere
    l'immagine durante il kernel e di cambiare quella di U-Boot.)
15bis. **Le immagini di avvio nere** (2026-11-29): U-Boot mostra
    "HomeTerminal Boot 1.0", psplash "HomeTerminal System 1.0", entrambe
    bianche al centro su sfondo nero, senza l'invito a premere Ctrl+C
    (il menu di avvio si apre lo stesso: prova 20).
16. **Pulsante POWER** (vicino al jack): una pressione breve deve
   spegnere la scheda in modo pulito (sulla seriale si vedono i servizi
   che si fermano, poi i LED si spengono). Driver
   `tps65217-pwrbutton` nel kernel e nel device tree, systemd-logind
   con `HandlePowerKey=poweroff` di default: costruito, mai provato.
17. **Firma del FIT controllata** (dal 2026-10-24, costruito, non
    provato; serve il nostro U-Boot: microSD con S2, o eMMC senza
    bootloader). Sulla seriale, dopo `Using 'conf-1' configuration`,
    deve comparire
    `Verifying Hash Integrity ... sha256,rsa2048:hometerminal-fit-key+ OK`
    (prima mancava `rsa2048`). Prova del rifiuto, tutta in RAM (niente
    da scrivere sulla microSD): fermare U-Boot con un tasto durante il
    conto alla rovescia, poi
    ```
    load mmc 0:1 ${kernel_addr_r} custom.itb
    fdt addr ${kernel_addr_r}
    fdt rm /configurations/conf-1/signature-1
    bootm ${kernel_addr_r}#conf-1
    ```
    deve rifiutare con `Failed to verify required signature
    'key-hometerminal-fit-key'`, `Bad Data Hash` e niente kernel (lo stesso
    FIT modificato così è stato rifiutato sul PC da `fit_check_sign`).
    Poi `reset` per un avvio normale. Con `mmc 0` = microSD; dalla eMMC
    sarebbe `mmc 1`.

18. **`hometerminal-flasher`** (dal 2026-10-25; **provato dall'utente lo stesso
    giorno: funziona**, la scheda ora parte dalla eMMC). Per riprovarlo: microSD
    del flasher, S2 premuto se la eMMC ha un altro bootloader. Sul display:
    splash, poi il titolo, immagine e destinazione (`/dev/mmcblk1`, eMMC,
    circa 14 900 MiB), subito l'avanzamento di bmaptool sulla
    stessa riga; i quattro LED a onda durante la scrittura; quanto ci
    mette (decomprimere xz sul Cortex-A8 è la parte lenta). Alla fine LED
    tutti accesi e, dopo 20 s, la scheda spenta. Tolta la microSD e
    riaccesa senza S2: parte `hometerminal-image` dalla eMMC, che al primo
    avvio allarga il rootfs (`df -h /`, `findmnt -n -o SOURCE /` =
    `/dev/mmcblk1p2`). Sulla seriale le righe `hometerminal-flasher: ...`.

19. **Server della casa** (dal 2026-10-25, costruiti, non provati;
    vedi [14-servizi-casa](../14-servizi-casa/context.md)). Nella scrivania le dodici icone in
    tre colonne. Per ogni finestra: si apre, Tab e frecce vanno, Esc con
    modifiche avvisa, l'esito di applica compare in alto a destra.
    - **File server**: accendere; da Windows `\\192.168.1.50\condivisa`
      (se rifiuta, l'accesso guest), da Mac/Linux/telefono
      `smb://192.168.1.50/condivisa`; copiare un file e vederlo in
      `/srv/condivisa` (di `utente`); "solo lettura" impedisce di scrivere;
      `systemctl status smb`, memoria di smbd.
    - **Monitor**: accendere; entro qualche secondo l'elenco dei
      dispositivi (`cat /var/lib/monitor/dispositivi`); un
      telefono nuovo sul WiFi compare "nuovo" e nel journal
      (`journalctl -u monitord`); "Segna come visti"; il traffico
      adesso (scaricare qualcosa) e lo storico di vnStat.
    - **Pi-hole**: accendere: "Configuro..." poi "Scarico le liste..."
      (qualche minuto) poi acceso; `dig @192.168.1.50 example.com` da un
      PC; `dig @192.168.1.50 doubleclick.net` deve dare 0.0.0.0; il
      pannello web su http://192.168.1.50/admin (con la password, se
      messa); sospendi 5 minuti e riattiva; le statistiche crescono;
      `systemctl status pihole-FTL`, memoria di FTL; `dig @127.0.0.53
      example.com` sulla scheda (resolved deve funzionare ancora).
    - **Firewall**, in due tempi: prima acceso **senza gateway**: SSH
      funziona ancora, `nmap 192.168.1.50` da un PC vede solo 22, 445,
      53, 80; `journalctl -k | grep firewall`. Poi (solo se l'utente lo
      decide e spegne il DHCP del router) **gateway e DHCP**: un
      dispositivo che si ricollega prende un indirizzo .100-.199 con
      gateway e DNS 192.168.1.50 e naviga; un dispositivo bloccato non
      naviga; una porta bloccata non passa; `sudo nft list table inet
      hometerminal` (contatori); velocità con e senza (speedtest); spegnendo
      il firewall la rete torna com'era (DHCP del router da riaccendere).
20. **Menu di avvio di U-Boot con Ctrl+C** (dal 2026-10-26, costruito,
    non provato; vedi [04-boot](../04-boot/context.md)). Tastiera
    sull'hub, seriale aperta. Senza toccare niente: sulla seriale
    `starting USB...` e la tastiera trovata (`usb tree` dalla riga di
    comando la mostra sotto l'hub), poi l'avvio come prima, con lo
    splash fino al kernel e niente testo di U-Boot sul display; quanto
    dura in più (`usb start`). Poi, nei 2 s dopo `starting USB`,
    **Ctrl+C sulla tastiera USB**: il display si pulisce e compare il
    menu "HomeTerminal Boot 1.0" (anche sulla seriale); frecce, Invio e i numeri;
    altri tasti durante i 2 s non fermano niente. Ogni voce: "Avvio
    normale" (i messaggi dello script sul display, poi il kernel: il
    display passa a Linux senza righe sbagliate), "dalla microSD" (con
    la microSD del flasher: parte il flasher), "dalla eMMC", "con i
    messaggi del kernel sul display" (il testo del kernel e di systemd
    sul display; psplash e il menu delle modalità devono partire lo
    stesso),
    "Riavvia", "0. Riga di comando" e Esc (prompt sul display, si
    scrive con la tastiera USB, `help`, `run hometerminal_menu`, `boot`).
    Ctrl+C dalla **seriale** fa lo stesso. Avvio dal menu senza
    microSD su "dalla microSD": deve dire che non riesce, un tasto e
    torna al menu; poi "Avvio normale" deve partire dalla eMMC come
    sempre (il menu rimette `boot_targets` e `optargs` dell'accensione,
    dal 2026-11-23; dalla riga di comando `printenv boot_targets
    hometerminal_targets` devono essere uguali). Se la tastiera USB non risponde in U-Boot: dalla
    seriale `usb start` e `usb tree` (si vede?), `coninfo` (c'è
    `usbkbd` fra gli ingressi?), e dirlo: si prova un'altra porta
    dell'hub o la tastiera direttamente sulla scheda.

21. **Riscrivere una scheda già scritta senza S2** (dal 2026-11-23,
    costruito, non provato; vedi [04-boot](../04-boot/context.md), "Quale
    U-Boot parte"). Seriale aperta, mai premere S2.
    - **La prima volta**, con la eMMC scritta il 2026-10-25 (MLO
      vecchio): microSD del flasher nuovo dentro, accendere. Atteso: il
      U-Boot della eMMC trova `boot.scr` sulla microSD (`carico
      custom.itb da mmc 0:1`), firma `rsa2048:hometerminal-fit-key+`, parte il
      flasher e scrive. Se invece parte il sistema della eMMC: dirlo
      (con la seriale), e quella volta S2.
    - **Dopo** (MLO nuovo nella eMMC), senza microSD: sulla seriale
      `Trying to boot from MMC1`, un errore per la microSD che manca,
      `Trying to boot from MMC2`, poi l'avvio di sempre; quanto ritarda
      rispetto a prima (dovrebbe essere poco).
    - MicroSD del flasher dentro: `Trying to boot from MMC1` e subito il
      U-Boot **della microSD**, senza errori né `Trying to boot from
      MMC2` (il U-Boot è lo stesso nei due: è la seriale a dire da dove
      viene), lo splash, il flasher che scrive e si spegne. Tolta la
      microSD, parte dalla eMMC.
    - Una microSD qualunque (FAT con delle foto, senza `u-boot.img`):
      la scheda deve partire normalmente dalla eMMC, e lo stesso senza
      FAT (una microSD vuota o formattata ext4).
    - Una microSD con `hometerminal-image`: parte tutta da lì
      (`findmnt -n -o SOURCE /` = `/dev/mmcblk0p2`), e dal menu di
      U-Boot (Ctrl+C) "Avvio dalla eMMC" avvia la eMMC.
