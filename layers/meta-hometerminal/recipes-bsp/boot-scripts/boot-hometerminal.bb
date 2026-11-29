# Builds boot.scr (unsigned entry script) and custom.itb: the FIT image with
# kernel, board device tree and boot script, signed with hometerminal-fit-key.
SUMMARY = "HomeTerminal - boot via FIT image (.itb) firmato per BeagleBone Black"
DESCRIPTION = "Compila boot-entry.cmd in boot.scr (formato legacy, \
auto-sorgentato da U-Boot) e assembla custom.itb (FIT image firmato) \
che comprende kernel zImage, il device tree della scheda \
(HOMETERMINAL_DTB_NAME) e lo script boot.cmd (script-1). Deploya entrambi via \
IMAGE_BOOT_FILES."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

DEPENDS = "\
    u-boot-mkimage-native       \
    virtual/kernel              \
"

FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
SRC_URI = " \
    file://boot-entry.cmd       \
    file://boot.cmd             \
    file://hometerminal.its           \
"

inherit deploy

S = "${UNPACKDIR}"

HOMETERMINAL_FIT_SIGN_KEYDIR ?= ""

# The certificate is a task input: a new key rebuilds the FIT.
do_compile[file-checksums] += "${HOMETERMINAL_FIT_SIGN_KEYDIR}/hometerminal-fit-key.crt:True"

HOMETERMINAL_DTB_NAME ?= "am335x-boneblack-revd.dtb"

do_compile[depends] += "virtual/kernel:do_deploy"

do_compile() {

    uboot-mkimage \
        -A arm \
        -T script \
        -C none \
        -n "HomeTerminal boot entry" \
        -d ${WORKDIR}/sources/boot-entry.cmd ${B}/boot.scr

    install -d ${B}/fit

    cp ${DEPLOY_DIR_IMAGE}/zImage ${B}/fit/zImage
    cp ${DEPLOY_DIR_IMAGE}/${HOMETERMINAL_DTB_NAME} ${B}/fit/board.dtb
    cp ${WORKDIR}/sources/boot.cmd ${B}/fit/boot.cmd
    cp ${WORKDIR}/sources/hometerminal.its ${B}/fit/hometerminal.its

    uboot-mkimage -k "${HOMETERMINAL_FIT_SIGN_KEYDIR}" -f ${B}/fit/hometerminal.its ${B}/fit/custom.itb
}

do_install() {
    :
}

do_deploy() {
    install -d ${DEPLOYDIR}
    install -m 0644 ${B}/boot.scr ${DEPLOYDIR}/boot.scr
    install -m 0644 ${B}/fit/custom.itb ${DEPLOYDIR}/custom.itb
}
addtask deploy after do_compile before do_build
