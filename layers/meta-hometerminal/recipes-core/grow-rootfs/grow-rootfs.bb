SUMMARY = "HomeTerminal - allarga il rootfs a tutta la memoria al primo avvio"
DESCRIPTION = "Il .wic ha un rootfs grande quanto il suo contenuto. Al \
primo avvio questo servizio porta la partizione e il suo ext4 fino alla \
fine della microSD o della eMMC su cui e' stato scritto."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

inherit allarch systemd

SRC_URI = " \
    file://grow-rootfs \
    file://grow-rootfs.service \
"

S = "${UNPACKDIR}"

do_install () {
    install -d ${D}${libexecdir}
    install -m 0755 ${UNPACKDIR}/grow-rootfs ${D}${libexecdir}/grow-rootfs

    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${UNPACKDIR}/grow-rootfs.service ${D}${systemd_system_unitdir}/
    sed -i -e 's|@LIBEXECDIR@|${libexecdir}|' \
        ${D}${systemd_system_unitdir}/grow-rootfs.service
}

SYSTEMD_SERVICE:${PN} = "grow-rootfs.service"

FILES:${PN} = "${libexecdir}/grow-rootfs ${systemd_system_unitdir}"

# Ogni programma usato dallo script, nominato: util-linux e' diviso in
# un pacchetto per programma, e NO_RECOMMENDATIONS nell'immagine non ne
# porta nessuno da solo. Se ne mancasse uno lo script fallirebbe sulla
# scheda, al primo avvio, senza che la build se ne accorga.
RDEPENDS:${PN} = " \
    util-linux-findmnt \
    util-linux-sfdisk \
    util-linux-partx \
    e2fsprogs-resize2fs \
"
