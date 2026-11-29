# Qt6 without a GPU: no OpenGL, EGL or Vulkan, raster painting only.
# linuxfb by default (menu, meteo); wayland for the desktop windows.
PACKAGECONFIG:remove = " \
    gbm gles2 eglfs vulkan xcb \
    glib icu dbus \
    accessibility accessibility-atspi-bridge \
"
PACKAGECONFIG:append = " no-opengl"

QT_QPA_DEFAULT_PLATFORM = "linuxfb"
