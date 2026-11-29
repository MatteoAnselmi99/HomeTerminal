# Samba for the open file server: smbd only, no printing, LDAP or avahi.
# The service starts disabled; applica switches it on.
PACKAGECONFIG:remove = "cups ldap zeroconf"
EXTRA_OECONF += "--without-ads --disable-iprint"

SYSTEMD_AUTO_ENABLE:${PN}-base = "disable"

SAMBA4_IDMAP_MODULES = "idmap_rid,idmap_hash,idmap_tdb2"
SAMBA4_MODULES:append = ",!vfs_snapper"
