# Flasher microSD: boots like hometerminal-image, then writes it into the
# eMMC. It carries that image's .wic.xz, so a new image rebuilds the flasher.
SUMMARY = "BeagleBone Black - progetto HomeTerminal: microSD che scrive hometerminal-image nella eMMC"
DESCRIPTION = "Avvia come hometerminal-image (U-Boot, FIT firmato, kernel), poi \
scrive nella eMMC l'immagine hometerminal-image che porta nel rootfs (.wic.xz e \
.wic.bmap) con bmaptool: avanzamento sulla console del display, i quattro \
LED utente a onda mentre scrive, a fine lavoro la scheda si spegne."
LICENSE = "MIT"

inherit core-image

WKS_SEARCH_PATH = "${THISDIR}/wks"
WKS_FILE = "hometerminal.wks"
IMAGE_FSTYPES = "wic.xz wic.bmap"
IMAGE_BOOT_FILES = " \
    MLO \
    u-boot.img \
    boot.scr \
    custom.itb \
"
EXTRA_IMAGEDEPENDS += "boot-hometerminal"
do_image_wic[depends] += "boot-hometerminal:do_deploy"

NO_RECOMMENDATIONS = "1"
IMAGE_LINGUAS = ""
IMAGE_INSTALL = " \
    packagegroup-core-boot \
    scrivi-emmc \
"

ROOTFS_POSTPROCESS_COMMAND:remove = "add_empty_root_password_note"

HOMETERMINAL_FLASHER_IMMAGINE ?= "hometerminal-image"
do_rootfs[depends] += "${HOMETERMINAL_FLASHER_IMMAGINE}:do_image_complete"

hometerminal_flasher_immagine () {
    base=${DEPLOY_DIR_IMAGE}/${HOMETERMINAL_FLASHER_IMMAGINE}-${MACHINE}.rootfs.wic
    [ -e "$base.xz" ] || bbfatal "manca $base.xz"
    [ -e "$base.bmap" ] || bbfatal "manca $base.bmap"
    install -d ${IMAGE_ROOTFS}${datadir}/flasher
    install -m 0644 "$base.xz" ${IMAGE_ROOTFS}${datadir}/flasher/image.wic.xz
    install -m 0644 "$base.bmap" ${IMAGE_ROOTFS}${datadir}/flasher/image.wic.bmap
    basename $(readlink -f "$base.xz") > ${IMAGE_ROOTFS}${datadir}/flasher/nome
}
ROOTFS_POSTPROCESS_COMMAND += "hometerminal_flasher_immagine; "
