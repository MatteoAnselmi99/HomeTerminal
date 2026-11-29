# HomeTerminal image: signed FIT boot, kernel, rootfs with the four modes
# (menu, meteo, giochi, pc) and the home server.
SUMMARY = "BeagleBone Black - progetto HomeTerminal"
DESCRIPTION = "Immagine per BBB 32 bit: boot da FIT firmato, kernel, \
rootfs, rete statica, SSH a sola chiave (utente utente), NTP, e la modalita' PC (Linux \
classico da terminale con ranger, nvim, gcc)."
LICENSE = "MIT"

inherit core-image

KERNEL_IMAGETYPE = "zImage"

WKS_SEARCH_PATH = "${THISDIR}/wks"
WKS_FILE = "hometerminal.wks"

# No recommendations: every package must be named (util-linux programs,
# modules, firmware); what is missing gives no error and shows up on the board.
NO_RECOMMENDATIONS = "1"

IMAGE_INSTALL:remove = "bluez5 ofono neard avahi-daemon rpcbind"

create_hometerminal_motd () {
    echo "" > ${IMAGE_ROOTFS}/etc/motd
}
ROOTFS_POSTPROCESS_COMMAND += "create_hometerminal_motd; "

EXTRA_IMAGEDEPENDS += "boot-hometerminal"
do_image_wic[depends] += "boot-hometerminal:do_deploy"

IMAGE_INSTALL:append = " \
    systemd-networkd \
    network \
    utente \
    grow-rootfs \
    wifi \
"

IMAGE_INSTALL:append = " \
    packagegroup-pc \
    kernel-modules \
"

IMAGE_INSTALL:append = " splash"

IMAGE_INSTALL:append = " meteo"

IMAGE_INSTALL:append = " giochi"

IMAGE_INSTALL:append = " pc-grafica"

IMAGE_INSTALL:append = " reti"

IMAGE_INSTALL:append = " foto"

IMAGE_INSTALL:append = " servizi"

IMAGE_INSTALL:append = " modalita"
IMAGE_FEATURES:append = " doc-pkgs"

IMAGE_LINGUAS:append = " it-it"

IMAGE_FEATURES:append = " package-management"
HOMETERMINAL_FEED_URI ??= ""
PACKAGE_FEED_URIS = "${HOMETERMINAL_FEED_URI}"
PACKAGE_FEED_BASE_PATHS = "ipk"

# opkg feed names become file names on the board: drop the project name.
# IMAGE_PREPROCESS, because base-feeds.conf is written after ROOTFS_POSTPROCESS.
feed_senza_nome_progetto () {
    f=${IMAGE_ROOTFS}${sysconfdir}/opkg/base-feeds.conf
    [ -f "$f" ] || return 0
    sed -i -e 's|^\(src/gz uri-[^ ]*\)_hometerminal-\([0-9]* \)|\1-\2|' "$f"
}
IMAGE_PREPROCESS_COMMAND += "feed_senza_nome_progetto; "

inherit extrausers
EXTRA_USERS_PARAMS = "usermod -s ${base_bindir}/bash root;"

ROOTFS_POSTPROCESS_COMMAND:remove = "add_empty_root_password_note"

IMAGE_FEATURES:append = " ssh-server-dropbear"

IMAGE_BOOT_FILES = "	                \
	MLO		                \
	u-boot.img	                \
        boot.scr                        \
        custom.itb                      \
"

IMAGE_FSTYPES = " wic.xz wic.bmap"
