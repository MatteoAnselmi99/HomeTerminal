# SSH with keys only and no root login (dropbear.default).
FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
SRC_URI += "file://dropbear.default"

do_install:append() {
    install -m 0644 ${UNPACKDIR}/dropbear.default ${D}${sysconfdir}/default/dropbear
}
