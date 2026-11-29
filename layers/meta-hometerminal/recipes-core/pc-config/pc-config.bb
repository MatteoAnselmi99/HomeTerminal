SUMMARY = "HomeTerminal - configurazione della modalita' PC"
DESCRIPTION = "Profilo della shell (editor, pager, locale, alias), regola \
sudo per il gruppo sudo, lingua italiana e tastiera italiana in console."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

inherit allarch

SRC_URI = " \
    file://pc.sh \
    file://10-sudo \
    file://locale.conf \
    file://vconsole.conf \
    file://tmux.conf \
"

S = "${UNPACKDIR}"

do_install () {
    install -d ${D}${sysconfdir}/profile.d
    install -m 0644 ${UNPACKDIR}/pc.sh ${D}${sysconfdir}/profile.d/pc.sh

    # sudo legge solo file 0440 di root, e ignora in silenzio quelli che
    # non lo sono.
    install -d -m 0750 ${D}${sysconfdir}/sudoers.d
    install -m 0440 ${UNPACKDIR}/10-sudo ${D}${sysconfdir}/sudoers.d/10-sudo

    # Lingua: messaggi, date e ordinamento in italiano, ma i numeri col
    # punto decimale (LC_NUMERIC=C.UTF-8). Con la virgola italiana
    # "printf '%.1f' 3.5" in bash fallisce ("numero non valido") e gli
    # script che leggono numeri con il punto si rompono.
    install -m 0644 ${UNPACKDIR}/locale.conf ${D}${sysconfdir}/locale.conf

    # Tastiera italiana e carattere Terminus sulle console virtuali
    # (systemd-vconsole-setup). Conta quando ci sara' il display con
    # una tastiera USB; sulla seriale e via SSH decide il terminale di chi
    # si collega.
    install -m 0644 ${UNPACKDIR}/vconsole.conf ${D}${sysconfdir}/vconsole.conf

    # tmux senza mouse: la stazione si usa solo con la tastiera
    install -m 0644 ${UNPACKDIR}/tmux.conf ${D}${sysconfdir}/tmux.conf
}

FILES:${PN} = " \
    ${sysconfdir}/profile.d \
    ${sysconfdir}/sudoers.d \
    ${sysconfdir}/locale.conf \
    ${sysconfdir}/vconsole.conf \
    ${sysconfdir}/tmux.conf \
"

# I file servono solo con i programmi e i dati che leggono
# (NO_RECOMMENDATIONS nell'immagine: va detto). locale-base-it-it e' il
# locale compilato it_IT.UTF-8: senza, LANG punta a un locale che non
# esiste e bash protesta a ogni login.
RDEPENDS:${PN} = " \
    bash \
    sudo \
    neovim \
    less \
    locale-base-it-it \
    kbd \
    kbd-keymaps \
    terminus-font-consolefonts \
"
