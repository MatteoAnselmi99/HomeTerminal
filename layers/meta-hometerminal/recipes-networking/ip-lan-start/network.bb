SUMMARY = "Configurazione di rete HomeTerminal: porta Ethernet verso il router"
DESCRIPTION = "Installa il file .network letto da systemd-networkd per \
la porta Ethernet della scheda. Gli indirizzi sono sovrascrivibili da \
build/conf/local.conf senza modificare il layer."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

inherit allarch

SRC_URI = "file://10-lan.network"

S = "${UNPACKDIR}"

# Parametri di rete. Sovrascrivibili in build/conf/personale.conf:
#   HOMETERMINAL_LAN_ADDRESS = "10.0.0.50/24"
HOMETERMINAL_LAN_ADDRESS ?= "192.168.1.50/24"
HOMETERMINAL_LAN_GATEWAY ?= "192.168.1.1"

# Server DNS, separati da spazi. Di default il router, come fa il DHCP
# di casa. Senza nessun DNS la risoluzione dei nomi non funziona:
# /etc/resolv.conf punta al file di systemd-resolved, che elenca solo i
# server dichiarati qui (non quelli di fallback compilati in systemd).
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

# Il file di configurazione senza il demone che lo legge non serve a
# nulla: la dipendenza e' esplicita perche' NO_RECOMMENDATIONS = "1"
# nell'immagine elimina i RRECOMMENDS.
RDEPENDS:${PN} = "systemd-networkd"
