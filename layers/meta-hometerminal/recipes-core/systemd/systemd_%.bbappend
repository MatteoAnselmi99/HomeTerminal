# systemd-timesyncd is shipped but not enabled: enable it, with our servers.
FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
SRC_URI += "file://10-ntp.conf"

SYSTEMD_SERVICE:${PN} += "systemd-timesyncd.service"

do_install:append() {
    install -d ${D}${sysconfdir}/systemd/timesyncd.conf.d
    install -m 0644 ${UNPACKDIR}/10-ntp.conf \
        ${D}${sysconfdir}/systemd/timesyncd.conf.d/10-ntp.conf
}
