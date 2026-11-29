# HomeTerminal: Qt6 per menu, meteo e reti (dal 2026-10-24, al posto di
# LVGL), senza GPU. L'SGX530 non e' usabile (wiki, 17-trappole): tutto si
# disegna con la CPU (QPainter, Qt Widgets), niente OpenGL.
#
#   via gbm gles2 eglfs   con DISTRO_FEATURES "opengl" meta-qt6 sceglierebbe
#                         EGL e GLES da mesa: inutili senza GPU
#   via xcb               niente X11 (poky lo ha fra le DISTRO_FEATURES, ma
#                         sulla scheda non c'e')
#   via glib icu dbus     dipendenze grosse che a questi programmi non
#                         servono (ICU da sola sono 30 MB di dati)
#   via accessibility*    lettori di schermo: niente, e atspi tira dbus
#   no-opengl             Qt senza nessun backend GL
#   restano               linuxfb (menu e meteo sul display, /dev/fb0),
#                         wayland (reti nella scrivania Weston),
#                         libinput + xkbcommon + udev (tastiere, anche
#                         collegate dopo), fontconfig e harfbuzz (Roboto),
#                         openssl (Open-Meteo e' solo https), png, widgets
PACKAGECONFIG:remove = " \
    gbm gles2 eglfs vulkan xcb \
    glib icu dbus \
    accessibility accessibility-atspi-bridge \
"
PACKAGECONFIG:append = " no-opengl"

# Con wayland fra le DISTRO_FEATURES il predefinito sarebbe wayland-egl.
# I programmi del display scelgono comunque il loro (-platform).
QT_QPA_DEFAULT_PLATFORM = "linuxfb"
