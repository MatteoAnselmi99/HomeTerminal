SUMMARY = "fcft - caratteri per programmi che disegnano con pixman (per foot)"
HOMEPAGE = "https://codeberg.org/dnkl/fcft"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=3a7351a597a91e763901f7c76f21e798"

SRC_URI = "git://codeberg.org/dnkl/fcft.git;protocol=https;nobranch=1;tag=${PV}"
SRCREV = "38de2ae450df667ac71ba4811fe535aa1954a217"

DEPENDS = "tllist fontconfig freetype pixman"
inherit meson pkgconfig

# Il minimo per un terminale: niente glifi SVG (emoji a colori), niente
# shaping con harfbuzz e utf8proc (libutf8proc non c'e' nei layer),
# niente man page (scdoc).
EXTRA_OEMESON = " \
    -Dsvg-backend=none \
    -Dgrapheme-shaping=disabled \
    -Drun-shaping=disabled \
    -Ddocs=disabled \
    -Dexamples=false \
"
