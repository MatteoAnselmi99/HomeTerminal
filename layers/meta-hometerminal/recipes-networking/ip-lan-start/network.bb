# Static eth0 for systemd-networkd: 192.168.1.50/24 via 192.168.1.1 by
# default, overridable in conf/personale.conf.
SUMMARY = "Configurazione di rete HomeTerminal: porta Ethernet verso il router"
DESCRIPTION = "Installa il file .network letto da systemd-networkd per \
la porta Ethernet della scheda. Gli indirizzi sono sovrascrivibili da \
build/conf/local.conf senza modificare il layer."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

inherit allarch

SRC_URI = "file://10-lan.network"

S = "${UNPACKDIR}"

HOMETERMINAL_LAN_ADDRESS ?= "192.168.1.50/24"
HOMETERMINAL_LAN_GATEWAY ?= "192.168.1.1"

HOMETERMINAL_LAN_DNS ?= "${HOMETERMINAL_LAN_GATEWAY}"

do_install() {
    install -d ${D}${sysconfdir}/systemd/network
    install -m 0644 ${UNPACKDIR}/10-lan.network \
        ${D}${sysconfdir}/systemd/network/10-lan.network

    sed -i -e 's|@LAN_ADDRESS@|${HOMETERMINAL_LAN_ADDRESS}|' \
           -e 's|@LAN_GATEWAY@|${HOMETERMINAL_LAN_GATEWAY}|' \
           -e 's|@LAN_DNS@|${HOMETERMINAL_LAN_DNS}|' \
           ${D}${sysconfdir}/systemd/network/10-lan.network
}

FILES:${PN} = "${sysconfdir}/systemd/network"

RDEPENDS:${PN} = "systemd-networkd"
