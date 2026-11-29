FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

inherit uboot-config
inherit uboot-sign

# I .cfg in SRC_URI vengono fusi nel .config da merge_config.sh (vedi
# find_cfgs() in cml1.bbclass), anche senza UBOOT_KCONFIG_FRAGMENTS.
SRC_URI += "                        \
    file://enable-bootscr.cfg       \
    file://enable-fit-verify.cfg    \
    file://hometerminal-menu-avvio.cfg    \
"

UBOOT_KCONFIG_FRAGMENTS += "        \
    enable-bootscr.cfg              \
    enable-fit-verify.cfg           \
    hometerminal-menu-avvio.cfg           \
"

# uboot-sign inserisce la chiave PUBBLICA hometerminal-fit-key in u-boot.dtb e
# controlla con fit_check_sign che un FIT firmato passi. Ma u-boot.dtb
# a runtime non si usa: la chiave nei device tree veri la mette il
# blocco qui sotto. La chiave privata resta fuori dal layer
# (HOMETERMINAL_FIT_SIGN_KEYDIR in local.conf) e non entra mai in un'immagine.
UBOOT_SIGN_ENABLE = "1"
UBOOT_SIGN_KEYDIR ?= "${HOMETERMINAL_FIT_SIGN_KEYDIR}"
UBOOT_SIGN_KEYNAME = "hometerminal-fit-key"

# ============================================================
# LA CHIAVE PUBBLICA NEI DEVICE TREE DI U-BOOT.IMG
#
# Con CONFIG_SPL_LOAD_FIT u-boot.img e' un FIT con un device tree per
# ogni scheda di CONFIG_OF_LIST (11, compilati in arch/arm/dts/), e MLO
# passa a U-Boot quello scelto da board_fit_config_name_match()
# (board/ti/am335x/board.c): am335x-boneblack per la BBB, Rev D
# compresa. uboot-sign rilancia make con EXT_DTB=u-boot.dtb-signed, ma
# la regola di u-boot.img non usa EXT_DTB: fino al 2026-10-24 nessuno
# dei dtb usati a runtime aveva la chiave, e bootm controllava solo gli
# hash ("Verifying Hash Integrity ... OK", senza rsa2048).
#
# Qui la chiave diventa arch/arm/dts/hometerminal-fit-key.dtsi, generato in
# do_configure come fa uboot-sign (mkimage -f auto-conf -K su un dtb
# vuoto, poi dtc lo riscrive in sorgente), e CONFIG_DEVICE_TREE_INCLUDES
# (enable-fit-verify.cfg) lo fa includere in OGNI device tree che U-Boot
# compila: anche se MLO scegliesse un altro dtb (EEPROM illeggibile:
# il default am335x-evm) la chiave c'e'. required = "conf": bootm e
# "source file.itb#conf-1" rifiutano un FIT senza una firma valida
# della configurazione.
#
# Senza file-checksums nell'hash del task entrerebbe il percorso della
# chiave, non il contenuto: cambiandola, U-Boot verrebbe ripreso da
# sstate con quella vecchia. Il .crt cambia insieme al .key.
# ============================================================
do_configure[file-checksums] += "${UBOOT_SIGN_KEYDIR}/${UBOOT_SIGN_KEYNAME}.crt:True"

hometerminal_chiave_dtsi() {
    if [ ! -f "${UBOOT_SIGN_KEYDIR}/${UBOOT_SIGN_KEYNAME}.crt" ]; then
        bbfatal "manca ${UBOOT_SIGN_KEYDIR}/${UBOOT_SIGN_KEYNAME}.crt (HOMETERMINAL_FIT_SIGN_KEYDIR in local.conf)"
    fi
    rm -rf ${WORKDIR}/hometerminal-chiave
    mkdir -p ${WORKDIR}/hometerminal-chiave

    printf '/dts-v1/;\n/ {\n};\n' | \
        dtc -I dts -O dtb -o ${WORKDIR}/hometerminal-chiave/chiave.dtb -
    ${UBOOT_MKIMAGE_SIGN} \
        -f auto-conf \
        -k "${UBOOT_SIGN_KEYDIR}" \
        -g "${UBOOT_SIGN_KEYNAME}" \
        -o "${FIT_HASH_ALG},${FIT_SIGN_ALG}" \
        -K ${WORKDIR}/hometerminal-chiave/chiave.dtb \
        -d /dev/null \
        -r ${WORKDIR}/hometerminal-chiave/vuoto.itb

    richiesta=$(fdtget ${WORKDIR}/hometerminal-chiave/chiave.dtb \
        /signature/key-${UBOOT_SIGN_KEYNAME} required)
    if [ "$richiesta" != "conf" ]; then
        bbfatal "chiave ${UBOOT_SIGN_KEYNAME} senza required = conf"
    fi

    # Il dtb diventa sorgente; via la riga /dts-v1/, che sta gia' nel
    # .dts che lo include. Due passi e non una pipe: senza pipefail un
    # dtc fallito lascerebbe un .dtsi vuoto, cioe' di nuovo U-Boot senza
    # chiave e senza errori.
    dtc -I dtb -O dts -o ${WORKDIR}/hometerminal-chiave/chiave.dts \
        ${WORKDIR}/hometerminal-chiave/chiave.dtb
    sed '/^\/dts-v1\/;/d' ${WORKDIR}/hometerminal-chiave/chiave.dts \
        > ${S}/arch/arm/dts/hometerminal-fit-key.dtsi
    grep -q "key-${UBOOT_SIGN_KEYNAME}" ${S}/arch/arm/dts/hometerminal-fit-key.dtsi || \
        bbfatal "hometerminal-fit-key.dtsi senza la chiave ${UBOOT_SIGN_KEYNAME}"
}

