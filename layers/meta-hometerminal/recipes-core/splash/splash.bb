SUMMARY = "HomeTerminal - schermata di avvio: psplash finche' il display non e' pronto"
DESCRIPTION = "Avvia psplash all'inizio del boot, su un terminale virtuale \
suo, lo tiene a schermo almeno HOMETERMINAL_SPLASH_SECONDI secondi e finche' \
udev non ha preparato /dev/fb0, e solo dopo lascia partire il menu \
(o il login su tty1)."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

inherit allarch systemd

SRC_URI = " \
    file://splash \
    file://splash.service \
"

S = "${UNPACKDIR}"

# Quanto resta a schermo l'immagine come minimo, in secondi (poi resta
# finche' /dev/fb0 non e' pronto). Sovrascrivibile in
# build/conf/local.conf.
HOMETERMINAL_SPLASH_SECONDI ?= "5"

do_install () {
    install -d ${D}${libexecdir}
    install -m 0755 ${UNPACKDIR}/splash ${D}${libexecdir}/splash
    sed -i -e 's|@DURATA@|${HOMETERMINAL_SPLASH_SECONDI}|g' ${D}${libexecdir}/splash

    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${UNPACKDIR}/splash.service ${D}${systemd_system_unitdir}/
    sed -i -e 's|@LIBEXECDIR@|${libexecdir}|' \
        ${D}${systemd_system_unitdir}/splash.service
}

SYSTEMD_SERVICE:${PN} = "splash.service"

FILES:${PN} = "${libexecdir}/splash ${systemd_system_unitdir}"

# psplash: l'immagine (bbappend in recipes-core/psplash). coreutils:
# "sleep 0.1" (lo sleep di busybox potrebbe non accettare i decimali).
# udev: "udevadm wait" per /dev/fb0.
RDEPENDS:${PN} = "psplash coreutils udev"
