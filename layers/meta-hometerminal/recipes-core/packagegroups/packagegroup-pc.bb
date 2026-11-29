# PC mode: a classic Linux from the terminal, split by topic (-shell, -file,
# -sviluppo, -rete...). Not allarch: some dependencies are machine-specific.
SUMMARY = "HomeTerminal - modalita' PC: un Linux classico da terminale"
DESCRIPTION = "Gli strumenti che ci si aspetta da un PC Linux usato da \
terminale: shell ed editing (ranger, nvim), processi, memoria, permessi, \
rete, sviluppo C con gcc, gdb e librerie, Python, strumenti per \
l'elettronica e per il collaudo della scheda."

PACKAGE_ARCH = "${TUNE_PKGARCH}"

inherit packagegroup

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

RDEPENDS:${PN}-memoria = " \
    zram \
    util-linux-zramctl \
    util-linux-swaponoff \
    util-linux-mkswap \
    util-linux-lsmem \
    util-linux-fincore \
"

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

RDEPENDS:${PN}-internet = " \
    links \
    irssi \
    weechat \
"

RDEPENDS:${PN}-sviluppo = " \
    packagegroup-core-buildessential \
    packagegroup-core-standalone-sdk-target \
    gdb \
    valgrind \
    cmake \
    git \
    ldd \
"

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

RDEPENDS:${PN}-python = " \
    python3-modules \
    python3-pip \
    python3-requests \
    python3-dev \
"

RDEPENDS:${PN}-elettronica = " \
    picocom \
    tio \
    evtest \
"

RDEPENDS:${PN}-collaudo = " \
    stress-ng \
    memtester \
    smartmontools \
"
