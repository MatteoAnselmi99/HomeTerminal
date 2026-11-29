# gpm (il mouse sulla console testuale) entra nell'immagine solo perche'
# links e' linkato a libgpm, che sta nello stesso pacchetto del demone.
#
# Il demone resta installato ma spento: gpm.service apre
# /dev/input/mice, che con questo kernel non esiste (bb.org_defconfig
# non ha CONFIG_INPUT_MOUSEDEV), e fallirebbe a ogni avvio. Senza
# display, del resto, non c'e' nessuna console su cui usare il mouse.
SYSTEMD_AUTO_ENABLE:${PN} = "disable"
