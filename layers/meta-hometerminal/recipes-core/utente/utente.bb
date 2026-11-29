SUMMARY = "HomeTerminal - l'utente della stazione e il suo accesso SSH"
DESCRIPTION = "Crea l'utente (utente) con la sua password, nel gruppo \
sudo, e gli installa la chiave SSH autorizzata e l'utility ~/wifi. \
root non entra ne' dal display ne' via SSH: solo dalla seriale."
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://${COMMON_LICENSE_DIR}/MIT;md5=0835ade698e0bcf8506ecda2f7b4f302"

inherit useradd allarch

# wifi: utility in bash nella home di utente. Cerca le reti, le elenca,
# chiede la password, prova a collegarsi e salva la rete se funziona
# (dettagli in testa al file). wifi.sh in /etc/profile.d la
# rende un comando: "wifi", per utente e per root.
SRC_URI = " \
    file://wifi \
    file://wifi.sh \
"

S = "${UNPACKDIR}"

HOMETERMINAL_UTENTE ?= "utente"

# Hash SHA-512 della password, con ogni "$" scritto "\$", da
# conf/personale.conf (fuori da git) come gli altri valori che non
# appartengono al layer:
#   openssl passwd -6 'password' | sed 's/\$/\\$/g'
# Le "\$" servono perche' USERADD_PARAM passa da un'assegnazione fra
# virgolette doppie nello script di preinst; gli apici intorno all'hash
# servono al "sh -c" che poi lancia useradd.
HOMETERMINAL_UTENTE_PASSWD ?= ""
HOMETERMINAL_SSHDIR ?= ""

# sudo: tutti i permessi di root, chiedendo la password dell'utente
# (/etc/sudoers.d/10-sudo, in pc-config). Gli altri gruppi
# evitano sudo per le cose di tutti i giorni: dialout per gli adattatori
# seriali (picocom, tio), video per il framebuffer, input per evtest,
# audio, plugdev per le chiavette, netdev per il WiFi senza sudo
# (reti: il socket di controllo di wpa_supplicant e' del gruppo),
# servizi per le finestre di servizi (scrivono /etc/servizi).
# netdev e servizi si creano anche qui: l'ordine dei pacchetti
# all'installazione non garantisce che wpa-supplicant e servizi
# vengano prima.
USERADD_PACKAGES = "${PN}"
GROUPADD_PARAM:${PN} = "-r netdev; -r servizi"
# La shell con il percorso vero (${base_bindir}, cioe' /usr/bin con
# usrmerge): /etc/shells elenca /usr/bin/bash e non /bin/bash, e dropbear
# rifiuta chi ha una shell fuori da quell'elenco ("invalid shell").
USERADD_PARAM:${PN} = "-m -d /home/${HOMETERMINAL_UTENTE} -s ${base_bindir}/bash \
    -G sudo,dialout,video,input,audio,plugdev,netdev,servizi \
    -p '${HOMETERMINAL_UTENTE_PASSWD}' ${HOMETERMINAL_UTENTE}"

# Senza questa riga bitbake non sa che do_install legge un file esterno:
# nell'hash del task entra il percorso, non il contenuto, e cambiando la
# chiave il pacchetto verrebbe ripreso da sstate con quella vecchia.
do_install[file-checksums] += "${HOMETERMINAL_SSHDIR}/authorized_keys:True"

do_install() {
    # Con l'hash vuoto useradd creerebbe un utente SENZA password, che
    # sul display entra premendo Invio.
    if [ -z "${HOMETERMINAL_UTENTE_PASSWD}" ]; then
        bbfatal "HOMETERMINAL_UTENTE_PASSWD e' vuoto: in conf/personale.conf va l'hash della password di ${HOMETERMINAL_UTENTE}."
    fi
    if [ ! -f "${HOMETERMINAL_SSHDIR}/authorized_keys" ]; then
        bbfatal "HOMETERMINAL_SSHDIR non punta a un file authorized_keys: senza chiave l'accesso SSH sarebbe impossibile e il difetto si scoprirebbe solo a scheda accesa."
    fi

    # La home la crea useradd -m (0755, con i file di /etc/skel) nel
    # preinst; qui va dichiarata con lo stesso proprietario, altrimenti
    # all'installazione il pacchetto la renderebbe di root (il modo di
    # una cartella gia' esistente invece resta quello di useradd).
    # dropbear rifiuta la chiave se home o .ssh sono scrivibili da altri.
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

# NO_RECOMMENDATIONS = "1" nell'immagine: quello che serve va dichiarato.
# Per ~/wifi: wpa_cli, wpa_passphrase (il PSK senza salvare la password
# in chiaro), ip, systemctl, e od/sort/tr/head/wc/readlink/sed.
RDEPENDS:${PN} += " \
    bash sudo dropbear \
    wpa-supplicant-cli wpa-supplicant-passphrase iproute2-ip systemd \
    coreutils sed \
"
