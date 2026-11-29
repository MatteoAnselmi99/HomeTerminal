SUMMARY = "Pi-hole FTL: il motore di Pi-hole (DNS, statistiche, pannello web, API)"
DESCRIPTION = "pihole-FTL e' dnsmasq (DNS e DHCP) con il blocco dei domini \
di Pi-hole, il database delle richieste, il server web del pannello e \
l'API REST, in un solo binario. Compilato dai sorgenti: Pi-hole non ha \
una recipe Yocto (i suoi pacchetti sono per Debian, Fedora, Alpine)."
HOMEPAGE = "https://github.com/pi-hole/FTL"
LICENSE = "EUPL-1.2"
LIC_FILES_CHKSUM = "file://LICENSE;md5=ad78970d0f0174fa07b68411168b2378"

# git + tag + SRCREV (niente archivi /archive/ di GitHub: wiki, 17-trappole)
SRC_URI = " \
    git://github.com/pi-hole/FTL.git;protocol=https;branch=master;tag=v${PV} \
    file://0001-cmake-cross-compile-without-xxd-setcap-and-verify-at.patch \
    file://0002-cmake-FTL_SOURCE_ROOT-to-choose-the-source-path-embe.patch \
"
SRCREV = "29c8b13f4bba0c4f4f47598e45a65cbf1cedac88"

inherit cmake pkgconfig

# Le librerie che FTL cerca da se' (src/CMakeLists.txt):
#   nettle (con hogweed) e gmp  DNSSEC di dnsmasq
#   libidn2, libunistring       nomi di dominio internazionali
# Spente: dbus, readline (vorrebbe anche libtermcap, che qui non c'e'),
# conntrack e nftset di dnsmasq (non servono alla stazione), e TLS: FTL
# 6.8 usa l'API di mbedTLS 4 (mbedtls_x509write_crt_pem a 3 argomenti),
# meta-networking ha la 3.6. Il pannello web resta in http, sulla rete
# di casa; la porta 443 di FTL e' "facoltativa" (443os) e non si apre.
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

# La versione che FTL mostra (pihole-FTL -v, il pannello web) la prende
# da git; qui la si da' fissa, senza dipendere da com'e' fatta la copia
# di bitbake (gen_version.cmake legge queste variabili d'ambiente).
export GIT_BRANCH = "master"
export GIT_HASH = "29c8b13f"
export GIT_VERSION = "v${PV}"
export GIT_DATE = "2026-10-17 13:08:09 +0200"
export GIT_TAG = "v${PV}"
export CI_ARCH = "armv7 (Yocto, progetto HomeTerminal)"

FILES:${PN} = "${bindir}/pihole-FTL"
