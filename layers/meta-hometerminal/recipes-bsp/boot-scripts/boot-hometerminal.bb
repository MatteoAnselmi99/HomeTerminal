SUMMARY = "HomeTerminal - boot via FIT image (.itb) firmato per BeagleBone Black"
DESCRIPTION = "Compila boot-entry.cmd in boot.scr (formato legacy, \
auto-sorgentato da U-Boot) e assembla custom.itb (FIT image firmato) \
che comprende kernel zImage, il device tree della scheda \
(HOMETERMINAL_DTB_NAME) e lo script boot.cmd (script-1). Deploya entrambi via \
IMAGE_BOOT_FILES."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

# mkimage serve sia per il legacy boot.scr (-T script) sia per il
# FIT image (-f hometerminal.its): u-boot-mkimage-native basta per entrambi.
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

# Solo file locali, scompattati direttamente in UNPACKDIR: senza questa
# riga bitbake avvisa che ${UNPACKDIR}/${BP} non esiste.
S = "${UNPACKDIR}"

HOMETERMINAL_FIT_SIGN_KEYDIR ?= ""

# Senza questa riga nell'hash del task entrerebbe il percorso della
# chiave, non il contenuto: cambiandola, custom.itb verrebbe ripreso da
# sstate firmato con quella vecchia (e U-Boot, che ha la stessa riga,
# lo rifiuterebbe). Il .crt cambia insieme al .key.
do_compile[file-checksums] += "${HOMETERMINAL_FIT_SIGN_KEYDIR}/hometerminal-fit-key.crt:True"

# Nome del file dtb cosi' come deployato dalla recipe del kernel in
# ${DEPLOY_DIR_IMAGE}: esistono 3 varianti (con hash+timestamp, con
# suffisso macchina, e il simlink "pulito", per esempio
# am335x-boneblack-revd.dtb) - si usa quest'ultimo perche' e' il nome
# stabile che non cambia ad ogni build.
#
# Il valore vero sta nella configurazione della macchina
# (beaglebone-hometerminal.conf), dove e' spiegato quale dtb va con quale
# revisione della scheda. Questo e' solo il ripiego.
HOMETERMINAL_DTB_NAME ?= "am335x-boneblack-revd.dtb"

# Serve il do_deploy del kernel gia' completato, per poter copiare
# zImage e il dtb da DEPLOY_DIR_IMAGE prima di assemblare il FIT.
do_compile[depends] += "virtual/kernel:do_deploy"

do_compile() {

    # ---- boot.scr (entry point minimale, legacy script) ----
    uboot-mkimage \
        -A arm \
        -T script \
        -C none \
        -n "HomeTerminal boot entry" \
        -d ${WORKDIR}/sources/boot-entry.cmd ${B}/boot.scr

    # ---- custom.itb (FIT image: kernel + dtb + script-1) ----
    # mkimage risolve i path /incbin/() nel .its relativi alla
    # working directory: prepariamo una cartella con tutti i file
    # richiesti fianco a fianco.
    install -d ${B}/fit

    cp ${DEPLOY_DIR_IMAGE}/zImage ${B}/fit/zImage
    # Dentro la cartella di lavoro il dtb si chiama sempre board.dtb:
    # hometerminal.its lo include con quel nome fisso, qualunque sia la scheda.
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
