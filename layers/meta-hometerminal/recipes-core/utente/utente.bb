# The station user: password hash from conf/personale.conf, SSH key from
# crypto/ssh, groups for video, input, netdev (WiFi) and servizi; ~/wifi.
SUMMARY = "HomeTerminal - l'utente della stazione e il suo accesso SSH"
DESCRIPTION = "Crea l'utente (utente) con la sua password, nel gruppo \
sudo, e gli installa la chiave SSH autorizzata e l'utility ~/wifi. \
root non entra ne' dal display ne' via SSH: solo dalla seriale."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

inherit useradd allarch

SRC_URI = " \
    file://wifi \
    file://wifi.sh \
"

S = "${UNPACKDIR}"

HOMETERMINAL_UTENTE ?= "utente"

HOMETERMINAL_UTENTE_PASSWD ?= ""
HOMETERMINAL_SSHDIR ?= ""

USERADD_PACKAGES = "${PN}"
GROUPADD_PARAM:${PN} = "-r netdev; -r servizi"
USERADD_PARAM:${PN} = "-m -d /home/${HOMETERMINAL_UTENTE} -s ${base_bindir}/bash \
    -G sudo,dialout,video,input,audio,plugdev,netdev,servizi \
    -p '${HOMETERMINAL_UTENTE_PASSWD}' ${HOMETERMINAL_UTENTE}"

do_install[file-checksums] += "${HOMETERMINAL_SSHDIR}/authorized_keys:True"

do_install() {
    if [ -z "${HOMETERMINAL_UTENTE_PASSWD}" ]; then
        bbfatal "HOMETERMINAL_UTENTE_PASSWD e' vuoto: in conf/personale.conf va l'hash della password di ${HOMETERMINAL_UTENTE}."
    fi
    if [ ! -f "${HOMETERMINAL_SSHDIR}/authorized_keys" ]; then
        bbfatal "HOMETERMINAL_SSHDIR non punta a un file authorized_keys: senza chiave l'accesso SSH sarebbe impossibile e il difetto si scoprirebbe solo a scheda accesa."
    fi

    install -d -m 0755 ${D}/home/${HOMETERMINAL_UTENTE}
    install -d -m 0700 ${D}/home/${HOMETERMINAL_UTENTE}/.ssh
    install -m 0600 "${HOMETERMINAL_SSHDIR}/authorized_keys" \
        ${D}/home/${HOMETERMINAL_UTENTE}/.ssh/authorized_keys
    install -m 0755 ${UNPACKDIR}/wifi ${D}/home/${HOMETERMINAL_UTENTE}/wifi
    chown -R ${HOMETERMINAL_UTENTE}:${HOMETERMINAL_UTENTE} ${D}/home/${HOMETERMINAL_UTENTE}

    install -d ${D}${sysconfdir}/profile.d
    sed -e 's|@HOME_UTENTE@|/home/${HOMETERMINAL_UTENTE}|' ${UNPACKDIR}/wifi.sh \
        > ${D}${sysconfdir}/profile.d/wifi.sh
    chmod 0644 ${D}${sysconfdir}/profile.d/wifi.sh
}

FILES:${PN} = " \
    /home/${HOMETERMINAL_UTENTE} \
    ${sysconfdir}/profile.d/wifi.sh \
"

RDEPENDS:${PN} += " \
    bash sudo dropbear \
    wpa-supplicant-cli wpa-supplicant-passphrase iproute2-ip systemd \
    coreutils sed \
"
