SUMMARY = "HomeTerminal - WiFi con chiavetta USB MT7601U, in DHCP"
DESCRIPTION = "File di rete per wlan0 (DHCP), wait-online che si \
accontenta di una sola interfaccia, e tutto cio' che serve alla \
chiavetta: supplicant, firmware, database regolatorio, iw."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

inherit allarch

SRC_URI = " \
    file://20-wifi.network \
    file://10-hometerminal-wait-online-any.conf \
"

S = "${UNPACKDIR}"

do_install () {
    install -d ${D}${sysconfdir}/systemd/network
    install -m 0644 ${UNPACKDIR}/20-wifi.network \
        ${D}${sysconfdir}/systemd/network/20-wifi.network

    install -d ${D}${sysconfdir}/systemd/system/systemd-networkd-wait-online.service.d
    install -m 0644 ${UNPACKDIR}/10-hometerminal-wait-online-any.conf \
        ${D}${sysconfdir}/systemd/system/systemd-networkd-wait-online.service.d/10-any.conf
    sed -i -e 's|@WAIT_ONLINE@|${nonarch_libdir}/systemd/systemd-networkd-wait-online|' \
        ${D}${sysconfdir}/systemd/system/systemd-networkd-wait-online.service.d/10-any.conf
}

FILES:${PN} = " \
    ${sysconfdir}/systemd/network \
    ${sysconfdir}/systemd/system/systemd-networkd-wait-online.service.d \
"

# Tutto esplicito (NO_RECOMMENDATIONS nell'immagine):
#   wpa-supplicant          associa wlan0 alla rete (config e avvio
#                           nel suo bbappend, da crypto/wifi)
#   wpa-supplicant-cli      wpa_cli: "wpa_cli -i wlan0 status", scan
#   linux-firmware-mt7601u  il firmware che il driver mt7601u carica
#                           all'inserimento; senza, la chiavetta non
#                           crea nemmeno wlan0
#   wireless-regdb-static   regulatory.db firmato: il kernel lo vuole
#                           firmato (CFG80211_REQUIRE_SIGNED_REGDB) e
#                           senza resta sulle regole "mondiali", senza i
#                           canali 12 e 13
#   iw                      diagnostica: "iw dev", "iw wlan0 link"
#   systemd-networkd        legge il file .network
# Il driver (mt7601u.ko, cfg80211, mac80211) e' fra i kernel-modules
# installati dall'immagine.
RDEPENDS:${PN} = " \
    systemd-networkd \
    wpa-supplicant \
    wpa-supplicant-cli \
    linux-firmware-mt7601u \
    wireless-regdb-static \
    iw \
"
