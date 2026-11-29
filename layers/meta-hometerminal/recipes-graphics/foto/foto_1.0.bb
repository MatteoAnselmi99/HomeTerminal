SUMMARY = "Le foto della stazione, in una finestra della scrivania"
DESCRIPTION = "Il programma foto (Qt6, QtGui, client Wayland): mostra a tutto \
schermo, una alla volta, le foto di /usr/share/foto, con le frecce; Esc \
chiude. Si apre dall'icona Foto della scrivania (modalita' PC)."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

# src/        il programma (C++, Qt6: solo QtGui; disegno con QPainter)
# immagini/   le foto gia' pronte per il display: le fa crea-foto sul PC,
#             dalla cartella foto/ del progetto (800x480 con i pixel non
#             quadrati del Raystar, RGB565 con il retino). crea-foto non
#             entra nella scheda. Nel repository ci sono cinque immagini
#             d'esempio (gli sfondi generati del meteo); foto/ resta
#             fuori da git.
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

# NO_RECOMMENDATIONS nell'immagine: tutto esplicito.
#   qtbase-plugins   la piattaforma wayland (e offscreen per la prova sul PC)
#   ttf-roboto       il carattere del contatore
RDEPENDS:${PN} = "qtbase-plugins ttf-roboto"
