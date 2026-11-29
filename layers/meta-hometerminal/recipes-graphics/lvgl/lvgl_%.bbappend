# Configurazione di LVGL per il display della stazione: vedi
# files/hometerminal-lvgl.cfg. lv-conf.inc unisce i .cfg di SRC_URI al
# defconfig della recipe, in ordine: questo viene per ultimo e vince.
FILESEXTRAPATHS:prepend := "${THISDIR}/files:"
SRC_URI += "file://hometerminal-lvgl.cfg"

# La scoperta delle tastiere (lv_evdev_discovery) apriva un
# /dev/input/eventN solo appena creato, quando udev non gli ha ancora
# dato il gruppo input: una tastiera collegata (o arrivata tardi
# dall'hub all'avvio) a programma gia' partito restava ignorata. La
# patch riprova quando udev cambia i permessi.
SRC_URI += "file://0001-evdev-discovery-also-retry-a-device-on-IN_ATTRIB.patch"

# Se un commit DRM falliva (per esempio un altro programma aveva ancora
# la scheda video), il driver restava per sempre in poll() ad aspettare
# un page flip che non arriva: programma fermo, schermo non aggiornato.
SRC_URI += "file://0002-drm-do-not-wait-forever-after-a-failed-atomic-commit.patch"
