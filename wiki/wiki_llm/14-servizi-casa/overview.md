---
status: draft
last_updated: 2026-11-29
phase: coding
related: [14-servizi-casa/context.md, 14-servizi-casa/changelog.md, 08-rete/context.md, 12-modalita-pc/context.md]
---

# 14-servizi-casa — file server, monitor, Pi-hole, firewall

| Finestra | Programma | Dietro |
|---|---|---|
| File server | `/usr/bin/file-server` | Samba, `/srv/condivisa` senza password |
| Monitor | `/usr/bin/monitor` | `monitord` (ARP, utente `monitor` con `CAP_NET_RAW`), vnStat |
| Pi-hole | `/usr/bin/custom-pihole` | `pihole-FTL` 6.8 dai sorgenti, pannello http |
| Firewall | `/usr/bin/firewall` | nftables (`inet hometerminal`), gateway con masquerade, DHCP di networkd |

| | |
|---|---|
| Schema | la finestra scrive `/etc/servizi/<nome>.conf` → `applica@<nome>.path` → `applica <nome>` (root) → `/run/servizi/<nome>.stato` |
| All'avvio | tutto spento finché non lo si accende; poi resta acceso |
| Recipe | `recipes-core/servizi/servizi_1.0.bb`, `recipes-pihole/`, `samba_%.bbappend` |
| Stato | **provato sul PC**; sulla scheda prova 19 |

## Vedi

- [context.md](context.md); il manuale, capp. 19 e 36-39.
