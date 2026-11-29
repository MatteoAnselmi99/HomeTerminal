# Configurazione e avvio del supplicant per wlan0 (chiavetta USB
# MT7601U).
#
# systemd-networkd non parla WPA: assegna l'indirizzo (qui via DHCP) a
# un link gia' associato, e basta. L'associazione alla rete la fa questo
# servizio: se non parte, wlan0 resta su senza indirizzo e networkd non
# segnala nessun errore.

HOMETERMINAL_WIFIDIR ?= ""

# Il file contiene il PSK: sta fuori dal layer, in crypto/wifi accanto
# alle altre chiavi del progetto. ":True" impone che esista, cosi' la
# build si ferma subito invece di produrre un'immagine che non si collega
# a niente e non dice perche'. Entra anche nell'hash del task: cambiando
# rete, il pacchetto si ricostruisce.
do_install[file-checksums] += "${HOMETERMINAL_WIFIDIR}/wpa_supplicant-wlan0.conf:True"

do_install:append() {
    # Il nome non e' libero: wpa_supplicant@.service lancia
    # "wpa_supplicant -c/etc/wpa_supplicant/wpa_supplicant-%I.conf",
    # con %I il nome dell'istanza (l'interfaccia).
    install -d ${D}${sysconfdir}/wpa_supplicant
    install -m 0600 ${HOMETERMINAL_WIFIDIR}/wpa_supplicant-wlan0.conf \
        ${D}${sysconfdir}/wpa_supplicant/wpa_supplicant-wlan0.conf

    # AVVIO LEGATO ALLA CHIAVETTA, NON AL BOOT.
    # Con il WiFi saldato sulla scheda il servizio si abilita per
    # multi-user.target. Qui e' una chiavetta USB, e quello schema
    # sbaglia in due modi: senza chiavetta all'avvio systemd aspetta 90
    # secondi un wlan0 che non arriva (il servizio fa Requires= sul
    # device); inserita dopo l'avvio, nessuno lancia il supplicant.
    # Messo nei .wants del device di wlan0, invece, parte quando la
    # chiavetta compare e si ferma quando la si toglie.
    #
    # wlan0 e' il nome che il kernel da' alla chiavetta: openembedded-core
    # spegne i nomi "prevedibili" di systemd (NamePolicy vuota in
    # 99-default.link), quindi non diventa wlx<mac>.
    #
    # Il link si crea a mano: SYSTEMD_SERVICE abiliterebbe per
    # multi-user.target (il WantedBy del file di upstream). La recipe di
    # upstream resta com'e': wpa_supplicant.service, la versione D-Bus
    # per i gestori di rete, installato e spento.
    install -d ${D}${sysconfdir}/systemd/system/sys-subsystem-net-devices-wlan0.device.wants
    ln -sf ${systemd_system_unitdir}/wpa_supplicant@.service \
        ${D}${sysconfdir}/systemd/system/sys-subsystem-net-devices-wlan0.device.wants/wpa_supplicant@wlan0.service

    # IL CONTROLLO AL GRUPPO netdev. Il socket di controllo
    # (/run/wpa_supplicant/wlan0) era solo di root: ~/wifi passa da sudo,
    # ma reti e' una finestra della scrivania, che con sudo non si
    # apre. Con GROUP= wpa_supplicant da' cartella e socket al gruppo
    # (0770): utente e' in netdev (utente). Il file in crypto/wifi
    # resta com'e'; la riga si cambia qui.
    sed -i -e 's|^ctrl_interface=.*$|ctrl_interface=DIR=/run/wpa_supplicant GROUP=netdev|' \
        ${D}${sysconfdir}/wpa_supplicant/wpa_supplicant-wlan0.conf
    grep -q '^ctrl_interface=DIR=/run/wpa_supplicant GROUP=netdev$' \
        ${D}${sysconfdir}/wpa_supplicant/wpa_supplicant-wlan0.conf

    # UMask 0077: quando salva (SAVE_CONFIG, da ~/wifi o da reti)
    # wpa_supplicant riscrive il file con un file nuovo, che con la
    # maschera di default (0022) sarebbe leggibile da tutti, chiavi
    # comprese. Cosi' resta 0600.
    install -d ${D}${sysconfdir}/systemd/system/wpa_supplicant@.service.d
    printf '[Service]\nUMask=0077\n' \
        > ${D}${sysconfdir}/systemd/system/wpa_supplicant@.service.d/10-umask.conf
}

# il gruppo del socket di controllo: deve esistere quando wpa_supplicant
# parte (se manca, il controllo non si apre e il servizio si ferma)
inherit useradd
USERADD_PACKAGES = "${PN}"
GROUPADD_PARAM:${PN} = "-r netdev"

FILES:${PN} += " \
    ${sysconfdir}/wpa_supplicant \
    ${sysconfdir}/systemd/system/sys-subsystem-net-devices-wlan0.device.wants \
    ${sysconfdir}/systemd/system/wpa_supplicant@.service.d \
"
CONFFILES:${PN} += "${sysconfdir}/wpa_supplicant/wpa_supplicant-wlan0.conf"
