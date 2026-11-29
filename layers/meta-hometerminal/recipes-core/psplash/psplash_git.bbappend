# psplash: only the image and its look; when it shows is decided by the
# splash recipe, so the upstream start-up (udev rule, units) is removed.
FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SPLASH_IMAGES = "file://hometerminal-splash.png;outsuffix=default"

PACKAGECONFIG:remove = "progress-bar"

do_configure:prepend() {
    sed -i -e 's/^#define PSPLASH_BACKGROUND_COLOR .*/#define PSPLASH_BACKGROUND_COLOR 0x00,0x00,0x00/' \
        ${S}/psplash-colors.h
}

do_install:append() {
    rm -f ${D}${sysconfdir}/udev/rules.d/fb.rules \
          ${D}${systemd_system_unitdir}/psplash-start@.service \
          ${D}${systemd_system_unitdir}/psplash-systemd.service
    rmdir --ignore-fail-on-non-empty ${D}${sysconfdir}/udev/rules.d \
          ${D}${sysconfdir}/udev \
          ${D}${systemd_system_unitdir} \
          ${D}${nonarch_libdir}/systemd \
          ${D}${nonarch_libdir}
}
SYSTEMD_SERVICE:${PN} = ""
