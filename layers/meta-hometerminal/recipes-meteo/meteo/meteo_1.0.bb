# Weather dashboard, mode menu and meteo-imposta (Qt6, drawing on the CPU).
# menu and meteo run on linuxfb (/dev/fb0); meteo-imposta is a Wayland window.
SUMMARY = "HomeTerminal - dashboard meteo e menu delle modalita' sul display"
DESCRIPTION = "Dashboard meteo in Qt6, in stile Frutiger Aero: dati da \
Open-Meteo (previsioni, qualita' dell'aria, pollini) aggiornati ogni 30 \
minuti, o ogni minuto finche' non arrivano. Quattro temi, che si adattano \
ai dati scelti. Con lei il menu delle modalita' all'avvio (menu), \
stesso stile, e le impostazioni dalla scrivania (meteo-imposta): \
citta', dati sulla schermata, tema."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = " \
    file://src/ \
    file://risorse/ \
    file://meteo.conf \
"
S = "${UNPACKDIR}/src"

DEPENDS = "qtbase"
inherit qt6-cmake

do_install:append() {
    install -d ${D}${datadir}/meteo
    install -m 0644 ${UNPACKDIR}/risorse/*.png ${D}${datadir}/meteo/
    install -D -m 0644 ${UNPACKDIR}/meteo.conf ${D}${sysconfdir}/meteo.conf
}

CONFFILES:${PN} = "${sysconfdir}/meteo.conf"

RDEPENDS:${PN} = "qtbase-plugins ttf-roboto ca-certificates"
