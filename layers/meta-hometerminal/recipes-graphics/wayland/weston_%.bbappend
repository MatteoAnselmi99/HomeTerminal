# Weston for graphical PC mode: no EGL, no Xwayland, shm clients only.
# Patches: desktop icons (0001), keyboard focus on the background and
# Shift+Esc closing any window (0002).
PACKAGECONFIG:remove = "egl vulkan wayland xwayland x11 screenshare shell-fullscreen shell-ivi"

SIMPLECLIENTS = "shm"

FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
SRC_URI += " \
    file://0001-desktop-shell-desktop-icons-on-the-background.patch \
    file://0002-desktop-shell-keyboard-focus-on-the-background-Shift-Esc.patch \
"
