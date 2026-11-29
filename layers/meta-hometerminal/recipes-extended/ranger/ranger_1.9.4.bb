# ranger installed by hand: its setup.py imports distutils, gone in Python 3.12.
SUMMARY = "ranger - file manager da terminale con i tasti di vim"
HOMEPAGE = "https://ranger.github.io"
SECTION = "console/utils"
LICENSE = "GPL-3.0-only"
LIC_FILES_CHKSUM = "file://LICENSE;md5=d32239bcb673463ab874e80d47fae504"

SRC_URI = "https://files.pythonhosted.org/packages/source/r/ranger-fm/ranger_fm-${PV}.tar.gz"
SRC_URI[sha256sum] = "bee308b636137b9135111fc795a57cdbb95257f2670101042ac3d7747dec32c8"

S = "${UNPACKDIR}/ranger_fm-${PV}"

inherit allarch python3-dir python3native

do_configure[noexec] = "1"
do_compile[noexec] = "1"

do_install () {
    install -d ${D}${PYTHON_SITEPACKAGES_DIR}
    cp -R --no-preserve=ownership ${S}/ranger ${D}${PYTHON_SITEPACKAGES_DIR}/

    install -d ${D}${bindir}
    install -m 0755 ${S}/build_scripts/ranger ${D}${bindir}/ranger
    install -m 0755 ${S}/build_scripts/rifle ${D}${bindir}/rifle

    sed -i -e '1s|^#!/usr/bin/python.*$|#!${bindir}/python3|' \
        ${D}${bindir}/ranger ${D}${bindir}/rifle \
        ${D}${PYTHON_SITEPACKAGES_DIR}/ranger/ext/rifle.py

    install -d ${D}${mandir}/man1
    install -m 0644 ${S}/doc/ranger.1 ${S}/doc/rifle.1 ${D}${mandir}/man1/

    ${PYTHON} -W ignore -m compileall -q -j 0 \
        --invalidation-mode checked-hash -s ${D} \
        ${D}${PYTHON_SITEPACKAGES_DIR}/ranger
}

FILES:${PN} += "${PYTHON_SITEPACKAGES_DIR}/ranger"

RDEPENDS:${PN} = " \
    python3-core \
    python3-crypt \
    python3-curses \
    python3-datetime \
    python3-fcntl \
    python3-io \
    python3-json \
    python3-logging \
    python3-math \
    python3-netclient \
    python3-shell \
    python3-stringold \
    python3-threading \
    python3-xml \
    file \
    bash \
    less \
"
