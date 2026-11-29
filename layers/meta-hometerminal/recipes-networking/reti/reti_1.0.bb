SUMMARY = "HomeTerminal - scegliere la rete WiFi da una finestra della scrivania"
DESCRIPTION = "Applicazione per la modalita' PC (Weston): cerca le reti \
WiFi, ne fa scegliere una, chiede la password in una casella e prova a \
collegarsi; se va, salva la rete. Parla direttamente con wpa_supplicant \
(socket di controllo) e legge l'indirizzo da netlink, in C; la finestra \
e' in Qt6 (Wayland, disegno con QPainter)."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

# src/  il programma: app.cpp (logica e disegno), main.cpp (finestra e
#       eventi), wpa.c, indirizzo.c, psk.c (C, solo syscall); pc.cpp e
#       wpa-pc.c sono la prova sul PC (reti-pc, costruito ma non
#       installato: si lancia sotto qemu-arm dalla cartella di build)
#
# Fino al 2026-10-24 la finestra era in LVGL (compilata dentro, con il
# driver Wayland di LVGL): la versione LVGL e' in
# archivio/lvgl-2026-10-24 del progetto.
SRC_URI = "file://src/"
S = "${UNPACKDIR}/src"

# Il client Wayland di Qt (libQt6WaylandClient e il plugin "wayland")
# in Qt 6.12 sta in qtbase: qtwayland, che ha solo il compositor, non
# serve.
DEPENDS = "qtbase"
inherit qt6-cmake

# Nel pacchetto solo il binario. Le librerie (Qt, libc) le trova bitbake
# da quelle collegate; i plugin di Qt (la piattaforma wayland, xdg-shell)
# no: vanno nominati (NO_RECOMMENDATIONS). Per parlare con
# wpa_supplicant l'utente deve essere nel gruppo netdev (utente, e
# ctrl_interface in wpa-supplicant_%.bbappend).
FILES:${PN} = "${bindir}/reti"
RDEPENDS:${PN} = "qtbase-plugins ttf-roboto"
