SUMMARY = "HomeTerminal - modalita' PC: un Linux classico da terminale"
DESCRIPTION = "Gli strumenti che ci si aspetta da un PC Linux usato da \
terminale: shell ed editing (ranger, nvim), processi, memoria, permessi, \
rete, sviluppo C con gcc, gdb e librerie, Python, strumenti per \
l'elettronica e per il collaudo della scheda."

# Non allarch (il default dei packagegroup): fra le dipendenze ci sono
# pacchetti -dev di librerie, che debian.bbclass rinomina per
# architettura (zlib-dev -> libz-dev). Un packagegroup allarch che li
# nomina rompe la firma dei task fra macchine diverse.
PACKAGE_ARCH = "${TUNE_PKGARCH}"

inherit packagegroup

# Diviso per argomento: chi in futuro costruisce la modalita' meteo o
# giochi puo' riusare un pezzo (per esempio -rete) senza tirarsi dietro
# il compilatore.
PACKAGES = " \
    ${PN} \
    ${PN}-shell \
    ${PN}-processi \
    ${PN}-memoria \
    ${PN}-permessi \
    ${PN}-dischi \
    ${PN}-rete \
    ${PN}-internet \
    ${PN}-sviluppo \
    ${PN}-librerie \
    ${PN}-python \
    ${PN}-elettronica \
    ${PN}-collaudo \
"

RDEPENDS:${PN} = " \
    ${PN}-shell \
    ${PN}-processi \
    ${PN}-memoria \
    ${PN}-permessi \
    ${PN}-dischi \
    ${PN}-rete \
    ${PN}-internet \
    ${PN}-sviluppo \
    ${PN}-librerie \
    ${PN}-python \
    ${PN}-elettronica \
    ${PN}-collaudo \
"

# ATTENZIONE: l'immagine ha NO_RECOMMENDATIONS = "1". Molti pacchetti
# "ombrello" di openembedded-core portano dentro i propri pezzi con
# RRECOMMENDS, e li' quei pezzi spariscono senza errori. Il caso
# peggiore e' util-linux: ogni programma e' un pacchetto a se'
# (util-linux-lsblk, util-linux-dmesg...) e il pacchetto util-linux li
# "raccomanda" soltanto. Per questo qui i programmi sono elencati uno a
# uno.

# ---------------------------------------------------------------------
# Shell, file, editing
# ---------------------------------------------------------------------
# Le versioni GNU complete al posto degli applet di busybox (coreutils,
# grep, sed, find...): busybox resta installato, update-alternatives da'
# la precedenza a queste.
#
# mc: Midnight Commander, l'alternativa a ranger a due pannelli. pv:
# avanzamento nelle pipe ("pv file.img | dd ..."). inotify-tools:
# inotifywait, per reagire a file che cambiano. dialog: menu e finestre
# testuali negli script di shell.
RDEPENDS:${PN}-shell = " \
    pc-config \
    bash \
    bash-completion \
    coreutils \
    findutils \
    grep \
    sed \
    gawk \
    diffutils \
    patch \
    which \
    file \
    less \
    tree \
    ncdu \
    tmux \
    neovim \
    ranger \
    nano \
    mc \
    man-db \
    man-pages \
    bc \
    jq \
    tar \
    gzip \
    bzip2 \
    xz \
    zstd \
    zip \
    unzip \
    rsync \
    pv \
    inotify-tools \
    dialog \
    figlet \
    ncurses-tools \
    ncurses-terminfo \
    ncurses-terminfo-base \
    tzdata \
    util-linux-cal \
    util-linux-column \
    util-linux-hexdump \
    util-linux-look \
    util-linux-more \
    util-linux-rename \
    util-linux-rev \
    util-linux-script \
    util-linux-setterm \
    util-linux-uuidgen \
    util-linux-whereis \
    util-linux-getopt \
    util-linux-flock \
    util-linux-logger \
    util-linux-mcookie \
    util-linux-namei \
"

