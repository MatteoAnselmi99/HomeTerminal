# WiFi chooser window: talks to wpa_supplicant's control socket directly
# (group netdev, no sudo, no wpa_cli).
SUMMARY = "HomeTerminal - scegliere la rete WiFi da una finestra della scrivania"
DESCRIPTION = "Applicazione per la modalita' PC (Weston): cerca le reti \
WiFi, ne fa scegliere una, chiede la password in una casella e prova a \
collegarsi; se va, salva la rete. Parla direttamente con wpa_supplicant \
(socket di controllo) e legge l'indirizzo da netlink, in C; la finestra \
e' in Qt6 (Wayland, disegno con QPainter)."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = "file://src/"
S = "${UNPACKDIR}/src"

DEPENDS = "qtbase"
inherit qt6-cmake

FILES:${PN} = "${bindir}/reti"
RDEPENDS:${PN} = "qtbase-plugins ttf-roboto"
