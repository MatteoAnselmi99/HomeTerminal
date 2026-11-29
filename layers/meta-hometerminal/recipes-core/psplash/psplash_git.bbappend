# HomeTerminal - schermata di avvio sul display.
#
# Qui solo l'immagine e il suo aspetto. QUANDO psplash compare e per
# quanto resta lo decide splash (recipes-core/splash): il
# meccanismo di avvio di questa recipe viene tolto, sotto.
#
# Cosa si vede PRIMA di psplash: l'immagine di U-Boot ("HomeTerminal
# Boot 1.0", recipes-bsp/u-boot), poi durante il kernel nero
# (display-hdmi.cfg: niente logo, console di testo che non prende lo
# schermo finche' nessuno ci scrive). Le scritte del boot vanno solo sulla seriale.

FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# L'immagine: 800x480 esatti, la risoluzione del Raystar RFF700G.
# Sfondo nero e, al centro, la scritta bianca "HomeTerminal System 1.0"
# (40 px), stretta in larghezza del rapporto dei pixel: il pannello e'
# 16:9 fisico (area attiva 154,08 x 85,92 mm) con pixel non quadrati
# (0,193 x 0,179 mm), e cosi' a schermo la scritta torna nelle sue
# proporzioni. La scritta e le misure stanno in files/crea-splash, che
# rigenera il PNG (sul PC di build, con Pillow): per cambiarle si
# modifica lo script, lo si lancia e si ricostruisce l'immagine.
#
# outsuffix=default: produce il pacchetto psplash-default, quello che il
# pacchetto psplash richiede (RDEPENDS, non solo RRECOMMENDS: arriva
# anche con NO_RECOMMENDATIONS).
SPLASH_IMAGES = "file://hometerminal-splash.png;outsuffix=default"

# Solo l'immagine: niente barra di avanzamento (startup-msg e' gia'
# spento di default). Per rimetterla basta togliere questa riga.
# "fullscreen" (gia' nel default) centra l'immagine su tutto lo schermo
# senza lasciare spazio alla barra.
PACKAGECONFIG:remove = "progress-bar"

# Sfondo nero invece del grigio chiaro di Poky: si vede solo se il modo
# video non fosse 800x480 (immagine centrata, bordo intorno), e cosi' si
# confonde con lo schermo spento di prima.
do_configure:prepend() {
    sed -i -e 's/^#define PSPLASH_BACKGROUND_COLOR .*/#define PSPLASH_BACKGROUND_COLOR 0x00,0x00,0x00/' \
        ${S}/psplash-colors.h
}

# Via l'avvio di upstream: la regola udev fb.rules faceva partire
# psplash-start@fb0.service appena compariva /dev/fb0, e
# psplash-systemd.service lo chiudeva appena systemd considerava finito
# il boot. Con il display la schermata compariva in ritardo, sopra un
# login gia' visibile, e spariva subito (prima prova sulla scheda,
# 2026-10-10). Il binario psplash-systemd resta, inutilizzato.
do_install:append() {
    rm -f ${D}${sysconfdir}/udev/rules.d/fb.rules \
          ${D}${systemd_system_unitdir}/psplash-start@.service \
          ${D}${systemd_system_unitdir}/psplash-systemd.service
    # e le cartelle rimaste vuote (il QA rifiuta cartelle installate e
    # non impacchettate): systemd/system, systemd, e /usr/lib se vuota
    rmdir --ignore-fail-on-non-empty ${D}${sysconfdir}/udev/rules.d \
          ${D}${sysconfdir}/udev \
          ${D}${systemd_system_unitdir} \
          ${D}${nonarch_libdir}/systemd \
          ${D}${nonarch_libdir}
}
SYSTEMD_SERVICE:${PN} = ""
