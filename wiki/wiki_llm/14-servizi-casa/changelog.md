---
status: draft
last_updated: 2026-11-29
phase: coding
related: [14-servizi-casa/context.md]
---

# Changelog — 14-servizi-casa

## 2026-11-29
- La tabella di nftables si chiama `inet hometerminal`; Samba si
  presenta come "HomeTerminal (BeagleBone)".

## 2026-11-23
- Nomi: `servizi` (recipe), `/etc/servizi`, `/run/servizi`,
  `/var/lib/servizi`, `/usr/libexec/servizi/applica`, `applica@.service/.path`,
  `monitord` (utente `monitor`, `/run/monitor`, `/var/lib/monitor`),
  `file-server`, `monitor`, **`custom-pihole`** (`pihole` è il comando di
  Pi-hole), `firewall`, `50-firewall.conf`, `tmpfiles.d/servizi.conf`.

## 2026-10-26
- Finestre solo tastiera (fuoco visibile); NTP di FTL spento davvero.

## 2026-10-25
- I quattro server: finestre Qt6 (libreria `pannello`), script `applica`,
  `monitord`, Pi-hole dai sorgenti, Samba senza stampa/LDAP/avahi.
