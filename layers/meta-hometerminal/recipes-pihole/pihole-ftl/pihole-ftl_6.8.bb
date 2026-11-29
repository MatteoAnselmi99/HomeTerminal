# Pi-hole FTL 6.8 from source (git + tag + SRCREV, never GitHub archives).
# Web panel over http only: the layers have no mbedTLS 4.
SUMMARY = "Pi-hole FTL: il motore di Pi-hole (DNS, statistiche, pannello web, API)"
DESCRIPTION = "pihole-FTL e' dnsmasq (DNS e DHCP) con il blocco dei domini \
di Pi-hole, il database delle richieste, il server web del pannello e \
l'API REST, in un solo binario. Compilato dai sorgenti: Pi-hole non ha \
una recipe Yocto (i suoi pacchetti sono per Debian, Fedora, Alpine)."
HOMEPAGE = "https://github.com/pi-hole/FTL"
LICENSE = "EUPL-1.2"
LIC_FILES_CHKSUM = "file://LICENSE;md5=ad78970d0f0174fa07b68411168b2378"

SRC_URI = " \
    git://github.com/pi-hole/FTL.git;protocol=https;branch=master;tag=v${PV} \
    file://0001-cmake-cross-compile-without-xxd-setcap-and-verify-at.patch \
    file://0002-cmake-FTL_SOURCE_ROOT-to-choose-the-source-path-embe.patch \
"
SRCREV = "29c8b13f4bba0c4f4f47598e45a65cbf1cedac88"

inherit cmake pkgconfig

DEPENDS = "nettle gmp libidn2 libunistring"
EXTRA_OECMAKE = " \
    -DUSE_DBUS=OFF \
    -DUSE_READLINE=OFF \
    -DUSE_CONNTRACK=OFF \
    -DUSE_NFTSET=OFF \
    -DUSE_MBED_TLS=OFF \
    -DCMAKE_BUILD_TYPE=Release \
    -DFTL_SOURCE_ROOT=/usr/src/debug/${BPN}/${PV} \
"

export GIT_BRANCH = "master"
export GIT_HASH = "29c8b13f"
export GIT_VERSION = "v${PV}"
export GIT_DATE = "2026-10-17 13:08:09 +0200"
export GIT_TAG = "v${PV}"
export CI_ARCH = "armv7 (Yocto, progetto HomeTerminal)"

FILES:${PN} = "${bindir}/pihole-FTL"
