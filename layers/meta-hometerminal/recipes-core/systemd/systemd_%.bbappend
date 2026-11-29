FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
SRC_URI += "file://10-ntp.conf"

# systemd-timesyncd e' compreso nel pacchetto systemd ma non e' abilitato:
# il preset di openembedded-core e' "disable *" e nessuna recipe dichiara
# SYSTEMD_SERVICE per quel servizio.
SYSTEMD_SERVICE:${PN} += "systemd-timesyncd.service"

do_install:append() {
    install -d ${D}${sysconfdir}/systemd/timesyncd.conf.d
    install -m 0644 ${UNPACKDIR}/10-ntp.conf \
        ${D}${sysconfdir}/systemd/timesyncd.conf.d/10-ntp.conf
}
