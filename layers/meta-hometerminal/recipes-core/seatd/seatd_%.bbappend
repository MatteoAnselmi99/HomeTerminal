# seatd comes with libseat for Weston, but Weston uses logind: daemon off.
SYSTEMD_AUTO_ENABLE:${PN} = "disable"
