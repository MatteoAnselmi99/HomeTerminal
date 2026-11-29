SUMMARY = "HomeTerminal - dashboard meteo e menu delle modalita' sul display"
DESCRIPTION = "Dashboard meteo in Qt6, in stile Frutiger Aero: dati da \
Open-Meteo (previsioni, qualita' dell'aria, pollini) aggiornati ogni 30 \
minuti, o ogni minuto finche' non arrivano. Quattro temi, che si adattano \
ai dati scelti. Con lei il menu delle modalita' all'avvio (menu), \
stesso stile, e le impostazioni dalla scrivania (meteo-imposta): \
citta', dati sulla schermata, tema."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

# src/       i tre programmi (C++, Qt6: QtGui e QtNetwork, niente
#            QtWidgets ne' QML; disegno con QPainter, in CPU):
#            meteo e menu sul display (/dev/fb0),
#            meteo-imposta nella scrivania (Wayland), che scrive
#            ~/.config/meteo.conf
# risorse/   fondi e icone, generati sul PC da risorse/crea-risorse
# pc/        prova sul PC: gli stessi binari per la scheda, sotto qemu-arm,
#            salvano gli screenshot di ogni tema con diverse scelte dei
#            dati, e meteo-imposta-pc (costruito, non installato)
#            prova le impostazioni (prova-sul-pc); non entra nella scheda
#
# Fino al 2026-10-24 erano in C con LVGL (DRM), libcurl e cJSON: la
# versione LVGL e' in archivio/lvgl-2026-10-24 del progetto.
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

# NO_RECOMMENDATIONS nell'immagine: tutto esplicito.
#   qtbase-plugins    i plugin di Qt, che nessuna libreria tira dentro da
#                     se': linuxfb (il display), wayland (le impostazioni
#                     nella scrivania), offscreen (la prova sul PC), il
#                     backend TLS di OpenSSL (https)
#   ttf-roboto        i font (Light, Regular, Medium), letti da file
#   ca-certificates   Open-Meteo e' solo in https
RDEPENDS:${PN} = "qtbase-plugins ttf-roboto ca-certificates"
