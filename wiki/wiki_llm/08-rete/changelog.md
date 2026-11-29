---
status: draft
last_updated: 2026-11-23
phase: coding
related: [08-rete/context.md]
---

# Changelog — 08-rete

## 2026-11-23
- File senza il nome del progetto: `10-lan.network`, `20-wifi.network`, `10-any.conf`,
  `10-umask.conf`, `10-ntp.conf`; recipe `network`, `wifi`; feed opkg della
  macchina `uri-beaglebone-0`.

## 2026-10-24
- Shell `/usr/bin/bash` per gli utenti (dropbear rifiutava `/bin/bash`).

## 2026-10-21
- Socket di wpa_supplicant al gruppo `netdev`, `UMask=0077`.

## 2026-10-10
- Scoperto che nessun nome si risolveva: `DNS=` su eth0; WiFi in DHCP con
  la MT7601U; wait-online `--any`; supplicant legato al device; opkg e
  feed dal PC; NTP con indirizzi numerici.
