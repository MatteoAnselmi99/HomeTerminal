# wpa_supplicant for the USB WiFi dongle (MT7601U) on wlan0. Its config
# (derived PSK) comes from crypto/wifi, outside git; the build stops without it.
HOMETERMINAL_WIFIDIR ?= ""

do_install[file-checksums] += "${HOMETERMINAL_WIFIDIR}/wpa_supplicant-wlan0.conf:True"

# Started by the wlan0 device, not by multi-user.target: no 90 s wait
# without the dongle, and hot-plugging works. Control socket for group netdev.
do_install:append() {
    install -d ${D}${sysconfdir}/wpa_supplicant
    install -m 0600 ${HOMETERMINAL_WIFIDIR}/wpa_supplicant-wlan0.conf \
        ${D}${sysconfdir}/wpa_supplicant/wpa_supplicant-wlan0.conf

    install -d ${D}${sysconfdir}/systemd/system/sys-subsystem-net-devices-wlan0.device.wants
    ln -sf ${systemd_system_unitdir}/wpa_supplicant@.service \
        ${D}${sysconfdir}/systemd/system/sys-subsystem-net-devices-wlan0.device.wants/wpa_supplicant@wlan0.service

    sed -i -e 's|^ctrl_interface=.*$|ctrl_interface=DIR=/run/wpa_supplicant GROUP=netdev|' \
        ${D}${sysconfdir}/wpa_supplicant/wpa_supplicant-wlan0.conf
    grep -q '^ctrl_interface=DIR=/run/wpa_supplicant GROUP=netdev$' \
        ${D}${sysconfdir}/wpa_supplicant/wpa_supplicant-wlan0.conf

    install -d ${D}${sysconfdir}/systemd/system/wpa_supplicant@.service.d
    printf '[Service]\nUMask=0077\n' \
        > ${D}${sysconfdir}/systemd/system/wpa_supplicant@.service.d/10-umask.conf
}

inherit useradd
USERADD_PACKAGES = "${PN}"
GROUPADD_PARAM:${PN} = "-r netdev"

FILES:${PN} += " \
    ${sysconfdir}/wpa_supplicant \
    ${sysconfdir}/systemd/system/sys-subsystem-net-devices-wlan0.device.wants \
    ${sysconfdir}/systemd/system/wpa_supplicant@.service.d \
"
CONFFILES:${PN} += "${sysconfdir}/wpa_supplicant/wpa_supplicant-wlan0.conf"
