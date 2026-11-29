# Rootfs growth on first boot. Every tool is named: util-linux is split
# per program and NO_RECOMMENDATIONS drops whatever is not listed.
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

RDEPENDS:${PN} = " \
    util-linux-findmnt \
    util-linux-sfdisk \
    util-linux-partx \
    e2fsprogs-resize2fs \
"
