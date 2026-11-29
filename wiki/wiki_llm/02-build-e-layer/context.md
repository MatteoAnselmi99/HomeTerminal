---
status: draft
last_updated: 2026-11-29
phase: coding
related: [02-build-e-layer/overview.md, 03-partizioni/context.md, 06-filesystem/context.md, 17-trappole/context.md, 02-build-e-layer/changelog.md]
---


# Contesto — 02-build-e-layer: ambiente di build, layer, recipe, immagini

Ricavato dal manuale (`docs/HomeTerminal-Manuale.pdf`) e completato con le note per Claude in fondo. La fonte che vince resta il codice del layer.

## Ambiente di build e layer


### Il PC di build

| | |
|---|---|
| Sistema | tuxedo-24.04 (derivata da Ubuntu 24.04), non validata da Yocto: un avviso innocuo a ogni build |
| CPU e RAM | 24 core, 31 GB |
| Disco | circa 640 GB liberi |
| Rete | `wlo1`, 192.168.1.4 in **DHCP** (l'indirizzo può cambiare: conta per il feed opkg) |
| Multilib | **assente**: niente LuaJIT per ARM a 32 bit |
| qemu-arm | quello costruito da Yocto (`build/tmp/sysroots-components/x86_64/qemu-native/usr/bin/qemu-arm`), per le prove dei binari ARM sul PC |

### I layer

Tutti in `layers/`, ramo **wrynose** (bitbake 2.18), agli stessi commit
del progetto di partenza, più meta-qt6 dal 2026-10-24.

| Layer | Cosa porta al progetto |
|---|---|
| `openembedded-core/meta` | il nucleo: toolchain, glibc, systemd, busybox, Python, Weston, Mesa, wic... |
| `bitbake` | il motore di build |
| `meta-yocto/meta-poky` | la distro `poky`, base di `hometerminal` |
| `meta-arm/meta-arm`, `meta-arm-toolchain` | supporto ARM, richiesto da meta-ti |
| `meta-ti/meta-ti-bsp` | il supporto per i SoC di TI (AM335x) |
| `meta-ti/meta-beagle` | le macchine BeagleBoard (`beaglebone`), il kernel `linux-bb.org` e `u-boot-bb.org` |
| `meta-openembedded/meta-oe` | htop, tmux, tree, ncdu, jq, nano, zram, libgpiod, cJSON, LVGL... |
| `meta-openembedded/meta-python` | richiesto da meta-networking |
| `meta-openembedded/meta-networking` | tcpdump, nftables, traceroute, mtr, netcat-openbsd, Samba... |
| `meta-qt6` (ramo 6.12) | Qt 6.12 |
| **`meta-hometerminal`** | il progetto (priorità 6; `LAYERDEPENDS`: core, meta-beagle, openembedded-layer, networking-layer) |

Se manca un layer richiesto, il parsing si ferma dicendo quale.

### Le cartelle del progetto

```
HomeTerminal/                 il repository (git clone --recursive)
├── README.md, LICENSE        presentazione e licenza (MIT)
├── docs/                     il manuale in PDF
├── wiki/                     la wiki per Claude (solo .md)
├── build/
│   ├── init-build-env        entra nell'ambiente di build (percorsi relativi)
│   ├── serve-feed            serve i pacchetti alla scheda (opkg)
│   ├── conf/                 local.conf, bblayers.conf, conf-notes.txt, i modelli
│   │                         personale.conf.esempio e site.conf.esempio; fuori da
│   │                         git personale.conf e site.conf
│   ├── meteo-dati/           dati Open-Meteo salvati, per la prova del meteo sul PC
│   ├── deploy-ti/images/beaglebone-hometerminal/   le immagini costruite (fuori da git)
│   └── tmp/                  il lavoro di bitbake (rootfs, sysroot, qemu...; fuori da git)
├── crypto/                   fuori da git, tranne LEGGIMI.md (come creare chiavi e WiFi)
│   ├── fit-image/            hometerminal-fit-key.key (privata) e .crt (pubblica)
│   ├── ssh/authorized_keys   la chiave pubblica ammessa via SSH
│   └── wifi/                 wpa_supplicant-wlan0.conf (PSK derivato)
└── layers/
    ├── meta-hometerminal/    il layer del progetto
    └── ...                   i layer upstream, come submodule git
```

`DL_DIR` (sorgenti scaricati) e `SSTATE_DIR` (task già costruiti) sono
**condivisibili** con altri progetti Yocto della stessa macchina
(`build/conf/site.conf`, fuori da git; modello `site.conf.esempio`): ciò
che è già stato costruito con gli stessi input non si rifà.

### La configurazione della build

`build/conf/local.conf` (in git) contiene ciò che non appartiene al layer
ma vale per ogni installazione; `build/conf/personale.conf` (fuori da
git, creato da `personale.conf.esempio`) i valori di una singola
installazione, letti da `local.conf` con `include`. `HOMETERMINAL_TOP`, la
cartella del progetto, la ricava `bblayers.conf` dalla propria posizione:
nessun percorso assoluto, il repository si clona dove si vuole.

| Variabile | Dove | A cosa serve |
|---|---|---|
| `MACHINE = "beaglebone-hometerminal"`, `DISTRO = "hometerminal"` | `local.conf` | macchina e distro |
| `EXTRA_IMAGE_FEATURES += "allow-empty-password empty-root-password"` | `local.conf` | root senza password (valida solo sulla seriale); **mai** `allow-root-login` |
| `HOMETERMINAL_FIT_SIGN_KEYDIR` | `local.conf` | `${HOMETERMINAL_TOP}/crypto/fit-image`, la chiave di firma del FIT |
| `HOMETERMINAL_SSHDIR` | `local.conf` | `${HOMETERMINAL_TOP}/crypto/ssh`, con `authorized_keys` |
| `HOMETERMINAL_WIFIDIR` | `local.conf` | `${HOMETERMINAL_TOP}/crypto/wifi`, con `wpa_supplicant-wlan0.conf` |
| `BB_NUMBER_THREADS = "8"`, `PARALLEL_MAKE = "-j 12"`, `-j 8` per le recipe di Qt | `local.conf` | la build di Qt con il parallelismo predefinito (24 × 24 compilatori C++) esauriva i 31 GB del PC |
| `HOMETERMINAL_UTENTE_PASSWD` | `personale.conf` | hash SHA-512 della password di `utente`, con ogni `$` scritto `\$` |
| `HOMETERMINAL_FEED_URI` | `personale.conf` | dove la scheda cerca i pacchetti opkg (`http://<ip del PC>:8000`) |
| `HOMETERMINAL_LAN_ADDRESS`, `HOMETERMINAL_LAN_GATEWAY`, `HOMETERMINAL_LAN_DNS` | `personale.conf` | rete di eth0 (commentate: valgono i predefiniti 192.168.1.50/24, .1, .1) |

L'elenco completo delle variabili, anche di quelle con un predefinito
nelle recipe, è più sotto, in «Le variabili di configurazione».

### La distro `hometerminal`

`layers/meta-hometerminal/conf/distro/hometerminal.conf`:

- `require conf/distro/poky.conf`, poi `DISTRO = "hometerminal"`,
  `DISTRO_NAME = "HomeTerminal - BeagleBone Black"`, `DISTRO_VERSION = "1.0"`,
  `DISTROOVERRIDES = "poky:hometerminal"`;
- systemd come init, `usrmerge`, niente sysvinit;
- `DISTRO_FEATURES:remove = "bluetooth wifi nfc 3g zeroconf nfs sysvinit"`;
- `DISTRO_FEATURES:append = " pam"` (Weston lo vuole per avere una sessione
  di logind) e `:remove = "vulkan"`;
- `DEFAULT_TIMEZONE = "Europe/Rome"`;
- `PACKAGE_CLASSES = "package_ipk"`;
- `PREFERRED_PROVIDER_virtual/bootloader = "u-boot-bb.org"`.

### La macchina `beaglebone-hometerminal`

`layers/meta-hometerminal/conf/machine/beaglebone-hometerminal.conf`:

- `require conf/machine/beaglebone.conf`;
- costruisce **due** device tree, `am335x-boneblack.dtb` e
  `am335x-boneblack-revd.dtb`; nel FIT entra quello di
  `HOMETERMINAL_DTB_NAME` (predefinito quello della Rev D; per una Rev A–C
  basta `HOMETERMINAL_DTB_NAME = "am335x-boneblack.dtb"` in `personale.conf`);
- kernel `zImage`;
- OpenGL, EGL, GLES e GBM da **Mesa normale** invece di `mesa-pvr` di
  meta-ti (pensato per il driver SGX del kernel di TI): Weston dipende
  comunque da `virtual/egl` anche se disegna con pixman.

### Qt6 senza GPU

`recipes-qt/qt6/qtbase_%.bbappend` configura Qt 6.12 per una scheda
senza GPU:

| Tolto | Perché |
|---|---|
| `gbm gles2 eglfs vulkan` | niente GPU: Qt sceglierebbe EGL e GLES da Mesa, inutili |
| `xcb` | niente X11 |
| `glib icu dbus` | dipendenze grosse che a questi programmi non servono (ICU da sola sono 30 MB di dati) |
| `accessibility`, `accessibility-atspi-bridge` | niente lettori di schermo, e atspi tirerebbe dbus |
| (aggiunto `no-opengl`) | nessun backend GL |

Restano: `linuxfb` (menu e meteo sul display), `wayland` (le finestre
della scrivania; in Qt 6.12 il client Wayland è dentro qtbase, `qtwayland`
non serve), `libinput` + `xkbcommon` + `udev` (tastiere, anche collegate
dopo), `fontconfig` e `harfbuzz` (Roboto), `openssl` (Open-Meteo è solo
https), `png`. Piattaforma predefinita: `linuxfb`. I plugin di Qt
(`qtbase-plugins`) non arrivano da soli con `NO_RECOMMENDATIONS`: le recipe
dei programmi li nominano.

### Il layer meta-hometerminal, recipe per recipe

| Recipe | Cosa produce | Capitolo |
|---|---|---|
| `recipes-bsp/boot-scripts/boot-hometerminal.bb` | `boot.scr` e `custom.itb` firmato | 9 |
| `recipes-bsp/u-boot/u-boot-bb.org_%.bbappend` | U-Boot con verifica della firma, splash, menu di avvio | 9 |
| `recipes-kernel/linux/linux-bb.org_%.bbappend` | due fragment e cinque patch al kernel | 10 |
| `recipes-images/prod-image/hometerminal-image.bb` (+ `wks/hometerminal.wks`) | l'immagine | 8 |
| `recipes-images/prod-image/hometerminal-flasher.bb` | la microSD che scrive la eMMC | 20 |
| `recipes-core/scrivi-emmc` | lo script `scrivi`, il servizio e `onda` (i LED) per il flasher | 20 |
| `recipes-core/grow-rootfs` | allargamento del rootfs al primo avvio | 9.11 |
| `recipes-core/psplash/psplash_git.bbappend` | l'immagine "HomeTerminal System 1.0" in psplash, senza l'avvio di upstream | 9.10 |
| `recipes-core/splash` | quando e per quanto si vede psplash | 9.10 |
| `recipes-core/utente` | l'utente `utente`, la chiave SSH, `~/wifi` | 11, 18 |
| `recipes-core/pc-config` | profilo della shell, sudo, lingua, console, tmux | 11 |
| `recipes-core/modalita` | target e servizi delle modalità, `dopo`, `modalita`, regole udev | 13 |
| `recipes-core/servizi` | le quattro finestre dei server, `applica`, `monitord` | 19 |
| `recipes-core/packagegroups/packagegroup-pc.bb` | il contenuto della modalità PC | 17 |
| `recipes-core/dropbear/dropbear_%.bbappend` | SSH solo a chiave, niente root | 12 |
| `recipes-core/systemd/systemd_%.bbappend` | timesyncd acceso, server NTP | 11 |
| `recipes-core/seatd/seatd_%.bbappend` | demone seatd spento (Weston usa logind) | 17 |
| `recipes-networking/ip-lan-start/network.bb` | eth0 statica | 12 |
| `recipes-networking/wifi` | wlan0 in DHCP e i pacchetti del WiFi | 12 |
| `recipes-networking/reti` | la finestra per scegliere la rete WiFi | 18 |
| `recipes-networking/weechat/weechat_%.bbappend` | weechat compilato con gli header Python della scheda | 7.9 |
| `recipes-connectivity/wpa-supplicant/wpa-supplicant_%.bbappend` | credenziali, avvio legato alla chiavetta, gruppo netdev | 12 |
| `recipes-connectivity/samba/samba_%.bbappend` | Samba senza stampa, LDAP, avahi; spento all'avvio | 19 |
| `recipes-support/neovim/neovim_0.12.6.bb` | neovim con PUC Lua (e la sua metà native) | 17 |
| `recipes-support/tree-sitter`, `unibilium` | librerie per neovim | 17 |
| `recipes-support/gpm/gpm_%.bbappend` | demone gpm spento | 11 |
| `recipes-extended/ranger/ranger_1.9.4.bb` | ranger installato a mano | 17 |
| `recipes-extended/shadow/shadow-securetty_%.bbappend` | root solo dalla seriale | 11 |
| `recipes-extended/procps/procps_%.bbappend` | niente log dei "martian source" | 10 |
| `recipes-graphics/wayland/weston_%.bbappend`, `weston-init.bbappend` | Weston senza EGL/Xwayland, con le icone e la tastiera sullo sfondo | 17 |
| `recipes-graphics/pc-grafica` | la scrivania della modalità PC | 17 |
| `recipes-graphics/foot` | foot 1.28, fcft 3.3.3, tllist 1.1.0 | 17 |
| `recipes-graphics/lvgl` | LVGL a 16 bit con NEON (oggi solo `lvgl-dev`, per programmare) | 17 |
| `recipes-qt/qt6/qtbase_%.bbappend` | Qt senza GPU | 7.7 |
| `recipes-meteo/meteo` | `meteo`, `menu`, `meteo-imposta` | 14, 15 |
| `recipes-giochi/giochi` | `giochi` e i collegamenti ai quattro giochi | 16 |
| `recipes-pihole/pihole-ftl`, `recipes-pihole/pihole` | Pi-hole dai sorgenti | 19 |

### Convenzioni e trappole della build

- **Mai un file chiamato `defconfig`** in `recipes-kernel/linux/files/`:
  oscurerebbe `bb.org_defconfig`, il kernel partirebbe da allnoconfig e
  all'avvio darebbe `data abort`. I fragment `.cfg` sono sicuri.
- **Niente archivi GitHub `/archive/`** in `SRC_URI` (il QA li rifiuta,
  GitHub li rigenera): `git://...;protocol=https;nobranch=1;tag=<tag>` con
  `SRCREV` al commit del tag.
- **Un solo `:prepend` per task**: due prepend dello stesso task non
  girano nell'ordine scritto.
- **Le prove sul PC scrivono in `build/`**, mai in `files/src`: tutto ciò
  che sta lì entra nei sorgenti della recipe, e un binario x86 lasciato in
  `src/` potrebbe finire nell'immagine.
- **Dopo ogni pacchetto nuovo** guardare i servizi abilitati nel rootfs
  (`build/tmp/work/.../hometerminal-image/1.0/rootfs/etc/systemd/system/*.wants/`):
  un pacchetto può portare un demone acceso (è successo con gpm e seatd).
  Un preset non spegne un servizio che la recipe stessa abilita: serve
  `SYSTEMD_AUTO_ENABLE = "disable"` in un bbappend.
- `bitbake -n hometerminal-image` risolve i nomi dei pacchetti in pochi
  secondi: un nome sbagliato dà "Nothing RPROVIDES".
- weechat, dopo l'arrivo di `pam`, prendeva gli header Python del PC
  ("LONG_BIT definition appears wrong"): il suo bbappend passa
  `-DPython_INCLUDE_DIR` agli header della scheda.

## Le immagini


### `hometerminal-image`

`recipes-images/prod-image/hometerminal-image.bb` (`inherit core-image`,
`NO_RECOMMENDATIONS = "1"`). Ciò che installa, e perché:

| Pacchetto | Ruolo |
|---|---|
| `systemd-networkd`, `network` | rete di eth0 (networkd va nominato: è solo una raccomandazione di systemd) |
| `wifi` | WiFi della chiavetta in DHCP, con supplicant, firmware, regdb, iw |
| `utente` | l'utente `utente`, la chiave SSH, `~/wifi` |
| `grow-rootfs` | allargamento del rootfs al primo avvio |
| `packagegroup-pc` | tutta la modalità PC da terminale |
| `kernel-modules` | **tutti** i moduli del kernel (circa 33 MB di memoria di massa, non di RAM): sta qui e non nel packagegroup perché è un pacchetto della macchina |
| `splash` | la schermata di avvio (porta psplash) |
| `meteo` | meteo, menu e impostazioni del meteo (porta Qt) |
| `giochi` | i giochi |
| `pc-grafica` | la scrivania Weston |
| `reti` | la finestra del WiFi |
| `servizi` | i server della casa (porta Samba, Pi-hole, nftables, vnStat, nmap) |
| `modalita` | i target delle modalità e il menu all'avvio |

E inoltre:

- `IMAGE_FEATURES`: `ssh-server-dropbear`, `doc-pkgs` (le pagine man di
  ogni pacchetto), `package-management` (opkg e il suo database);
- `IMAGE_LINGUAS:append = " it-it"`: il locale italiano e le traduzioni
  di ogni pacchetto;
- `IMAGE_INSTALL:remove = "bluez5 ofono neard avahi-daemon rpcbind"`: rete
  di sicurezza contro demoni portati da percorsi diversi dalle feature;
- `EXTRA_USERS_PARAMS = "usermod -s /usr/bin/bash root;"`: bash per root;
- `/etc/motd` svuotato (niente avviso "Poky is a reference distribution")
  e tolta la riga che `/etc/issue` aggiungerebbe per invitare a entrare
  come root senza password (comparirebbe anche sul display);
- `IMAGE_BOOT_FILES`: `MLO`, `u-boot.img`, `boot.scr`, `custom.itb`;
  `boot-hometerminal` deve aver fatto il suo `do_deploy` prima di `do_image_wic`;
- `IMAGE_FSTYPES = "wic.xz wic.bmap"`: l'immagine compressa e la mappa dei
  blocchi usati, così bmaptool scrive solo quelli;
- feed di opkg: `PACKAGE_FEED_URIS = "${HOMETERMINAL_FEED_URI}"`,
  `PACKAGE_FEED_BASE_PATHS = "ipk"`.

### `hometerminal-flasher`

Una seconda immagine con lo stesso `hometerminal.wks` e gli stessi file di
avvio, un rootfs minimo (`packagegroup-core-boot` e
`scrivi-emmc`) e, dentro `/usr/share/flasher/`, il
`.wic.xz` e il `.wic.bmap` di `hometerminal-image`. Costruirla ricostruisce
prima `hometerminal-image` (dipendenza su `do_image_complete`). Dettagli nel
[15-flasher](../15-flasher/context.md).

### Cosa esce dalla build

In `build/deploy-ti/images/beaglebone-hometerminal/` (valori della build del
2026-11-29):

| File | Cos'è | Dimensione |
|---|---|---|
| `hometerminal-image-beaglebone-hometerminal.rootfs.wic.xz` (+ `.wic.bmap`) | l'immagine da scrivere | 245 MB compressa, 1,78 GB scritta, 1,06 GB di blocchi usati |
| `hometerminal-flasher-beaglebone-hometerminal.rootfs.wic.xz` (+ `.wic.bmap`) | la microSD che scrive la eMMC | 284 MB compressa |
| `hometerminal-image-beaglebone-hometerminal.rootfs.manifest` | l'elenco dei pacchetti | 3721 righe |
| `custom.itb` | FIT firmato: kernel, device tree, script | 8,7 MB |
| `boot.scr` | lo script esterno (legacy) | 3,8 KB |
| `MLO`, `u-boot.img` | i bootloader | 102 KB, 1,6 MB |
| `zImage`, i `.dtb` | kernel e device tree (già dentro il FIT) | 8,6 MB |

Il rootfs ha circa 790 MB di contenuto; serve una memoria da almeno 2 GB,
e al primo avvio il rootfs si allarga fino a riempirla.

## Le variabili di configurazione

In `build/conf/local.conf` (in git) o, per i valori di una singola
installazione, in `build/conf/personale.conf` (fuori da git; modello
`personale.conf.esempio`). Quelle senza predefinito sono obbligatorie: se
mancano la build si ferma.

| Variabile | Predefinito | Usata da |
|---|---|---|
| `HOMETERMINAL_FIT_SIGN_KEYDIR` | nessuno | U-Boot e `boot-hometerminal`: la chiave di firma |
| `HOMETERMINAL_SSHDIR` | nessuno | `utente`: `authorized_keys` |
| `HOMETERMINAL_UTENTE_PASSWD` | nessuno | `utente`: hash della password, `$` scritti `\$` |
| `HOMETERMINAL_WIFIDIR` | nessuno | wpa-supplicant: `wpa_supplicant-wlan0.conf` |
| `HOMETERMINAL_LAN_ADDRESS` | `192.168.1.50/24` | `network` |
| `HOMETERMINAL_LAN_GATEWAY` | `192.168.1.1` | `network` |
| `HOMETERMINAL_LAN_DNS` | il gateway | `network` (più server separati da spazi) |
| `HOMETERMINAL_FEED_URI` | vuoto (opkg senza feed) | l'immagine: `/etc/opkg/base-feeds.conf` |
| `HOMETERMINAL_DTB_NAME` | `am335x-boneblack-revd.dtb` | la macchina e `boot-hometerminal`: il device tree nel FIT |
| `HOMETERMINAL_SPLASH_SECONDI` | `5` | `splash` |
| `HOMETERMINAL_UTENTE` | `utente` | `utente`, `modalita`, `pc-grafica`, `servizi`: va cambiato in `personale.conf` perché valga per tutti |
| `HOMETERMINAL_FLASHER_IMMAGINE` | `hometerminal-image` | `hometerminal-flasher`: quale immagine scrivere nella eMMC |
| `EXTRA_IMAGE_FEATURES` | | `allow-empty-password empty-root-password`; mai `allow-root-login` |
| `BB_NUMBER_THREADS`, `PARALLEL_MAKE` (e per le recipe di Qt) | 8, `-j 12`, `-j 8` | la memoria del PC di build |

## Per Claude: le recipe del layer con i nomi attuali

Né le cartelle delle recipe né i file `.bb` di ciò che va sulla scheda
portano il nome del progetto (le cartelle dal 2026-11-29).

| Cartella | Recipe | Pacchetto sulla scheda |
|---|---|---|
| `recipes-bsp/boot-scripts/` | `boot-hometerminal.bb` | nessuno (solo `boot.scr` e `custom.itb` nel deploy) |
| `recipes-bsp/u-boot/` | `u-boot-bb.org_%.bbappend` | (`MLO`, `u-boot.img`) |
| `recipes-kernel/linux/` | `linux-bb.org_%.bbappend` | kernel e `kernel-modules` |
| `recipes-images/prod-image/` | `hometerminal-image.bb`, `hometerminal-flasher.bb`, `wks/hometerminal.wks` | (immagini) |
| `recipes-core/grow-rootfs/` | `grow-rootfs.bb` | `grow-rootfs` |
| `recipes-core/modalita/` | `modalita.bb` | `modalita` |
| `recipes-core/pc-config/` | `pc-config.bb` | `pc-config` |
| `recipes-core/scrivi-emmc/` | `scrivi-emmc_1.0.bb` | `scrivi-emmc` (solo nel flasher) |
| `recipes-core/servizi/` | `servizi_1.0.bb` | `servizi` |
| `recipes-core/splash/` | `splash.bb` | `splash` |
| `recipes-core/utente/` | `utente.bb` | `utente` |
| `recipes-core/packagegroups/` | `packagegroup-pc.bb` | `packagegroup-pc` e `packagegroup-pc-*` |
| `recipes-core/psplash/`, `dropbear/`, `systemd/`, `seatd/` | bbappend | (modificano pacchetti upstream) |
| `recipes-networking/ip-lan-start/` | `network.bb` | `network` |
| `recipes-networking/wifi/` | `wifi.bb` | `wifi` |
| `recipes-networking/reti/` | `reti_1.0.bb` | `reti` |
| `recipes-meteo/meteo/` | `meteo_1.0.bb` | `meteo` (programmi `meteo`, `menu`, `meteo-imposta`) |
| `recipes-giochi/giochi/` | `giochi_1.0.bb` | `giochi` |
| `recipes-graphics/pc-grafica/` | `pc-grafica.bb` | `pc-grafica` |
| `recipes-graphics/foto/` | `foto_1.0.bb` | `foto` (visore e foto in `/usr/share/foto`) |
| `recipes-graphics/foot/` | `foot`, `fcft`, `tllist` | `foot` |
| `recipes-graphics/wayland/` | bbappend di weston e weston-init | `weston` con le patch |
| `recipes-pihole/` | `pihole-ftl_6.8.bb`, `pihole_6.5.bb` | `pihole-ftl`, `pihole` |
| `recipes-support/`, `recipes-extended/` | neovim, tree-sitter, unibilium, ranger, bbappend | |

## Per Claude: la regola dei nomi (dal 2026-11-23)

- Sulla scheda nessun nome di file o cartella contiene il nome del progetto: una
  recipe nuova che installa qualcosa ha un nome senza il nome del progetto (il nome
  del pacchetto è il nome della recipe e finisce in
  `/var/lib/opkg/info/` e in `98-<pacchetto>.preset`).
- Programmi, unità, configurazioni, cartelle, percorsi nel codice: senza
  il nome del progetto. Se il nome resterebbe vuoto o in conflitto, "custom"
  (`custom.itb`, `10-custom.preset`, `logind.conf.d/custom.conf`,
  `custom-pihole`).
- Lo portano solo: `meta-hometerminal`, la distro `hometerminal`,
  la macchina `beaglebone-hometerminal`, `hometerminal-image`, `hometerminal-flasher`,
  `boot-hometerminal.bb`, `hometerminal.its`, `hometerminal.wks`, `hometerminal-fit-key`, le
  variabili `HOMETERMINAL_*`, le patch, i sorgenti che non si installano con il
  loro nome, le cartelle delle prove sul PC.
- Controllo dopo ogni build:
  `find build/tmp/work/beaglebone_hometerminal-poky-linux-gnueabi/hometerminal-image/1.0/rootfs -iname '*hometerminal*'`
  deve essere vuoto.
- Il nome del feed opkg della macchina lo cambia `feed_senza_nome_progetto` in
  `IMAGE_PREPROCESS_COMMAND` di `hometerminal-image.bb` (non in
  `ROOTFS_POSTPROCESS_COMMAND`: `base-feeds.conf` si scrive dopo).

## Per Claude: aggiungere un pacchetto all'immagine

1. Il nome esatto del pacchetto:
   `ls build/tmp/pkgdata/beaglebone-hometerminal/runtime/ | grep <nome>`.
2. Niente LuaJIT; il layer deve essere in `bblayers.conf`.
3. Nel sotto-pacchetto giusto di `packagegroup-pc.bb` (commenti al massimo
   3 per file, in inglese); o negli `RDEPENDS` della recipe che lo usa.
4. Nominare ciò che arrivava per raccomandazione.
5. `bitbake -n hometerminal-image`, poi `bitbake hometerminal-flasher`.
6. Guardare i `.wants` del rootfs.
