SUMMARY = "BeagleBone Black - progetto HomeTerminal"
DESCRIPTION = "Immagine per BBB 32 bit: boot da FIT firmato, kernel, \
rootfs, rete statica, SSH a sola chiave (utente utente), NTP, e la modalita' PC (Linux \
classico da terminale con ranger, nvim, gcc)."
LICENSE = "MIT"

inherit core-image

KERNEL_IMAGETYPE = "zImage"

WKS_SEARCH_PATH = "${THISDIR}/wks"
WKS_FILE = "hometerminal.wks"

# ATTENZIONE: NO_RECOMMENDATIONS butta via TUTTI gli RRECOMMENDS. Ogni
# pacchetto che arriverebbe solo per raccomandazione (systemd-networkd,
# per esempio) va elencato esplicitamente in IMAGE_INSTALL o in un
# RDEPENDS, altrimenti non entra nell'immagine e nessuno lo segnala.
NO_RECOMMENDATIONS = "1"

# Rete d'appoggio: rimuove eventuali daemon non voluti anche se
# venissero tirati dentro da percorsi diversi da DISTRO_FEATURES
# (es. MACHINE_EXTRA_RRECOMMENDS di meta-ti/meta-beagle)
IMAGE_INSTALL:remove = "bluez5 ofono neard avahi-daemon rpcbind"

# Rimuove il banner "WARNING: Poky is a reference Yocto Project
# distribution..." mostrato dopo il login (viene da /etc/motd)
create_hometerminal_motd () {
    echo "" > ${IMAGE_ROOTFS}/etc/motd
}
ROOTFS_POSTPROCESS_COMMAND += "create_hometerminal_motd; "

# boot.scr e custom.itb (kernel + dtb + script firmati) li produce
# boot-hometerminal nel suo do_deploy: wic li deve trovare gia' in
# DEPLOY_DIR_IMAGE quando assembla la FAT di boot.
EXTRA_IMAGEDEPENDS += "boot-hometerminal"
do_image_wic[depends] += "boot-hometerminal:do_deploy"

IMAGE_INSTALL:append = " \
    systemd-networkd \
    network \
    utente \
    grow-rootfs \
    wifi \
"

# ---------------------------------------------------------------------
# MODALITA' PC - Linux classico da terminale
# ---------------------------------------------------------------------
# Tutto il contenuto sta in packagegroup-pc (shell ed editing,
# processi, memoria, permessi, dischi, rete, sviluppo C, librerie).
#
# kernel-modules: tutti i moduli del kernel (circa 33 MB). Prima
# l'immagine non ne aveva nessuno - NO_RECOMMENDATIONS butta via
# MACHINE_EXTRA_RRECOMMENDS - e i =m di bb.org_defconfig servono qui:
# zram per lo swap compresso, nf_tables per nftables, usb-storage,
# exfat e ntfs3 per le chiavette. Si caricano solo quando serve (udev o
# modprobe): occupano microSD, non RAM. Sta qui e non nel packagegroup
# perche' e' un pacchetto della macchina, il packagegroup no.
IMAGE_INSTALL:append = " \
    packagegroup-pc \
    kernel-modules \
"

# Schermata di avvio sul display: splash (quando e per quanto,
# recipes-core/splash) tira dentro psplash (l'immagine, bbappend
# in recipes-core/psplash). Nominato qui e non con IMAGE_FEATURES
# "splash", che passa da SPLASH e dalle MACHINE_FEATURES e porterebbe
# l'avvio di upstream.
IMAGE_INSTALL:append = " splash"

# ---------------------------------------------------------------------
# GRAFICA SUL DISPLAY: Qt6
# ---------------------------------------------------------------------
# Niente GPU (l'SGX530 ha un driver TI solo per il kernel di TI): si
# disegna con la CPU. Menu, meteo e reti sono in Qt6 (dal
# 2026-10-24, prima LVGL), senza GL: QtGui con QPainter, su /dev/fb0
# (linuxfb) per menu e meteo, su Wayland nella scrivania per
# reti. Qt arriva con le loro recipe (qtbase, qtbase-plugins);
# configurazione in recipes-qt/qt6/qtbase_%.bbappend. I giochi restano
# in C su DRM.