# ============================================================
# IMMAGINE DI AVVIO SUL DISPLAY GIA' DA U-BOOT
#
# 0001  board/ti/am335x/hometerminal_splash.c: accende l'uscita LCD e il
#       bridge HDMI IT66122 della Rev D con gli stessi valori che usa
#       Linux per il Raystar 800x480 (U-Boot non ha un driver per
#       l'IT66122) e ci mostra l'immagine qui sotto, da
#       board_late_init(), circa un secondo dopo l'accensione. Il
#       framebuffer resta riservato per Linux (memreserve nel device
#       tree) finche' tilcdc non riprogramma l'LCDC.
# hometerminal_splash.rgb565.gz
#       l'immagine, 800x480 RGB565 grezzo in gzip: sfondo nero con la
#       scritta bianca "HomeTerminal Boot 1.0" al centro. La fa
#       files/crea-splash-uboot (sul PC, con Pillow;
#       files/hometerminal-boot.png per guardarla); finisce dentro
#       u-boot.img (circa 7 KB). unpack=0: senza, bitbake la
#       decomprimerebbe da se'.
# Dettagli nella wiki del progetto (04-boot).
# ============================================================
SRC_URI += " \
    file://0001-board-ti-am335x-HomeTerminal-boot-splash-on-the-Rev-D-HDMI.patch \
    file://hometerminal_splash.rgb565.gz;unpack=0 \
"

# ============================================================
# IL MENU DI AVVIO CON CTRL+C (2026-10-26)
#
# Ctrl+C dalla tastiera USB (o dalla seriale) nei 2 secondi dopo l'accensione
# della USB apre un menu sul display (avvio normale, dalla microSD, dalla
# eMMC, con i messaggi del kernel, riavvio, riga di comando). Senza
# Ctrl+C avvia come prima e sul display resta l'immagine.
#
# hometerminal-menu-avvio.cfg
#       USB_KEYBOARD con la coda di interrupt (con MUSB il polling
#       normale blocca ogni lettura fino a 1 s: submit_int_msg aspetta
#       il pacchetto), FN_KEYS per le frecce; CONSOLE_MUX e la console
#       nell'ambiente (stdin seriale+tastiera, stdout seriale e, nel
#       menu, il display); VIDEO con il font 12x22 (66x21 caratteri su
#       800x480), ANSI per bootmenu, niente logo; bootmenu senza la sua
#       voce inglese "U-Boot console"; bootdelay -2 (niente conto alla
#       rovescia di U-Boot: lo fa sleep in bootcmd, che si ferma solo
#       con Ctrl+C) e bootcmd "run hometerminal_bootcmd".
# am335x.env
#       l'ambiente del menu (hometerminal_bootcmd, hometerminal_menu, le voci
#       bootmenu_N): U-Boot lo prende da board/ti/am335x/ da se'
#       (CONFIG_SYS_BOARD.env) e lo unisce a quello di am335x_evm.h.
# 0001  (sopra) anche hometerminal_video: il framebuffer dello splash come
#       dispositivo video, aperto solo quando stdout nomina vidconsole.
# 0002  bootmenu: titolo "HomeTerminal Boot 1.0", la voce di uscita ("0. Riga di
#       comando di U-Boot") e la riga dei tasti in italiano.
# Costo: usb start a ogni avvio, circa 1-2 s in piu' (l'hub).
# ============================================================
SRC_URI += " \
    file://0002-cmd-bootmenu-HomeTerminal-title-exit-entry-and-help-in-Italian.patch \
    file://am335x.env \
"

# ============================================================
# MICROSD PRIMA DELLA EMMC, GIA' IN MLO (2026-11-23)
#
# Per riscrivere una scheda gia' scritta senza premere S2: la ROM legge
# l'MLO della eMMC, ma questo carica U-Boot prima dalla microSD. Una
# microSD con il suo u-boot.img (il flasher) parte cosi' tutta da se',
# U-Boot, ambiente e chiave compresi; senza microSD, o con una senza
# U-Boot, si passa alla eMMC come prima.
#
# 0003  board/ti/am335x/board.c: board_boot_order() di MLO, MMC1 (la
#       microSD) prima di MMC2 (la eMMC) quando la ROM e' partita dalla
#       eMMC; da qualunque altro avvio l'ordine resta quello di sempre.
# microsd-prima.cfg
#       SPL_RAW_IMAGE_SUPPORT spento: con quello acceso MLO prende per un
#       U-Boot senza intestazione qualunque dato trovi dove andrebbe
#       u-boot.img (384 KiB) e ci salta dentro, e una microSD delle foto
#       bloccherebbe l'avvio. Il nostro u-boot.img e' un FIT e non ne ha
#       bisogno. SPL_OS_BOOT (Falcon, il kernel direttamente da MLO) mai
#       usato (senza boot_os=yes nell'ambiente MLO passa sempre a U-Boot):
#       spento libera spazio in MLO, che aveva 136 byte di margine sui
#       108 KiB di CONFIG_SPL_MAX_SIZE.
# Dettagli nella wiki del progetto (04-boot).
# ============================================================
SRC_URI += " \
    file://0003-board-ti-am335x-SPL-loads-U-Boot-from-the-microSD-first.patch \
    file://microsd-prima.cfg \
"
UBOOT_KCONFIG_FRAGMENTS += "microsd-prima.cfg"

# Un solo prepend per tutto: due prepend dello stesso task non girano
# nell'ordine scritto (wiki, 17-trappole).
do_configure:prepend() {
    install -m 0644 ${UNPACKDIR}/hometerminal_splash.rgb565.gz ${S}/board/ti/am335x/
    install -m 0644 ${UNPACKDIR}/am335x.env ${S}/board/ti/am335x/
    hometerminal_chiave_dtsi
}
