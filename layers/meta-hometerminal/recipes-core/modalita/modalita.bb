SUMMARY = "HomeTerminal - le modalita' della stazione e il menu all'avvio"
DESCRIPTION = "Un target systemd per modalita' (menu, meteo, giochi, pc), una \
alla volta; il menu sul display all'avvio; il login sul display solo \
nella modalita' PC; il comando modalita per cambiarla anche da SSH."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

inherit systemd allarch

SRC_URI = " \
    file://menu.target \
    file://meteo.target \
    file://giochi.target \
    file://pc.target \
    file://menu.service \
    file://meteo.service \
    file://giochi.service \
    file://getty-tty1-hometerminal.conf \
    file://logind-hometerminal.conf \
    file://dopo \
    file://modalita \
    file://10-custom.preset \
    file://70-drm.rules \
    file://71-niente-mouse.rules \
"
S = "${UNPACKDIR}"

# l'utente che fa girare menu, meteo e giochi (gruppi video e input)
HOMETERMINAL_UTENTE ?= "utente"

# Si abilita solo il menu: e' la modalita' con cui parte la scheda. Le
# altre si avviano dal menu (dopo) o con "modalita".
SYSTEMD_SERVICE:${PN} = "menu.target"

do_install() {
    install -d ${D}${systemd_system_unitdir}
    for u in menu.target meteo.target giochi.target \
             pc.target menu.service meteo.service \
             giochi.service; do
        sed -e 's|@UTENTE@|${HOMETERMINAL_UTENTE}|g' \
            -e 's|@LIBEXEC@|${libexecdir}/modalita|g' \
            ${UNPACKDIR}/$u > ${D}${systemd_system_unitdir}/$u
        chmod 0644 ${D}${systemd_system_unitdir}/$u
    done
    install -D -m 0644 ${UNPACKDIR}/getty-tty1-hometerminal.conf \
        ${D}${sysconfdir}/systemd/system/getty@tty1.service.d/pc.conf
    install -D -m 0644 ${UNPACKDIR}/logind-hometerminal.conf \
        ${D}${sysconfdir}/systemd/logind.conf.d/custom.conf
    install -D -m 0755 ${UNPACKDIR}/dopo ${D}${libexecdir}/modalita/dopo
    install -D -m 0755 ${UNPACKDIR}/modalita ${D}${bindir}/modalita
    install -D -m 0644 ${UNPACKDIR}/10-custom.preset \
        ${D}${systemd_unitdir}/system-preset/10-custom.preset
    install -D -m 0644 ${UNPACKDIR}/70-drm.rules \
        ${D}${nonarch_base_libdir}/udev/rules.d/70-drm.rules
    # solo tastiera: i mouse non arrivano a libinput (Weston, Qt)
    install -m 0644 ${UNPACKDIR}/71-niente-mouse.rules \
        ${D}${nonarch_base_libdir}/udev/rules.d/
}

FILES:${PN} += " \
    ${systemd_system_unitdir} \
    ${sysconfdir}/systemd/system/getty@tty1.service.d \
    ${sysconfdir}/systemd/logind.conf.d \
    ${libexecdir}/modalita \
    ${systemd_unitdir}/system-preset \
    ${nonarch_base_libdir}/udev/rules.d \
"

# NO_RECOMMENDATIONS nell'immagine: tutto esplicito.
#   meteo   i programmi menu e meteo
#   giochi  i giochi (giochi: la scelta e i quattro giochi)
#   pc-grafica  la scrivania della modalita' PC (Weston)
#   utente  l'utente che li fa girare
#   procps         pkill (chiude cio' che resta su tty1)
#   bash, sudo     il comando modalita
RDEPENDS:${PN} = "meteo giochi pc-grafica utente procps bash sudo systemd"