# ---------------------------------------------------------------------
# MODALITA' METEO
# ---------------------------------------------------------------------
# meteo: dashboard in Qt6 con i dati di Open-Meteo, quattro temi,
# e il menu delle modalita' (recipes-meteo/meteo). Luogo e tema
# in /etc/meteo.conf.
IMAGE_INSTALL:append = " meteo"

# ---------------------------------------------------------------------
# MODALITA' GIOCHI
# ---------------------------------------------------------------------
# giochi: i giochi in C su DRM ed evdev, con la tastiera
# (recipes-giochi/giochi): la scelta del gioco, Space Invaders,
# Tetris, Pac-Man, ping-pong.
IMAGE_INSTALL:append = " giochi"

# ---------------------------------------------------------------------
# MODALITA' PC GRAFICA: Weston
# ---------------------------------------------------------------------
# Nella modalita' PC il display non mostra piu' il login di testo ma
# Weston (Wayland, disegno in CPU) con terminali massimizzati, come
# utente (recipes-graphics/pc-grafica). Arriva con
# modalita; nominato anche qui per chiarezza.
IMAGE_INSTALL:append = " pc-grafica"

# reti: la finestra per scegliere la rete WiFi (cerca, password,
# collegamento), da lanciare nella scrivania; solo il binario
# (recipes-networking/reti).
IMAGE_INSTALL:append = " reti"

# foto: le foto, in una finestra della scrivania (icona Foto); le prepara
# sul PC recipes-graphics/foto/files/crea-foto dalla cartella foto/ del
# progetto.
IMAGE_INSTALL:append = " foto"

# ---------------------------------------------------------------------
# LA STAZIONE COME SERVER (dal 2026-10-25)
# ---------------------------------------------------------------------
# servizi: le finestre File server (Samba, senza password),
# Monitor (dispositivi della rete e traffico), Pi-hole e Firewall della
# rete di casa, con lo script che le mette in pratica e il demone del
# monitor (recipes-core/servizi). Porta con se' Samba, Pi-hole
# (recipes-pihole), nftables e vnStat. All'avvio tutto spento: si accende
# dalle finestre.
IMAGE_INSTALL:append = " servizi"

# ---------------------------------------------------------------------
# MODALITA' E MENU ALL'AVVIO
# ---------------------------------------------------------------------
# modalita: un target systemd per modalita' (menu, meteo, giochi,
# pc); la scheda parte con il menu sul display (menu), che aspetta
# senza limite di tempo frecce e Invio. "modalita <nome>" la cambia,
# anche da SSH. Il login sul display c'e' solo nella modalita' PC:
# modalita porta un preset che non abilita getty@tty1 (un rm qui
# non basta: il "preset-all" dell'immagine gira dopo e lo rimetterebbe).
IMAGE_INSTALL:append = " modalita"
# doc-pkgs: installa il -doc di ogni pacchetto, cioe' le pagine di
# manuale ("man ls", "man 3 printf") che un PC Linux ha.
IMAGE_FEATURES:append = " doc-pkgs"

# Italiano: il locale it_IT.UTF-8 e, per complemento, le traduzioni
# (*-locale-it) di ogni pacchetto installato. La lingua predefinita la
# imposta pc-config in /etc/locale.conf.
IMAGE_LINGUAS:append = " it-it"

