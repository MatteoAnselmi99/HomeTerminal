# Il sysctl.conf di openembedded-core attiva log_martians: durante il
# DHCP su wlan0 le risposte in broadcast del router arrivano prima che
# l'interfaccia abbia un indirizzo, e ognuna lascia in dmesg (e sulla
# seriale) due righe "martian source ... ll header". Sono innocue: qui
# il log viene spento, il resto del file resta quello di upstream.
do_install:append() {
    sed -i 's|^net/ipv4/conf/all/log_martians=1$|net/ipv4/conf/all/log_martians=0|' \
        ${D}${sysconfdir}/sysctl.conf
    grep -q '^net/ipv4/conf/all/log_martians=0$' ${D}${sysconfdir}/sysctl.conf
}
