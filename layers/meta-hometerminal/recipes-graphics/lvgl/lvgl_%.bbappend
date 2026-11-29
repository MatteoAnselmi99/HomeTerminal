# LVGL configured for the station display (now only lvgl-dev, for coding).
FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
SRC_URI += "file://hometerminal-lvgl.cfg"

SRC_URI += "file://0001-evdev-discovery-also-retry-a-device-on-IN_ATTRIB.patch"

SRC_URI += "file://0002-drm-do-not-wait-forever-after-a-failed-atomic-commit.patch"