# ---------------------------------------------------------------------
# GESTORE DI PACCHETTI SULLA SCHEDA (opkg)
# ---------------------------------------------------------------------
# package-management lascia nell'immagine opkg e il suo database, cosi'
# sulla scheda si installa e si aggiorna senza riscrivere la microSD:
#     opkg update && opkg install <pacchetto>
#
# I pacchetti arrivano dal PC di build, che li serve via HTTP
# (build/serve-feed). L'indirizzo si dichiara in conf/personale.conf:
#     HOMETERMINAL_FEED_URI = "http://<ip del PC>:8000"
# e finisce in /etc/opkg/base-feeds.conf, una riga per architettura.
# Vuoto (default): opkg c'e' ma senza feed configurati.
#
# Il feed non e' firmato e viaggia in chiaro: va bene sulla LAN di casa,
# non esposto su internet (PACKAGE_FEED_SIGN, se un giorno servisse).
IMAGE_FEATURES:append = " package-management"
HOMETERMINAL_FEED_URI ??= ""
PACKAGE_FEED_URIS = "${HOMETERMINAL_FEED_URI}"
PACKAGE_FEED_BASE_PATHS = "ipk"

# Niente nome del progetto nei nomi dei file della scheda (dal 2026-11-23): il
# nome di ogni feed (la seconda parola di base-feeds.conf) diventa, dopo
# "opkg update", il nome di un file in /var/lib/opkg/lists/, e quello
# della macchina sarebbe uri-beaglebone_hometerminal-0. Cambia solo il nome:
# l'indirizzo resta .../ipk/beaglebone_hometerminal, la cartella del feed sul PC.
# In IMAGE_PREPROCESS_COMMAND e non in ROOTFS_POSTPROCESS_COMMAND:
# base-feeds.conf lo scrive rootfs.py (_insert_feed_uris) DOPO i comandi
# di post-elaborazione del rootfs, che lo troverebbero ancora vuoto.
feed_senza_nome_progetto () {
    f=${IMAGE_ROOTFS}${sysconfdir}/opkg/base-feeds.conf
    [ -f "$f" ] || return 0
    sed -i -e 's|^\(src/gz uri-[^ ]*\)_hometerminal-\([0-9]* \)|\1-\2|' "$f"
}
IMAGE_PREPROCESS_COMMAND += "feed_senza_nome_progetto; "

# bash come shell di root al posto di /bin/sh (completamento, history,
# alias del profilo).
inherit extrausers
# ${base_bindir}: /usr/bin con usrmerge, quello di /etc/shells (vedi
# utente)
EXTRA_USERS_PARAMS = "usermod -s ${base_bindir}/bash root;"

# ---------------------------------------------------------------------
# UTENTI: utente sul display e via SSH, root solo dalla seriale
# ---------------------------------------------------------------------
# utente (utente) ha password e sudo. root ha la password vuota
# (empty-root-password, in local.conf) ma entra solo dalla seriale:
# /etc/securetty (bbappend di shadow-securetty) toglie il display,
# dropbear -w toglie l'SSH.
#
# Senza questa riga /etc/issue, che compare anche sul display, direbbe
# "Type 'root' to login with superuser privileges (no password will be
# asked)": la aggiunge openembedded-core quando root non ha password.
ROOTFS_POSTPROCESS_COMMAND:remove = "add_empty_root_password_note"

# ---------------------------------------------------------------------
# ACCESSO REMOTO - A SOLA CHIAVE
# ---------------------------------------------------------------------
# dropbear invece di openssh: stessa funzione, una frazione dello spazio
# e della superficie.
#
# L'autenticazione a password e' DISABILITATA (-s nel bbappend di
# dropbear): si entra solo con la chiave che utente installa
# nella home di utente. root non entra via SSH (-w). La password vuota
# di root resta valida sulla SERIALE, dove chi la usa ha gia' la scheda
# in mano, e non vale niente sulla rete.
IMAGE_FEATURES:append = " ssh-server-dropbear"

IMAGE_BOOT_FILES = "	                \
	MLO		                \
	u-boot.img	                \
        boot.scr                        \
        custom.itb                      \
"

# wic.bmap accanto al wic.xz: bmaptool scrive solo i blocchi usati e
# decomprime al volo, invece di riversare sulla microSD anche gli zeri:
#
#     bmaptool copy hometerminal-image-beaglebone-hometerminal.rootfs.wic.xz /dev/sdX
IMAGE_FSTYPES = " wic.xz wic.bmap"
