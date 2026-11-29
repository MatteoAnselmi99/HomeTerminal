# tllist, a header-only list library needed by foot and fcft.
SUMMARY = "tllist - liste collegate in C, solo header (per fcft e foot)"
HOMEPAGE = "https://codeberg.org/dnkl/tllist"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=3a7351a597a91e763901f7c76f21e798"

SRC_URI = "git://codeberg.org/dnkl/tllist.git;protocol=https;nobranch=1;tag=${PV}"
SRCREV = "8dcb0725c73eee9e350f41a921faf0bcd2ab9920"

inherit meson pkgconfig

ALLOW_EMPTY:${PN} = "1"
