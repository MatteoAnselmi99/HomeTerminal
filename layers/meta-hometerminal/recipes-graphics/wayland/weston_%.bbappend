# Weston per la modalita' PC grafica (pc-grafica): solo quello che
# serve su una scheda senza GPU usabile, con il disegno in CPU (pixman).
#   egl         il renderer OpenGL: la SGX530 non ha driver con questo
#               kernel; Weston resta con pixman
#   vulkan      idem (e la feature e' tolta dalla distro)
#   wayland     Weston dentro un altro Weston: non serve
#   xwayland    i programmi X11 dentro Weston: tirerebbe Xwayland e
#               le librerie X
#   x11         Weston dentro X11 (x11-backend.so): non serve
#   screenshare, shell-fullscreen, shell-ivi: non usati
# Restano: kms (DRM), systemd (sessione e systemd-notify.so), clients
# (weston-terminal), shell-desktop, shell-kiosk, image-jpeg.
PACKAGECONFIG:remove = "egl vulkan wayland xwayland x11 screenshare shell-fullscreen shell-ivi"

# Fra i client semplici solo quello a memoria condivisa: gli altri
# vogliono EGL.
SIMPLECLIENTS = "shm"

# Scrivania da usare con la sola tastiera (2026-10-25), vedi
# la wiki del progetto (12-modalita-pc):
#   0001  weston-desktop-shell disegna sullo sfondo le sezioni
#         [desktop-launcher] di weston.ini; le frecce scelgono l'icona,
#         Ctrl+Invio lancia
#   0002  la shell da' la tastiera allo sfondo quando nessuna finestra
#         ce l'ha (se no le frecce non arriverebbero alle icone);
#         Maiusc+Esc chiude la finestra
FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
SRC_URI += " \
    file://0001-desktop-shell-desktop-icons-on-the-background.patch \
    file://0002-desktop-shell-keyboard-focus-on-the-background-Shift-Esc.patch \
"