# ---------------------------------------------------------------------
# Processi
# ---------------------------------------------------------------------
# ps, top, pgrep/pkill, uptime, watch, pmap (procps); killall, pstree,
# fuser (psmisc); iostat, mpstat, pidstat (sysstat); nice/renice,
# taskset, chrt, ionice per priorita' e affinita'. btop accanto a htop;
# iotop per l'I/O per processo (il kernel ha TASK_IO_ACCOUNTING e
# TASK_DELAY_ACCT).
#
# cronie e at: il cron classico e i lavori una tantum ("at 18:00").
# Fanno lo stesso mestiere dei timer di systemd, ma sono quello che si
# aspetta chi arriva da un PC Linux. Entrambi partono all'avvio (crond,
# atd).
RDEPENDS:${PN}-processi = " \
    procps \
    psmisc \
    htop \
    btop \
    iotop \
    cronie \
    at \
    lsof \
    strace \
    sysstat \
    time \
    util-linux-kill \
    util-linux-renice \
    util-linux-taskset \
    util-linux-chrt \
    util-linux-ionice \
    util-linux-prlimit \
    util-linux-setsid \
    util-linux-nsenter \
    util-linux-unshare \
    util-linux-lsns \
    util-linux-lslocks \
    util-linux-lsipc \
    util-linux-ipcs \
    util-linux-ipcrm \
    util-linux-lsirq \
    util-linux-irqtop \
    util-linux-lscpu \
    util-linux-dmesg \
"

# ---------------------------------------------------------------------
# Memoria
# ---------------------------------------------------------------------
# free, vmstat, slabtop vengono da procps (sopra). zram crea all'avvio
# uno swap compresso in RAM (/dev/zram0, lz4, quanto la RAM fisica, ma
# occupa solo quello che usa): con 512 MB e gcc sulla scheda e' la
# differenza fra una compilazione lenta e l'OOM killer.
RDEPENDS:${PN}-memoria = " \
    zram \
    util-linux-zramctl \
    util-linux-swaponoff \
    util-linux-mkswap \
    util-linux-lsmem \
    util-linux-fincore \
"

# ---------------------------------------------------------------------
# Utenti e permessi
# ---------------------------------------------------------------------
# chmod/chown/chgrp/umask stanno in coreutils e nella shell. Qui:
# utenti e gruppi (useradd, passwd, chage: shadow), sudo, ACL
# (getfacl/setfacl), attributi estesi (getfattr/setfattr), capability
# (getcap/setcap).
RDEPENDS:${PN}-permessi = " \
    shadow \
    sudo \
    acl \
    attr \
    libcap-bin \
    util-linux-lslogins \
    util-linux-setpriv \
    util-linux-last \
"

# ---------------------------------------------------------------------
# Dischi e filesystem
# ---------------------------------------------------------------------
RDEPENDS:${PN}-dischi = " \
    e2fsprogs \
    e2fsprogs-resize2fs \
    e2fsprogs-tune2fs \
    dosfstools \
    parted \
    util-linux-lsblk \
    util-linux-findmnt \
    util-linux-blkid \
    util-linux-fdisk \
    util-linux-sfdisk \
    util-linux-cfdisk \
    util-linux-wipefs \
    util-linux-losetup \
    util-linux-mountpoint \
    util-linux-fstrim \
    util-linux-fallocate \
    util-linux-blockdev \
    util-linux-partx \
    util-linux-eject \
    usbutils \
"

# ---------------------------------------------------------------------
# Rete
# ---------------------------------------------------------------------
# ip/ss/bridge (iproute2); ping, tracepath, arping (iputils); i
# classici ifconfig/netstat/route (net-tools); dig, host, nslookup
# (bind-utils); ca-certificates, senza il quale curl e wget rifiutano
# ogni HTTPS (le API meteo, per esempio). sftp-server permette scp/sftp
# moderni verso dropbear.
#
# Traffico: iftop (per connessione), bmon (per interfaccia), vnstat
# (storico giornaliero/mensile; il demone vnstatd parte all'avvio e
# conserva i conteggi in /var/lib/vnstat). nmap per esplorare la LAN.
# wireguard-tools (wg, wg-quick) per raggiungere la scheda da fuori
# casa: il modulo wireguard c'e' fra i kernel-modules dell'immagine.
# mosquitto-clients (mosquitto_pub/_sub) per parlare con i broker MQTT
# di altri dispositivi della casa; solo i client, non il broker.
RDEPENDS:${PN}-rete = " \
    iproute2-ip \
    iproute2-ss \
    iproute2-bridge \
    iputils \
    net-tools \
    ethtool \
    bind-utils \
    traceroute \
    mtr \
    tcpdump \
    nftables \
    curl \
    wget \
    ca-certificates \
    netcat-openbsd \
    socat \
    iperf3 \
    openssh-sftp-server \
    iftop \
    bmon \
    vnstat \
    nmap \
    wireguard-tools \
    mosquitto-clients \
"

