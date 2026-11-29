SUMMARY = "BeagleBone Black - progetto HomeTerminal: microSD che scrive hometerminal-image nella eMMC"
DESCRIPTION = "Avvia come hometerminal-image (U-Boot, FIT firmato, kernel), poi \
scrive nella eMMC l'immagine hometerminal-image che porta nel rootfs (.wic.xz e \
.wic.bmap) con bmaptool: avanzamento sulla console del display, i quattro \
LED utente a onda mentre scrive, a fine lavoro la scheda si spegne."
LICENSE = "MIT"

inherit core-image

# La stessa microSD di hometerminal-image: MLO e u-boot.img grezzi, FAT di boot
# con boot.scr e custom.itb firmato, rootfs ext4 in p2. boot.cmd (dentro
# il FIT) sceglie root=/dev/mmcblk<n>p2 del disco da cui parte, quindi
# va bene anche qui. Kernel e device tree sono quelli del FIT: nel rootfs
# non servono.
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

# Il minimo per partire e scrivere, tutto esplicito come in hometerminal-image.
# Niente rete, niente SSH, niente grow-rootfs (la microSD del
# flasher non va allargata). La seriale resta, con root senza password
# come in hometerminal-image (EXTRA_IMAGE_FEATURES di local.conf).
NO_RECOMMENDATIONS = "1"
IMAGE_LINGUAS = ""
IMAGE_INSTALL = " \
    packagegroup-core-boot \
    scrivi-emmc \
"

ROOTFS_POSTPROCESS_COMMAND:remove = "add_empty_root_password_note"

# ---------------------------------------------------------------------
# L'IMMAGINE DA SCRIVERE, NEL ROOTFS
# ---------------------------------------------------------------------
# .wic.xz e .wic.bmap di hometerminal-image (HOMETERMINAL_FLASHER_IMMAGINE) dal
# DEPLOY_DIR_IMAGE, sotto /usr/share/flasher con nomi fissi; in
# "nome" il file vero, con la data, che lo schermo mostra. La dipendenza
# su do_image_complete fa costruire prima hometerminal-image, e un
# hometerminal-image nuovo rifa' anche questo rootfs.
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
