# The game station: one C program on DRM and evdev, no toolkit.
SUMMARY = "HomeTerminal - la stazione giochi sul display"
DESCRIPTION = "I giochi della modalita' giochi, in C senza librerie \
grafiche (DRM e evdev), comandati dalla tastiera: Space Invaders, Tetris \
e Pac-Man con le regole degli originali, in un solo programma \
(giochi) che si apre sulla scelta del gioco."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

SRC_URI = "file://src/"
S = "${UNPACKDIR}/src"

DEPENDS = "libdrm"
inherit pkgconfig

do_install() {
    oe_runmake install DESTDIR=${D}
}
