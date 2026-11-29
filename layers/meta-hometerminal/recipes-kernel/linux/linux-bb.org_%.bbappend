# linux-bb.org 6.12 (bb.org_defconfig) with the Rev D HDMI patches (purple
# column, bottom line), plus MT7601U and tilcdc fixes, and two fragments.
# Never put a defconfig file in files/: it would replace bb.org_defconfig.
COMPATIBLE_MACHINE:append = "|beaglebone-hometerminal"

FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI += " \
    file://no-dht11.cfg     \
    file://display-hdmi.cfg \
"

SRC_URI += " \
    file://0001-drm-tilcdc-inverted-pixel-clock-for-the-ITE-IT6612x-.patch \
    file://0002-drm-bridge-it66121-DE-sync-generator-and-DVI-mode-fr.patch \
    file://0003-ARM-dts-am335x-boneblack-ite-hdmi-IT66122-generates-.patch \
"

SRC_URI += " \
    file://0004-wifi-mt7601u-no-WARN-for-out-of-range-EEPROM-power-v.patch \
"

SRC_URI += " \
    file://0005-drm-tilcdc-no-atomic-shutdown-when-the-probe-is-defe.patch \
"

KERNEL_CONFIG_FRAGMENTS += "      \
    ${UNPACKDIR}/no-dht11.cfg     \
    ${UNPACKDIR}/display-hdmi.cfg \
"
