# U-Boot: FIT signature check, boot splash on the Rev D HDMI, Ctrl+C boot
# menu, MLO that loads U-Boot from the microSD first.
FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

inherit uboot-config
inherit uboot-sign

SRC_URI += "                        \
    file://enable-bootscr.cfg       \
    file://enable-fit-verify.cfg    \
    file://hometerminal-menu-avvio.cfg    \
"

UBOOT_KCONFIG_FRAGMENTS += "        \
    enable-bootscr.cfg              \
    enable-fit-verify.cfg           \
    hometerminal-menu-avvio.cfg           \
"

UBOOT_SIGN_ENABLE = "1"
UBOOT_SIGN_KEYDIR ?= "${HOMETERMINAL_FIT_SIGN_KEYDIR}"
UBOOT_SIGN_KEYNAME = "hometerminal-fit-key"

do_configure[file-checksums] += "${UBOOT_SIGN_KEYDIR}/${UBOOT_SIGN_KEYNAME}.crt:True"

# uboot-sign puts the key only in u-boot.dtb, but u-boot.img carries other
# device trees: the key becomes a .dtsi included in all of them.
hometerminal_chiave_dtsi() {
    if [ ! -f "${UBOOT_SIGN_KEYDIR}/${UBOOT_SIGN_KEYNAME}.crt" ]; then
        bbfatal "manca ${UBOOT_SIGN_KEYDIR}/${UBOOT_SIGN_KEYNAME}.crt (HOMETERMINAL_FIT_SIGN_KEYDIR in local.conf)"
    fi
    rm -rf ${WORKDIR}/hometerminal-chiave
    mkdir -p ${WORKDIR}/hometerminal-chiave

    printf '/dts-v1/;\n/ {\n};\n' | \
        dtc -I dts -O dtb -o ${WORKDIR}/hometerminal-chiave/chiave.dtb -
    ${UBOOT_MKIMAGE_SIGN} \
        -f auto-conf \
        -k "${UBOOT_SIGN_KEYDIR}" \
        -g "${UBOOT_SIGN_KEYNAME}" \
        -o "${FIT_HASH_ALG},${FIT_SIGN_ALG}" \
        -K ${WORKDIR}/hometerminal-chiave/chiave.dtb \
        -d /dev/null \
        -r ${WORKDIR}/hometerminal-chiave/vuoto.itb

    richiesta=$(fdtget ${WORKDIR}/hometerminal-chiave/chiave.dtb \
        /signature/key-${UBOOT_SIGN_KEYNAME} required)
    if [ "$richiesta" != "conf" ]; then
        bbfatal "chiave ${UBOOT_SIGN_KEYNAME} senza required = conf"
    fi

    dtc -I dtb -O dts -o ${WORKDIR}/hometerminal-chiave/chiave.dts \
        ${WORKDIR}/hometerminal-chiave/chiave.dtb
    sed '/^\/dts-v1\/;/d' ${WORKDIR}/hometerminal-chiave/chiave.dts \
        > ${S}/arch/arm/dts/hometerminal-fit-key.dtsi
    grep -q "key-${UBOOT_SIGN_KEYNAME}" ${S}/arch/arm/dts/hometerminal-fit-key.dtsi || \
        bbfatal "hometerminal-fit-key.dtsi senza la chiave ${UBOOT_SIGN_KEYNAME}"
}

SRC_URI += " \
    file://0001-board-ti-am335x-HomeTerminal-boot-splash-on-the-Rev-D-HDMI.patch \
    file://hometerminal_splash.rgb565.gz;unpack=0 \
"

SRC_URI += " \
    file://0002-cmd-bootmenu-HomeTerminal-title-exit-entry-and-help-in-Italian.patch \
    file://am335x.env \
"

SRC_URI += " \
    file://0003-board-ti-am335x-SPL-loads-U-Boot-from-the-microSD-first.patch \
    file://microsd-prima.cfg \
"
UBOOT_KCONFIG_FRAGMENTS += "microsd-prima.cfg"

# Splash image and menu environment go into board/ti/am335x.
do_configure:prepend() {
    install -m 0644 ${UNPACKDIR}/hometerminal_splash.rgb565.gz ${S}/board/ti/am335x/
    install -m 0644 ${UNPACKDIR}/am335x.env ${S}/board/ti/am335x/
    hometerminal_chiave_dtsi
}
