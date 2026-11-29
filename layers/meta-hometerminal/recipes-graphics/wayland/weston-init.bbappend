# weston-init non entra nell'immagine (e' una raccomandazione di weston, e
# l'immagine ha NO_RECOMMENDATIONS; Weston lo avvia pc-grafica), ma
# bitbake lo costruisce lo stesso: senza Xwayland in weston (bbappend
# accanto), anche lui non deve chiederlo.
PACKAGECONFIG:remove = "xwayland"
