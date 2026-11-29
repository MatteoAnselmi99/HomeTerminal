# root entra SOLO dalla seriale.
#
# Senza PAM, login (shadow) lascia entrare root solo sui terminali
# elencati in /etc/securetty (CONSOLE in /etc/login.defs). Il file di
# OpenEmbedded li elenca quasi tutti, compresi tty1-tty63, cioe' il
# display: qui si tolgono le console virtuali (ttyN, vc/N) e gli
# pseudo-terminali (pts/N). Restano "console" e le porte seriali
# (ttyS0 e simili).
#
# Sul display e via SSH (dropbear -w) si entra come utente
# (utente) e si usa sudo. La password di root resta vuota
# (empty-root-password) per la seriale.
do_install:append() {
    sed -i -e '/^tty[0-9][0-9]*$/d' \
           -e '/^vc\//d' \
           -e '/^pts\//d' \
           -e '/^# Standard consoles$/d' \
           -e '/^# Local X displays/d' \
        ${D}${sysconfdir}/securetty
}