# ---------------------------------------------------------------------
# Internet da terminale
# ---------------------------------------------------------------------
# links: browser testuale. irssi e weechat: client IRC (weechat anche
# con i plugin in Python).
RDEPENDS:${PN}-internet = " \
    links \
    irssi \
    weechat \
"

# ---------------------------------------------------------------------
# Sviluppo C/C++
# ---------------------------------------------------------------------
# buildessential: gcc, g++, binutils, make, autotools, pkgconfig.
# standalone-sdk-target: header e librerie di glibc, libgcc,
# libstdc++, libatomic (senza, gcc c'e' ma non trova stdio.h).
# man-pages (in -shell) porta le sezioni 2 e 3: "man 3 printf".
RDEPENDS:${PN}-sviluppo = " \
    packagegroup-core-buildessential \
    packagegroup-core-standalone-sdk-target \
    gdb \
    valgrind \
    cmake \
    git \
    ldd \
"

# ---------------------------------------------------------------------
# Librerie C (header + libreria)
# ---------------------------------------------------------------------
# Le piu' usate in pratica, piu' quelle che servono a questa scheda:
# libgpiod e i2c-tools per GPIO e I2C della BeagleBone, curl + json-c /
# cJSON per parlare con le API web, LVGL con libdrm e libevdev per
# disegnare sul display e leggere la tastiera dai propri programmi in C.
# (I programmi della stazione dal 2026-10-24 sono in Qt6, i giochi in C
# su DRM: LVGL resta solo come libreria per chi programma sulla scheda.)
RDEPENDS:${PN}-librerie = " \
    zlib-dev \
    bzip2-dev \
    xz-dev \
    zstd-dev \
    openssl-dev \
    curl-dev \
    ncurses-dev \
    readline-dev \
    sqlite3 \
    libsqlite3-dev \
    json-c-dev \
    cjson-dev \
    libyaml-dev \
    libxml2-dev \
    expat-dev \
    libpcre2-dev \
    libffi-dev \
    gmp-dev \
    libevent-dev \
    libuv-dev \
    libusb1-dev \
    libgpiod-dev \
    libgpiod-tools \
    i2c-tools \
    i2c-tools-dev \
    libcap-dev \
    util-linux-libuuid-dev \
    systemd-dev \
    alsa-lib-dev \
    lvgl-dev \
    libdrm-dev \
    libevdev-dev \
"

# ---------------------------------------------------------------------
# Python
# ---------------------------------------------------------------------
# La libreria standard completa (python3-modules: ranger da solo ne
# porta una parte), pip, requests per le API web e gli header
# (python3-dev) con cui pip compila i pacchetti che hanno estensioni in
# C, usando il gcc della scheda. Serve per gli script e per prototipare
# la stazione meteo prima di scriverla in C.
# tkinter resta vuoto: python3 e' costruito senza Tk, niente grafica.
RDEPENDS:${PN}-python = " \
    python3-modules \
    python3-pip \
    python3-requests \
    python3-dev \
"

# ---------------------------------------------------------------------
# Elettronica
# ---------------------------------------------------------------------
# picocom e tio: terminali seriali, per parlare con un ESP32 o con un
# adattatore USB-seriale (i driver CP210x, CH341, FTDI e ACM sono fra i
# kernel-modules). evtest: mostra gli eventi di tastiere, joystick e
# touch, utile per la futura stazione giochi. GPIO e I2C (libgpiod-tools,
# i2c-tools) stanno in -librerie insieme ai loro header.
RDEPENDS:${PN}-elettronica = " \
    picocom \
    tio \
    evtest \
"

# ---------------------------------------------------------------------
# Collaudo della scheda
# ---------------------------------------------------------------------
# stress-ng: carico su CPU, memoria, I/O (anche per vedere come si
# comporta lo swap zram e quanto scalda la scheda). memtester: verifica
# della RAM. smartmontools: salute dei dischi USB (smartd resta spento,
# si usa smartctl a mano).
#
# Manca sysbench, anche se meta-oe lo ha: dipende da LuaJIT, che su
# questo host non si costruisce (stesso motivo per cui neovim usa PUC
# Lua, vedi la sua recipe).
RDEPENDS:${PN}-collaudo = " \
    stress-ng \
    memtester \
    smartmontools \
"
