# Photo viewer of the desktop and its pictures (/usr/share/foto).
SUMMARY = "Le foto della stazione, in una finestra della scrivania"
DESCRIPTION = "Il programma foto (Qt6, QtGui, client Wayland): mostra a tutto \
schermo, una alla volta, le foto di /usr/share/foto, con le frecce; Esc \
chiude. Si apre dall'icona Foto della scrivania (modalita' PC)."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = " \
    file://src/ \
    file://immagini/ \
"
S = "${UNPACKDIR}/src"

DEPENDS = "qtbase"
inherit qt6-cmake

do_install:append() {
    install -d ${D}${datadir}/foto
    install -m 0644 ${UNPACKDIR}/immagini/*.png ${D}${datadir}/foto/
}

FILES:${PN} += "${datadir}/foto"

RDEPENDS:${PN} = "qtbase-plugins ttf-roboto"
