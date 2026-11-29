SUMMARY = "HomeTerminal - la stazione come server: file server, monitor di rete, Pi-hole, firewall"
DESCRIPTION = "Quattro finestre della scrivania (Qt6) per fare della \
BeagleBone un file server aperto (Samba), un monitor della rete di casa, \
Pi-hole e il firewall della rete; lo script applica (root) le mette in \
pratica, e il demone monitord tiene l'elenco dei dispositivi."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

# src/        le finestre (C++, Qt6: QtGui, QtNetwork per Pi-hole; disegno
#             con QPainter) e monitord (C, solo syscall)
# applica     lo script che mette in pratica le configurazioni (root)
# conf/       le configurazioni di partenza: tutto spento
# pc/         la prova sul PC (non entra nella scheda)
SRC_URI = " \
    file://src/ \
    file://applica \
    file://applica@.service \
    file://applica@.path \
    file://hometerminal-applica-firewall.conf \
    file://monitord.service \
    file://servizi.tmpfiles \
    file://conf/ \
"
S = "${UNPACKDIR}/src"

DEPENDS = "qtbase sqlite3"
inherit qt6-cmake pkgconfig systemd useradd

# l'utente della scrivania (lo stesso della recipe utente)
HOMETERMINAL_UTENTE ?= "utente"

# servizi: chi puo' scrivere /etc/servizi (le finestre, come
# utente: utente lo mette nel gruppo); monitor: l'utente
# del demone, con la sola CAP_NET_RAW
USERADD_PACKAGES = "${PN}"
GROUPADD_PARAM:${PN} = "-r servizi"
USERADD_PARAM:${PN} = "-r -g servizi -M -d /var/lib/monitor -s /sbin/nologin monitor"

do_install:append() {
    install -d ${D}${libexecdir}/servizi
    sed -e 's|@UTENTE@|${HOMETERMINAL_UTENTE}|g' ${UNPACKDIR}/applica > ${D}${libexecdir}/servizi/applica
    chmod 0755 ${D}${libexecdir}/servizi/applica

    install -d ${D}${systemd_system_unitdir}/applica@firewall.service.d
    sed -e 's|@LIBEXEC@|${libexecdir}/servizi|g' ${UNPACKDIR}/applica@.service \
        > ${D}${systemd_system_unitdir}/applica@.service
    install -m 0644 ${UNPACKDIR}/applica@.path ${D}${systemd_system_unitdir}/
    install -m 0644 ${UNPACKDIR}/hometerminal-applica-firewall.conf \
        ${D}${systemd_system_unitdir}/applica@firewall.service.d/50-presto.conf
    install -m 0644 ${UNPACKDIR}/monitord.service ${D}${systemd_system_unitdir}/
    chmod 0644 ${D}${systemd_system_unitdir}/applica@.service

    install -d ${D}${nonarch_libdir}/tmpfiles.d
    sed -e 's|@UTENTE@|${HOMETERMINAL_UTENTE}|g' ${UNPACKDIR}/servizi.tmpfiles \
        > ${D}${nonarch_libdir}/tmpfiles.d/servizi.conf

    # la cartella delle configurazioni: del gruppo servizi, con il setgid
    # perche' i file scritti dalle finestre restino del gruppo
    install -d -m 2775 ${D}${sysconfdir}/servizi
    install -m 0664 ${UNPACKDIR}/conf/*.conf ${D}${sysconfdir}/servizi/
    # la password di Pi-hole: solo root e il gruppo
    chmod 0660 ${D}${sysconfdir}/servizi/pihole.conf
    chgrp -R servizi ${D}${sysconfdir}/servizi
}

FILES:${PN} += " \
    ${libexecdir}/servizi \
    ${systemd_system_unitdir} \
    ${nonarch_libdir}/tmpfiles.d \
    ${sysconfdir}/servizi \
"
CONFFILES:${PN} = " \
    ${sysconfdir}/servizi/fileserver.conf \
    ${sysconfdir}/servizi/monitor.conf \
    ${sysconfdir}/servizi/pihole.conf \
    ${sysconfdir}/servizi/firewall.conf \
"

# Sempre: lo script all'avvio (rimette tutto come dicono i file) e i
# .path che lo rilanciano quando una finestra salva. smbd, pihole-FTL e
# monitord no: li accende lo script se servono.
SYSTEMD_SERVICE:${PN} = " \
    applica@fileserver.service applica@fileserver.path \
    applica@monitor.service applica@monitor.path \
    applica@pihole.service applica@pihole.path \
    applica@firewall.service applica@firewall.path \
"

# NO_RECOMMENDATIONS nell'immagine: tutto esplicito.
#   qtbase-plugins, ttf-roboto  le finestre (piattaforma wayland, font)
#   samba-base, samba-common    smbd e la sua configurazione; i moduli
#                               delle password (tdbsam) e del login
#   pihole                      Pi-hole (script, pannello, pihole-ftl)
#   nftables                    il firewall (nft)
#   vnstat                      lo storico del traffico
#   nmap                        i produttori delle schede di rete
#                               (/usr/share/nmap/nmap-mac-prefixes)
#   procps, iproute2, diffutils sysctl, ip, cmp per lo script
RDEPENDS:${PN} = " \
    qtbase-plugins \
    ttf-roboto \
    samba-base \
    samba-common \
    samba-pdb-tdbsam \
    pihole \
    nftables \
    vnstat \
    nmap \
    procps \
    iproute2 \
    diffutils \
    bash \
"
