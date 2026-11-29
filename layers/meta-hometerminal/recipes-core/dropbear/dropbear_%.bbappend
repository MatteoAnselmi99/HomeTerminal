# L'autenticazione a password su SSH va spenta.
#
# Le immagini di questo progetto hanno empty-root-password, che sulla
# seriale e' comodo e innocuo - chi ci arriva ha gia' la scheda in mano.
# Sulla rete no: aprire la porta 22 con quella impostazione significa
# offrire una shell di root senza password a chiunque sia sulla LAN.
#
# Il file sostituisce quello della recipe base: solo chiave (-s) e
# niente root (-w); si entra come l'utente creato dalla recipe utente. Il perche'
# e' scritto dentro il file.
FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
SRC_URI += "file://dropbear.default"

do_install:append() {
    install -m 0644 ${UNPACKDIR}/dropbear.default ${D}${sysconfdir}/default/dropbear
}
