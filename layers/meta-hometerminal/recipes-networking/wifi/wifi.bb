# WiFi with the USB dongle: firmware, wpa_supplicant and DHCP, all named
# explicitly (NO_RECOMMENDATIONS).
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

RDEPENDS:${PN} = " \
    systemd-networkd \
    wpa-supplicant \
    wpa-supplicant-cli \
    linux-firmware-mt7601u \
    wireless-regdb-static \
    iw \
"
