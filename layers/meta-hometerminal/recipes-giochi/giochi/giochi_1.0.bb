SUMMARY = "HomeTerminal - la stazione giochi sul display"
DESCRIPTION = "I giochi della modalita' giochi, in C senza librerie \
grafiche (DRM e evdev), comandati dalla tastiera: Space Invaders, Tetris \
e Pac-Man con le regole degli originali, in un solo programma \
(giochi) che si apre sulla scelta del gioco."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

# src/   i programmi (C); "make pc" li compila per il PC con uno schermo
#        in memoria salvato in PPM (pc.c), non entra nella scheda
SRC_URI = "file://src/"
S = "${UNPACKDIR}/src"

DEPENDS = "libdrm"
inherit pkgconfig

do_install() {
    oe_runmake install DESTDIR=${D}
}

# Solo libc, libm e libdrm (trovate da sole dalle librerie collegate):
# niente font, il 5x7 e gli sprite sono nel programma. In /usr/bin anche
# invaders, tetris, pacman: collegamenti al
# programma, che apre direttamente quel gioco.
