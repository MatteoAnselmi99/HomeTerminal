# PC mode configuration: shell profile, sudo, language, console, tmux.
# sudo reads only root-owned 0440 files and silently skips the others.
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

    install -d -m 0750 ${D}${sysconfdir}/sudoers.d
    install -m 0440 ${UNPACKDIR}/10-sudo ${D}${sysconfdir}/sudoers.d/10-sudo

    install -m 0644 ${UNPACKDIR}/locale.conf ${D}${sysconfdir}/locale.conf

    install -m 0644 ${UNPACKDIR}/vconsole.conf ${D}${sysconfdir}/vconsole.conf

    install -m 0644 ${UNPACKDIR}/tmux.conf ${D}${sysconfdir}/tmux.conf
}

FILES:${PN} = " \
    ${sysconfdir}/profile.d \
    ${sysconfdir}/sudoers.d \
    ${sysconfdir}/locale.conf \
    ${sysconfdir}/vconsole.conf \
    ${sysconfdir}/tmux.conf \
"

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
