SUMMARY = "HomeTerminal - la modalita' PC sul display con un'interfaccia grafica (Weston)"
DESCRIPTION = "Weston (Wayland) disegnato con la CPU: una scrivania con il \
mare di sfondo, le icone dei programmi (frecce e Ctrl+Invio), il pannello \
con l'orologio, solo tastiera; il terminale e' foot. Parte come utente \
della stazione, senza password, quando si sceglie la modalita' PC; se \
non parte resta il login di testo."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

inherit allarch

SRC_URI = " \
    file://pc-grafica.service \
    file://pc-grafica.pam \
    file://weston.ini \
    file://foot.ini \
    file://apri \
    file://icone/ \
"
S = "${UNPACKDIR}"

# l'utente che usa la scrivania (lo stesso di menu, meteo e giochi)
HOMETERMINAL_UTENTE ?= "utente"

do_install() {
    install -d ${D}${systemd_system_unitdir}
    sed -e 's|@UTENTE@|${HOMETERMINAL_UTENTE}|g' ${UNPACKDIR}/pc-grafica.service \
        > ${D}${systemd_system_unitdir}/pc-grafica.service
    chmod 0644 ${D}${systemd_system_unitdir}/pc-grafica.service
    install -D -m 0644 ${UNPACKDIR}/pc-grafica.pam ${D}${sysconfdir}/pam.d/pc-grafica
    install -D -m 0644 ${UNPACKDIR}/weston.ini ${D}${sysconfdir}/xdg/weston/weston.ini
    install -D -m 0644 ${UNPACKDIR}/foot.ini ${D}${sysconfdir}/xdg/foot/foot.ini
    install -D -m 0755 ${UNPACKDIR}/apri ${D}${libexecdir}/pc-grafica/apri
    install -d ${D}${datadir}/pc-grafica/icone
    install -m 0644 ${UNPACKDIR}/icone/*.png ${D}${datadir}/pc-grafica/icone/
}

FILES:${PN} = " \
    ${systemd_system_unitdir}/pc-grafica.service \
    ${sysconfdir}/pam.d/pc-grafica \
    ${sysconfdir}/xdg/weston \
    ${sysconfdir}/xdg/foot \
    ${libexecdir}/pc-grafica \
    ${datadir}/pc-grafica \
"

# NO_RECOMMENDATIONS nell'immagine: tutto esplicito.
#   weston              compositor e weston-desktop-shell (la scrivania,
#                       con le icone: patch in weston_%.bbappend; porta
#                       xkeyboard-config per la tastiera italiana)
#   ttf-dejavu-*        i caratteri: monospazio per i terminali, sans per
#                       il pannello (le raccomandazioni di weston, cioe'
#                       liberation-fonts e weston-init, non entrano)
#   pam-plugin-*        i moduli del file in /etc/pam.d (pam_unix arriva
#                       con libpam-runtime; pam_systemd con systemd)
#   bash                la shell di login dei terminali
#   foot                il terminale
#   meteo        lo sfondo (sfondo-oceano.png) e l'icona Meteo
#                       (meteo-imposta)
#   reti, servizi, foto, ranger, neovim, htop
#                       quello che aprono le icone
RDEPENDS:${PN} = " \
    weston \
    foot \
    meteo \
    reti \
    servizi \
    foto \
    ranger \
    neovim \
    htop \
    ttf-dejavu-sans-mono \
    ttf-dejavu-sans \
    libpam-runtime \
    pam-plugin-nologin \
    pam-plugin-env \
    pam-plugin-loginuid \
    bash \
"
