---
status: draft
last_updated: 2026-11-29
phase: coding
related: [18-comandi/overview.md, 02-build-e-layer/context.md, 19-verifiche/context.md, 18-comandi/changelog.md]
---


# Contesto — 18-comandi: comandi e tasti

Tutti i comandi, sul PC e sulla scheda, con i nomi attuali; il manuale ne riprende i principali (appendici E e G).

## Comandi

I comandi che servono, sul PC di build e sulla scheda. Il perché di
ciascuno sta negli altri documenti.

### Sul PC di build

#### Il repository

```bash
git clone --recursive https://github.com/MatteoAnselmi99/HomeTerminal.git ~/HomeTerminal
cd ~/HomeTerminal
git submodule update --init --recursive                     # se clonato senza --recursive
cp build/conf/personale.conf.esempio build/conf/personale.conf   # poi completarlo (password, feed)
git status                                                  # prima di ogni commit: niente chiavi, password, foto
git diff --cached --stat                                    # cosa entra nel commit
```

#### Ambiente e build

```bash
. ~/HomeTerminal/build/init-build-env                       # entra nell'ambiente (cd in build/)
bitbake hometerminal-flasher                                # SEMPRE: hometerminal-image e il flasher che la scrive nella eMMC
bitbake hometerminal-image                                  # solo l'immagine
bitbake -n hometerminal-image                               # dry-run: risolve i nomi dei pacchetti in pochi secondi
bitbake <recipe>                                            # una sola recipe (es. neovim, ranger)
bitbake -c cleansstate <recipe>                             # ricostruzione da zero di una recipe
bitbake-getvar -r <recipe> --value <VARIABILE>              # valore di una variabile per una recipe
```

Uscita in `build/deploy-ti/images/beaglebone-hometerminal/`:
`hometerminal-image-beaglebone-hometerminal.rootfs.wic.xz` (+ `.wic.bmap`),
`custom.itb`, `boot.scr`, `MLO`, `u-boot.img`, i dtb.

#### Scrivere la microSD

```bash
bmaptool copy build/deploy-ti/images/beaglebone-hometerminal/hometerminal-image-beaglebone-hometerminal.rootfs.wic.xz /dev/sdX
```

Controllare **due volte** `/dev/sdX` (`lsblk`) prima di scrivere.

#### Mettere il sistema nella eMMC

```bash
bitbake hometerminal-flasher        # la microSD che scrive hometerminal-image nella eMMC
bmaptool copy build/deploy-ti/images/beaglebone-hometerminal/hometerminal-flasher-beaglebone-hometerminal.rootfs.wic.xz /dev/sdX
```

Poi la microSD nella scheda, accensione (senza S2 se nella eMMC c'è già
il nostro sistema; S2 premuto se ha un altro bootloader), e a lavoro
finito (scheda spenta) togliere la microSD.

#### Servire i pacchetti alla scheda (opkg)

```bash
~/HomeTerminal/build/serve-feed     # bitbake package-index + HTTP su :8000, Ctrl-C per fermare
```

#### Credenziali WiFi

```bash
cd ~/HomeTerminal/crypto/wifi
printf 'ctrl_interface=/run/wpa_supplicant\nupdate_config=1\ncountry=IT\n\n' > wpa_supplicant-wlan0.conf
wpa_passphrase "NOME-DELLA-RETE" | grep -v '#psk' >> wpa_supplicant-wlan0.conf
chmod 600 wpa_supplicant-wlan0.conf
```

Poi `bitbake hometerminal-flasher`.

#### Console seriale della scheda

Con un adattatore USB-seriale a 3,3 V sull'header J1:

```bash
picocom -b 115200 /dev/ttyUSB0      # uscita: Ctrl-A Ctrl-X
```

