# No log_martians: router broadcasts during DHCP on wlan0 arrive before the
# address and would fill dmesg and the serial console with harmless lines.
do_install:append() {
    sed -i 's|^net/ipv4/conf/all/log_martians=1$|net/ipv4/conf/all/log_martians=0|' \
        ${D}${sysconfdir}/sysctl.conf
    grep -q '^net/ipv4/conf/all/log_martians=0$' ${D}${sysconfdir}/sysctl.conf
}
