# La demo di LVGL (lvglsim: widgets in presentazione automatica) con la
# stessa configurazione della libreria (files/hometerminal-lvgl.cfg: 16 bit,
# NEON) e in piu' il contatore di FPS e CPU (files/hometerminal-lvgl-demo.cfg).
# La demo non usa la libreria condivisa: compila una sua copia di LVGL.
FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
SRC_URI += " \
    file://hometerminal-lvgl.cfg \
    file://hometerminal-lvgl-demo.cfg \
"
