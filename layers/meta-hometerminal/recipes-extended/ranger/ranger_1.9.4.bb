SUMMARY = "ranger - file manager da terminale con i tasti di vim"
HOMEPAGE = "https://ranger.github.io"
SECTION = "console/utils"
LICENSE = "GPL-3.0-only"
LIC_FILES_CHKSUM = "file://LICENSE;md5=d32239bcb673463ab874e80d47fae504"

SRC_URI = "https://files.pythonhosted.org/packages/source/r/ranger-fm/ranger_fm-${PV}.tar.gz"
SRC_URI[sha256sum] = "bee308b636137b9135111fc795a57cdbb95257f2670101042ac3d7747dec32c8"

S = "${UNPACKDIR}/ranger_fm-${PV}"

inherit allarch python3-dir python3native

# Il setup.py di ranger fa "from distutils import log" come prima cosa:
# distutils non esiste piu' da Python 3.12, e la build si fermerebbe li'.
# ranger e' Python puro senza estensioni C, quindi si installa a mano
# esattamente quello che installerebbe setup.py: il pacchetto, i due
# lanciatori in build_scripts/ e le pagine di manuale.
do_configure[noexec] = "1"
do_compile[noexec] = "1"

do_install () {
    install -d ${D}${PYTHON_SITEPACKAGES_DIR}
    cp -R --no-preserve=ownership ${S}/ranger ${D}${PYTHON_SITEPACKAGES_DIR}/

    install -d ${D}${bindir}
    install -m 0755 ${S}/build_scripts/ranger ${D}${bindir}/ranger
    install -m 0755 ${S}/build_scripts/rifle ${D}${bindir}/rifle

    # Gli shebang puntano a /usr/bin/python, che su questa immagine non
    # esiste: c'e' solo python3. rifle.py sta dentro il pacchetto ma e'
    # eseguibile, e conta anche lui. Via anche il "-O" del lanciatore di
    # ranger: con -O Python cerca i .opt-1.pyc, che nell'immagine non ci
    # sono (ne' di ranger ne' della libreria standard), e a ogni avvio
    # ricompilava tutto da capo, lento e con i SyntaxWarning a schermo.
    # ranger non usa -O per niente (niente __debug__ o sys.flags).
    sed -i -e '1s|^#!/usr/bin/python.*$|#!${bindir}/python3|' \
        ${D}${bindir}/ranger ${D}${bindir}/rifle \
        ${D}${PYTHON_SITEPACKAGES_DIR}/ranger/ext/rifle.py

    install -d ${D}${mandir}/man1
    install -m 0644 ${S}/doc/ranger.1 ${S}/doc/rifle.1 ${D}${mandir}/man1/

    # Bytecode precompilato: senza, al primo avvio sulla scheda Python
    # compila 80 moduli (secondi, su un Cortex-A8) e stampa a terminale
    # i SyntaxWarning di ranger ("return in finally"). python3-native e'
    # la stessa versione del python3 della scheda, quindi il bytecode
    # vale. checked-hash: il .pyc si valida sul contenuto del sorgente,
    # non sulla data, che nel rootfs viene riscritta.
    ${PYTHON} -W ignore -m compileall -q -j 0 \
        --invalidation-mode checked-hash -s ${D} \
        ${D}${PYTHON_SITEPACKAGES_DIR}/ranger
}

FILES:${PN} += "${PYTHON_SITEPACKAGES_DIR}/ranger"

# I moduli della libreria standard che ranger importa, tradotti nei
# pacchetti di python3-manifest.json di openembedded-core (mimetypes sta
# in netclient, shlex in shell, hashlib in crypt...). Va tenuto
# esplicito: NO_RECOMMENDATIONS nell'immagine, e un modulo che manca si
# scopre solo aprendo ranger sulla scheda.
#
# file: rifle lo usa per il tipo MIME quando l'estensione non basta.
# bash: data/scope.sh, lo script delle anteprime, e' bash.
# less: il pager di default.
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
