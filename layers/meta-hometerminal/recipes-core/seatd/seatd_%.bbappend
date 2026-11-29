# seatd arriva con libseat, che Weston usa; ma Weston prende scheda video
# e tastiera da logind (LIBSEAT_BACKEND=logind in pc-grafica), e il
# demone non serve. Non basta "disable" in un preset: la recipe lo
# abilita da se', e il preset-all dell'immagine gira in modo enable-only.
SYSTEMD_AUTO_ENABLE:${PN} = "disable"
