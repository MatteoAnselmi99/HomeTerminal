# Bbappend per il kernel attivo: linux-bb.org (default del profilo BSP
# bb_org-6_12 della macchina beaglebone, versione vincolata a 6.12.%).
#
# Base di configurazione: bb.org_defconfig, il defconfig ufficiale
# BeagleBoard.org fornito dalla recipe. NON viene sostituito.
#
# Questo bbappend aggiunge due fragment (piu' sotto le patch):
#   1. files/no-dht11.cfg     - disabilita il driver DHT11
#   2. files/display-hdmi.cfg - la catena video per il display HDMI
#                               della Rev D (tilcdc + IT66122 + fbcon)
#
# ============================================================
# ATTENZIONE - MAI creare un file chiamato esattamente "defconfig"
# dentro files/.
#
# ti-kernel.inc dichiara KERNEL_DEFCONFIG ?= "file://defconfig": con
# FILESEXTRAPATHS che punta a files/, un file con quel nome verrebbe
# trovato per primo e OSCUREREBBE bb.org_defconfig della recipe. Il
# kernel verrebbe costruito da "allnoconfig", con un data abort
# all'avvio:
#
#   Starting kernel ...
#   data abort
#   pc : [<80008030>]   <- header zImage eseguito come se fosse codice
#
# I fragment di configurazione (*.cfg) sono invece sicuri: hanno nomi
# propri e non collidono con nulla che la recipe si aspetti.
# ============================================================

COMPATIBLE_MACHINE:append = "|beaglebone-hometerminal"

FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI += " \
    file://no-dht11.cfg     \
    file://display-hdmi.cfg \
"

# ============================================================
# PATCH PER L'HDMI DELLA REV D (chip ITE IT66122)
#
# Senza, sul display Raystar compaiono una colonna viola a sinistra e
# una riga bianca in basso: e' il problema noto "purple line" delle
# Rev D (thread del forum BeagleBoard "BBB RevD (and Industrial)
# IT66122 issues"). Upstream non c'e' ancora una soluzione (tilcdc e'
# in riscrittura, e sui 7.0-rc l'HDMI di queste schede e' rotto del
# tutto); queste sono riprese dalle patch del thread che lo risolvono,
# ridotte all'essenziale:
#   0001  tilcdc: per il bridge ITE clock dei pixel invertito e sync
#         sul fronte di DE, come gia' per il TDA998x delle Rev C
#   0002  it66121: il chip rigenera DE e sync dai fronti dei sync
#         (pattern generator, registri 0x90-0xB1) e puo' uscire in DVI;
#         tutto attivato da proprieta' del device tree, e ogni modeset
#         scrive in dmesg una riga "DE gen: ..." con modo e valori
#   0003  device tree della Rev D: attiva generate-de, generate-sync,
#         force-dvi con i valori del thread
# Dettagli e storia nella wiki del progetto (05-kernel, 17-trappole).
# ============================================================
SRC_URI += " \
    file://0001-drm-tilcdc-inverted-pixel-clock-for-the-ITE-IT6612x-.patch \
    file://0002-drm-bridge-it66121-DE-sync-generator-and-DVI-mode-fr.patch \
    file://0003-ARM-dts-am335x-boneblack-ite-hdmi-IT66122-generates-.patch \
"

# ============================================================
# PATCH PER LA CHIAVETTA WIFI MT7601U
#
#   0004  la EEPROM della chiavetta ha valori di potenza per velocita'
#         che usano piu' dei 6 bit previsti: il driver tiene i 6 bit
#         bassi ma con WARN_ON stampa ~14 tracce dello stack a ogni
#         probe (sulla seriale, sopra il login) e marca il kernel
#         "tainted". La patch lascia una sola riga di avviso.
# ============================================================
SRC_URI += " \
    file://0004-wifi-mt7601u-no-WARN-for-out-of-range-EEPROM-power-v.patch \
"

# ============================================================
# PATCH PER TILCDC AL PRIMO PROBE (2026-10-25)
#
#   0005  il primo probe di tilcdc si rinvia (il bridge IT66122 su I2C0
#         arriva dopo) e nello smontaggio drm_atomic_helper_shutdown()
#         trova il CRTC senza stato: un WARN_ON (traccia dello stack,
#         kernel "tainted", nascosta da quiet) e "*ERROR* Disabling all
#         crtc's during unload failed with -12" sulla seriale. La patch
#         lo chiama solo se il device era registrato; l'LCDC e' gia'
#         spento da tilcdc_crtc_shutdown().
# ============================================================
SRC_URI += " \
    file://0005-drm-tilcdc-no-atomic-shutdown-when-the-probe-is-defe.patch \
"

# Niente logo del kernel (display-hdmi.cfg): dal 2026-10-24 al
# 2026-10-25 qui c'era la foto di psplash al posto del pinguino, tolta.

# setup-defconfig.inc si aspetta il path assoluto dei fragment.
KERNEL_CONFIG_FRAGMENTS += "      \
    ${UNPACKDIR}/no-dht11.cfg     \
    ${UNPACKDIR}/display-hdmi.cfg \
"

# Aggiungere per abilitare dtb overlays
# KERNEL_DTC_FLAGS += "-@ "
