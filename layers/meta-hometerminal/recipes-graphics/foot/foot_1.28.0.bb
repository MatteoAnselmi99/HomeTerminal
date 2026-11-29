SUMMARY = "foot - terminale Wayland leggero, disegnato con la CPU (pixman)"
DESCRIPTION = "Il terminale della scrivania della modalita' PC (dal \
2026-10-25, al posto di weston-terminal): e' veloce senza GPU, con \
scrollback e colori veri per ranger, nvim, htop, mc. Sulla stazione si \
usa solo con la tastiera."
HOMEPAGE = "https://codeberg.org/dnkl/foot"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=3a7351a597a91e763901f7c76f21e798"

SRC_URI = "git://codeberg.org/dnkl/foot.git;protocol=https;nobranch=1;tag=${PV}"
SRCREV = "ab33c9a19d626f8d0ac0bd1adfdba21946ada948"

DEPENDS = " \
    tllist fcft pixman fontconfig libxkbcommon \
    wayland wayland-native wayland-protocols \
"
inherit meson pkgconfig

# - terminfo spento e TERM=xterm-256color: la voce "foot" la porterebbe
#   foot e anche ncurses (conflitto fra pacchetti); xterm-256color c'e'
#   gia' e va bene per i programmi della modalita' PC
# - niente temi, test, man page, utmp; niente grapheme clustering
#   (vuole libutf8proc)
EXTRA_OEMESON = " \
    -Ddocs=disabled \
    -Dthemes=false \
    -Dtests=false \
    -Dterminfo=disabled \
    -Ddefault-terminfo=xterm-256color \
    -Dgrapheme-clustering=disabled \
    -Dutmp-backend=none \
"

# zsh e fish non ci sono: via i loro completamenti. Via anche il foot.ini
# di esempio: quello della stazione lo mette pc-grafica nello
# stesso posto (/etc/xdg/foot/foot.ini).
do_install:append() {
    rm -rf ${D}${datadir}/zsh ${D}${datadir}/fish
    rm -f ${D}${sysconfdir}/xdg/foot/foot.ini
}

# il server e il client (footclient) servono entrambi; i file .desktop e
# le icone non danno fastidio; i completamenti di bash si'
FILES:${PN} += "${datadir}/applications ${datadir}/icons ${datadir}/foot \
                ${datadir}/bash-completion \
                ${systemd_user_unitdir}"
