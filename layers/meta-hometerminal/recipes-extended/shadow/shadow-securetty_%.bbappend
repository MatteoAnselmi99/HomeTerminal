# root logs in only from the serial console.
do_install:append() {
    sed -i -e '/^tty[0-9][0-9]*$/d' \
           -e '/^vc\//d' \
           -e '/^pts\//d' \
           -e '/^# Standard consoles$/d' \
           -e '/^# Local X displays/d' \
        ${D}${sysconfdir}/securetty
}