Con `quiet` nei bootargs il kernel scrive sulla seriale solo avvisi ed
errori. Per un boot con tutti i messaggi: **Ctrl+C** nei 2 s dopo
`starting USB...` (dalla seriale o dalla tastiera USB: dal 2026-10-26 un
altro tasto non ferma più l'avvio), nel menu "Avvio con i messaggi del
kernel sul display" (anche sul display), oppure "0. Riga di comando di
U-Boot" e

```
setenv optargs loglevel=8; boot
```

Nella riga di comando di U-Boot: `run hometerminal_menu` riapre il menu,
`coninfo` dice quali ingressi e uscite sono attivi (`usbkbd`,
`vidconsole`), `usb tree` i dispositivi USB.

#### SSH

```bash
ssh utente@192.168.1.50              # solo con la chiave di crypto/ssh/authorized_keys (root non entra)
ssh utente@192.168.1.50 sudo -i      # e poi root
wifi                                 # sulla scheda: sceglie la rete WiFi e la salva (= ~/wifi di `utente`)
modalita                             # sulla scheda: la modalità attiva (menu, meteo, giochi, pc)
modalita menu                        # torna al menu sul display (anche da SSH; meteo, giochi, pc)
journalctl -b -u menu -u meteo -u giochi   # cosa hanno fatto menu, meteo e giochi
meteo -l                             # i temi della dashboard (non serve il display)
layers/meta-hometerminal/recipes-meteo/meteo/files/pc/prova-sul-pc <dati>   # sul PC (qemu-arm, dopo bitbake meteo): screenshot dei temi con sei scelte dei dati, del menu, e prova di meteo-imposta
sudo systemctl stop menu.target      # a mano: prima liberare display e console fermando la modalità attiva (dalla modalità PC: pc.target)
sudo systemd-run --uid=utente -p TTYPath=/dev/tty1 -p StandardInput=tty -p TTYReset=yes --wait meteo -t aurora   # il meteo con un tema preciso, sulla console del display come il suo servizio (non ancora provato sulla scheda)
sudo systemd-run --uid=utente -p TTYPath=/dev/tty1 -p StandardInput=tty -p TTYReset=yes --wait tetris            # un gioco direttamente (anche invaders, pacman, pong; giochi per la scelta); Esc esce
modalita menu                        # finita la prova, di nuovo il menu
cat ~/.local/share/giochi/*.record          # i record (invaders, tetris, pacman, pong = partite vinte)
journalctl -b -u pc-grafica   # la scrivania della modalità PC (Weston); solo tastiera: frecce e Invio sulle icone, Maiusc+Esc chiude
layers/meta-hometerminal/recipes-graphics/wayland/files/pc/prova-scrivania [cartella]   # sul PC (dopo bitbake weston e hometerminal-image): Weston headless sotto qemu con la tastiera finta, 12 controlli sulla scrivania
sudo udevadm info /dev/input/event0 | grep -E "ID_INPUT|LIBINPUT_IGNORE"   # un mouse deve avere LIBINPUT_IGNORE_DEVICE=1
reti                          # nella scrivania: finestra per scegliere la rete WiFi (fuori: ~/wifi)
meteo-imposta                 # nella scrivania (icona Meteo): città, dati e tema della dashboard meteo
cat ~/.config/meteo.conf      # cosa ha salvato (vale sopra /etc/meteo.conf)
layers/meta-hometerminal/recipes-networking/reti/files/pc/prova-sul-pc [cartella]   # sul PC (qemu-arm, dopo bitbake reti): prova con un wpa_supplicant finto e screenshot
loginctl                             # le sessioni (seriale, SSH, Weston)
make -C layers/meta-hometerminal/recipes-giochi/giochi/files/src pc   # sul PC: i giochi con un giocatore automatico, in build/giochi-pc
```

#### Ispezionare ciò che è stato costruito

```bash
R=build/tmp/work/beaglebone_hometerminal-poky-linux-gnueabi/hometerminal-image/1.0/rootfs
ls $R/etc/systemd/system/*.wants/                                        # servizi abilitati
cat build/deploy-ti/images/beaglebone-hometerminal/hometerminal-image-beaglebone-hometerminal.rootfs.manifest   # pacchetti
ls build/tmp/pkgdata/beaglebone-hometerminal/runtime/ | grep <nome>           # nomi esatti dei pacchetti
build/tmp/sysroots-components/x86_64/u-boot-tools-native/usr/bin/dumpimage -l build/deploy-ti/images/beaglebone-hometerminal/custom.itb   # contenuto e firma del FIT
grep CONFIG_<OPZIONE> build/tmp/work/beaglebone_hometerminal-poky-linux-gnueabi/linux-bb.org/6.12.34+git/build/.config   # configurazione del kernel
grep hometerminal_splash build/tmp/work/beaglebone_hometerminal-poky-linux-gnueabi/u-boot-bb.org/2025.10+git/build/System.map   # lo splash dentro U-Boot
```

La chiave pubblica nel device tree che U-Boot usa sulla BBB (immagine 6
di `u-boot.img`, `am335x-boneblack`; l'elenco con `dumpimage -l`), e la
stessa verifica che fa U-Boot (17-trappole, 17quindecies):

```bash
U=build/tmp/sysroots-components/x86_64/u-boot-tools-native/usr/bin
F=build/tmp/sysroots-components/x86_64/dtc-native/usr/bin
I=build/deploy-ti/images/beaglebone-hometerminal
$U/dumpimage -T flat_dt -p 6 -o /tmp/boneblack.dtb $I/u-boot.img
$F/fdtget /tmp/boneblack.dtb /signature/key-hometerminal-fit-key required   # deve dire: conf
$U/fit_check_sign -f $I/custom.itb -k /tmp/boneblack.dtb             # deve finire con hometerminal-fit-key+ e uscita 0
```

#### Rifare le immagini di avvio

Dalla cartella di ogni script (serve Pillow), poi `bitbake
hometerminal-flasher`:

```bash
cd layers/meta-hometerminal/recipes-bsp/u-boot/files && ./crea-splash-uboot   # U-Boot: HomeTerminal Boot 1.0
cd layers/meta-hometerminal/recipes-core/psplash/files && ./crea-splash       # psplash: HomeTerminal System 1.0
```

#### Lanciare un binario ARM della scheda sul PC

```bash
R=~/HomeTerminal/build/tmp/work/beaglebone_hometerminal-poky-linux-gnueabi/hometerminal-image/1.0/rootfs
Q=~/HomeTerminal/build/tmp/sysroots-components/x86_64/qemu-native/usr/bin/qemu-arm
env -i HOME=/tmp TERM=xterm LANG=it_IT.UTF-8 PATH=/usr/bin:/usr/sbin QEMU_LD_PREFIX=$R $Q -L $R $R/usr/bin/python3 -c 'print("ciao")'
```

Niente programmi interattivi (vedi [19-verifiche](../19-verifiche/context.md)).

### Sulla scheda

#### Sistema e memoria

```bash
cat /proc/device-tree/model                       # "TI AM335x BeagleBone Black rev D"
df -h /                                           # spazio del rootfs
journalctl -u grow-rootfs                  # esito dell'allargamento al primo avvio
lsblk -d -o NAME,SIZE,TYPE                        # dischi (mmcblk0 = microSD, mmcblk1 = eMMC)
for d in /sys/block/mmcblk?; do echo "$d: $(cat $d/device/type) $(cat $d/device/name)"; done
free -h; swapon --show; zramctl                   # RAM e swap compresso
htop; btop; iotop                                 # processi, I/O
systemctl --failed                                # servizi falliti
journalctl -b -p warning                          # avvisi dell'avvio
```

#### Rete

```bash
networkctl                                        # stato delle interfacce
networkctl status wlan0
ip addr; ip route                                 # metrica 0 su eth0, 600 sul WiFi
resolvectl status                                 # DNS
iw dev; iw wlan0 link
wpa_cli -i wlan0 status                           # wpa_state=COMPLETED se associata
journalctl -u wpa_supplicant@wlan0
systemctl restart wpa_supplicant@wlan0            # dopo aver cambiato /etc/wpa_supplicant/wpa_supplicant-wlan0.conf
timedatectl                                       # NTP sincronizzato?
```

#### Pacchetti

```bash
opkg update                     # con serve-feed acceso sul PC
opkg list | grep <nome>
opkg install <pacchetto>
opkg list-installed
```

Se l'IP del PC è cambiato: `/etc/opkg/base-feeds.conf`.

#### Server della casa (servizi)

```bash
cat /run/servizi/*.stato                   # l'esito dell'ultima applicazione di ogni servizio
journalctl -u 'applica@*'                  # lo script applica
sudo /usr/libexec/servizi/applica firewall # riapplica a mano (fileserver, monitor, pihole, firewall)
sudo nft list table inet hometerminal                   # le regole del firewall, con i contatori
journalctl -k | grep firewall                     # i tentativi bloccati
systemctl status smb pihole-FTL monitord
cat /var/lib/monitor/dispositivi           # i dispositivi visti dal monitor
pihole status                                     # Pi-hole (anche: pihole -g per le liste)
dig @192.168.1.50 example.com                     # Pi-hole risponde (da un altro PC)
```

Sul PC:

```bash
layers/meta-hometerminal/recipes-core/servizi/files/pc/prova-sul-pc [cartella]   # le quattro finestre sotto qemu, con i copioni, e lo script applica
HOMETERMINAL_RADICE=/tmp/r sh layers/meta-hometerminal/recipes-core/servizi/files/applica firewall   # lo script su una radice finta
```

#### Display

```bash
dmesg | grep -i -E "it6612|tilcdc|drm"
cat /sys/class/drm/card*-HDMI-A-1/status
cat /sys/class/drm/card*-HDMI-A-1/modes          # deve comparire 800x480
```

#### Utenti e lingua

```bash
useradd -m -s /bin/bash -G sudo nome && passwd nome
localectl                                         # lingua e tastiera
localectl set-locale LANG=it_IT.UTF-8 LC_NUMERIC=C.UTF-8
timedatectl set-timezone Europe/Rome
```

#### Elettronica

```bash
gpioinfo                                          # linee GPIO
gpioset -c gpiochip1 28=1                         # libgpiod 2: linea 28 di gpiochip1 a 1, finché non si interrompe (Ctrl-C)
i2cdetect -y -r 2                                 # dispositivi sul bus I2C 2
picocom -b 115200 /dev/ttyUSB0                    # adattatore USB-seriale
evtest                                            # eventi di tastiere/joystick
```

#### Allargare il rootfs a mano (se il servizio fallisse)

```bash
parted /dev/mmcblk1     # print → Fix; resizepart 2 100% → Yes; quit
resize2fs /dev/mmcblk1p2
```

## Tutti i tasti

**U-Boot** (layout americano)

| Tasto | Effetto |
|---|---|
| Ctrl+C nei 2 s dopo `starting USB...` | menu di avvio |
| frecce, Invio, numeri | scelgono e avviano una voce |
| Esc | riga di comando |

**Menu delle modalità**

| Tasto | Effetto |
|---|---|
| frecce | cambiano voce |
| Invio | avvia la modalità |

**Meteo**

| Tasto | Effetto |
|---|---|
| frecce sinistra/destra | tema |
| Esc | menu |

**Giochi**: la tabella completa in [11-giochi](../11-giochi/context.md). In breve: frecce e Invio nella scelta, Esc
indietro, P pausa, Spazio spara o fa cadere, X/Z ruotano, W/S per la
racchetta di sinistra.

**Scrivania**

| Tasto | Effetto |
|---|---|
| frecce, Inizio, Fine | scelgono l'icona |
| Invio o Ctrl+Invio | apre |
| Esc | chiude una finestra grafica |
| Maiusc+Esc | chiude qualunque finestra |
| Super+Tab | finestra successiva |
| Super+Maiusc+frecce, Super+Maiusc+M, Super+Maiusc+F | metà schermo, massimizza, schermo intero |
| Super+K | chiude a forza |
| Ctrl+Alt+F6 | login di riserva su tty6 |

**Terminale (foot)**

| Tasto | Effetto |
|---|---|
| Ctrl+Maiusc+N | terminale nuovo |
| Maiusc+PagSu, Maiusc+PagGiù | scorre |
| Ctrl+Maiusc+R, poi Invio | cerca e copia |
| Ctrl+Maiusc+V, Maiusc+Ins | incolla |

**Finestre Qt della scrivania** (Meteo, i quattro server)

| Tasto | Effetto |
|---|---|
| Tab, Maiusc+Tab (e le frecce) | elemento successivo, precedente |
| Spazio, Invio | usa l'elemento |
| frecce sinistra/destra | le scelte "‹ ›" |
| Ctrl+S | salva |
| Esc | chiude (con modifiche avvisa, Esc di nuovo esce) |

**Foto**

| Tasto | Effetto |
|---|---|
| destra, giù, Spazio, PagGiù | foto successiva |
| sinistra, su, PagSu | foto precedente |
| Inizio, Fine | prima, ultima |
| Esc | chiude |

**Reti WiFi**

| Tasto | Effetto |
|---|---|
| su/giù, Invio | sceglie e collega |
| R | cerca di nuovo |
| Tab (nella password) | mostra/nasconde |
| Esc | dalla password all'elenco; dall'elenco chiude |

## Comandi rapidi

**Sul PC**

```bash
. ~/HomeTerminal/build/init-build-env     # l'ambiente di build
bitbake hometerminal-flasher                                        # SEMPRE: l'immagine e il flasher
bitbake -n hometerminal-image                                       # controlla i nomi dei pacchetti
bitbake -c cleansstate <recipe>                               # una recipe da zero
bitbake-getvar -r <recipe> --value <VARIABILE>                # il valore di una variabile
bmaptool copy <file .wic.xz> /dev/sdX                         # scrivere una microSD
~/HomeTerminal/build/serve-feed            # il feed opkg
~/HomeTerminal/crypto/LEGGIMI.md            # chiavi e rete WiFi di partenza
picocom -b 115200 /dev/ttyUSB0                                # la seriale della scheda
ssh utente@192.168.1.50                                       # la scheda
```

**Sulla scheda**

```bash
modalita [menu|meteo|giochi|pc]            # mostra o cambia la modalità
menu                                       # torna al menu (dalla modalità PC)
wifi                                       # sceglie la rete WiFi
systemctl --failed                         # servizi falliti
journalctl -b -p warning                   # avvisi dell'avvio
journalctl -b -u menu -u meteo -u giochi -u pc-grafica
cat /run/servizi/*.stato            # l'esito dei server
journalctl -u 'applica@*'           # lo script dei server
sudo /usr/libexec/servizi/applica firewall   # riapplicare a mano
sudo nft list table inet hometerminal            # le regole del firewall
networkctl; resolvectl status; iw dev      # rete
free -h; swapon --show; df -h /            # memoria e spazio
sudo opkg update && sudo opkg install <pacchetto>
sudo poweroff
```
