# Samba per il file server aperto (servizi): solo smbd con una
# cartella condivisa senza password. Via dalla configurazione di
# meta-networking quello che serve a un server di dominio o di stampa:
#   cups      stampanti condivise
#   ldap      utenti da un server LDAP
#   zeroconf  annuncio con avahi, che nell'immagine non c'e'
# Kerberos MIT (mitkrb5) resta: senza, Samba costruirebbe il suo
# Heimdal, i cui strumenti (compile_et) in compilazione incrociata non
# partono.
PACKAGECONFIG:remove = "cups ldap zeroconf"
# senza LDAP Active Directory non c'e', e configure vuole sentirselo dire;
# niente stampa via IPP senza cups
EXTRA_OECONF += "--without-ads --disable-iprint"

# smbd lo accende e lo spegne l'applicazione File server della scrivania
# (servizi, script applica): all'avvio resta spento finche' non si
# sceglie di accenderlo
SYSTEMD_AUTO_ENABLE:${PN}-base = "disable"

# I moduli: senza Active Directory via quelli che ne hanno bisogno
# (idmap_ad, idmap_adex), e vfs_snapper, che vuole dbus
SAMBA4_IDMAP_MODULES = "idmap_rid,idmap_hash,idmap_tdb2"
SAMBA4_MODULES:append = ",!vfs_snapper"
