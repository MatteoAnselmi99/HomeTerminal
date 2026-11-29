---
status: draft
last_updated: 2026-11-23
phase: coding
related: [08-rete/context.md, 08-rete/changelog.md, 13-wifi-utente/context.md, 14-servizi-casa/context.md]
---

# 08-rete — Ethernet, WiFi, DNS, NTP, SSH, opkg

| | |
|---|---|
| eth0 | statica `192.168.1.50/24`, gateway e DNS `192.168.1.1` (`10-lan.network`, da `HOMETERMINAL_LAN_*`) |
| wlan0 | DHCP, metrica 600 (`20-wifi.network`): col cavo si esce dall'Ethernet |
| DNS | systemd-resolved, `resolv.conf` "non stub": servono `DNS=` o il DHCP |
| wait-online | `--any`: basta un'interfaccia |
| WiFi | MT7601U, `wpa_supplicant@wlan0` legato alla chiavetta, PSK derivato da `crypto/wifi`, controllo al gruppo `netdev`, `UMask=0077` |
| NTP | timesyncd con 4 indirizzi numerici di time.google.com |
| SSH | dropbear `-s -w`: solo chiave, niente root; utente `utente` |
| Pacchetti | ipk/opkg, feed dal PC su `http://192.168.1.4:8000` (`build/serve-feed`) |
| Recipe | `network.bb`, `wifi.bb`, bbappend di wpa-supplicant, dropbear, systemd |
| Stato | Ethernet, SSH, WiFi (associazione e DHCP) **provati sulla scheda**; opkg dalla scheda da provare |

## Vedi

- [context.md](context.md); il manuale, capp. 12, 34 e 35.
