SUMMARY = "HomeTerminal - scrive hometerminal-image nella eMMC (per l'immagine hometerminal-flasher)"
DESCRIPTION = "A fine boot, sulla microSD di hometerminal-flasher: trova la eMMC, \
ci scrive con bmaptool l'immagine hometerminal-image che sta nel rootfs, mostra \
l'avanzamento sulla console del display e accende i quattro LED utente a \
onda (onda); poi spegne la scheda."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

inherit systemd

SRC_URI = " \
    file://hometerminal-onda.c \
    file://scrivi \
    file://scrivi-emmc.service \
    file://10-flasher.preset \
"
S = "${UNPACKDIR}"

do_compile() {
    ${CC} ${CFLAGS} ${LDFLAGS} -Wall -Wextra -o onda ${S}/hometerminal-onda.c
}

do_install() {
    install -D -m 0755 ${B}/onda ${D}${bindir}/onda
    install -D -m 0755 ${S}/scrivi ${D}${libexecdir}/flasher/scrivi
    install -d ${D}${systemd_system_unitdir}
    sed -e 's|@LIBEXEC@|${libexecdir}/flasher|g' \
        ${S}/scrivi-emmc.service > ${D}${systemd_system_unitdir}/scrivi-emmc.service
    chmod 0644 ${D}${systemd_system_unitdir}/scrivi-emmc.service
    install -D -m 0644 ${S}/10-flasher.preset \
        ${D}${systemd_unitdir}/system-preset/10-flasher.preset
}

SYSTEMD_SERVICE:${PN} = "scrivi-emmc.service"
FILES:${PN} += "${libexecdir}/flasher ${systemd_unitdir}/system-preset"

# NO_RECOMMENDATIONS: tutto esplicito.
#   bmaptool        la scrittura (Python); per i .xz lancia "xz -d -c"
#   xz              il decompressore che bmaptool usa
#   kbd             setfont, per il carattere grande sul display
#   terminus-font-consolefonts   ter-v24b
RDEPENDS:${PN} = "bmaptool xz kbd terminus-font-consolefonts"
