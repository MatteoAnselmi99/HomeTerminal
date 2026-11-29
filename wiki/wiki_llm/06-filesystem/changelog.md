---
status: draft
last_updated: 2026-11-29
phase: coding
related: [06-filesystem/context.md, 02-build-e-layer/changelog.md]
---

# Changelog — 06-filesystem

## 2026-11-29
- L'utente della scheda si chiama `utente` (`HOMETERMINAL_UTENTE`), con
  home `/home/utente`; l'hash della sua password sta in
  `build/conf/personale.conf`.

## 2026-11-23 — niente nome del progetto nei nomi

Scelta dell'utente: solo ciò che va sulla scheda; "custom" dove il nome
resterebbe vuoto o in conflitto.

| Prima | Dopo |
|---|---|
| pacchetti `hometerminal-*`, `packagegroup-hometerminal-pc(-*)` | stessi nomi senza `hometerminal-` (`meteo`, `giochi`, `reti`, `servizi`, `modalita`, `pc-grafica`, `pc-config`, `splash`, `grow-rootfs`, `utente`, `wifi`, `network`, `scrivi-emmc`), `packagegroup-pc(-*)` |
| `/usr/bin/hometerminal-{menu,meteo,meteo-imposta,giochi,invaders,tetris,pacman,pong,reti,file-server,monitor,firewall}` | `/usr/bin/{menu,meteo,meteo-imposta,giochi,invaders,tetris,pacman,pong,reti,file-server,monitor,firewall}` |
| `/usr/bin/hometerminal-pihole` | `/usr/bin/custom-pihole` |
| `/usr/sbin/hometerminal-monitord`, `hometerminal-onda` (flasher) | `/usr/sbin/monitord`, `onda` |
| `/usr/libexec/hometerminal-{splash,grow-rootfs,modalita,pc-grafica,servizi,flasher}` | `/usr/libexec/{splash,grow-rootfs,modalita,pc-grafica,servizi,flasher}` |
| unità `hometerminal-*.target`, `hometerminal-*.service`, `hometerminal-applica@.*` | `menu.target`, `meteo.service`, `applica@.path`... |
| `/etc/hometerminal-meteo.conf`, `/etc/hometerminal-servizi/` | `/etc/meteo.conf`, `/etc/servizi/` |
| `/etc/pam.d/hometerminal-pc-grafica`, `/etc/profile.d/hometerminal-{pc,wifi}.sh`, `/etc/sudoers.d/10-hometerminal-sudo` | `/etc/pam.d/pc-grafica`, `/etc/profile.d/{pc,wifi}.sh`, `/etc/sudoers.d/10-sudo` |
| `logind.conf.d/hometerminal.conf`, `10-hometerminal.preset` | `logind.conf.d/custom.conf`, `10-custom.preset` |
| `10-hometerminal-lan.network`, `20-hometerminal-wifi.network`, drop-in `10-hometerminal-{any,umask,ntp}.conf`, `50-hometerminal-firewall.conf` | `10-lan.network`, `20-wifi.network`, `10-{any,umask,ntp}.conf`, `50-firewall.conf` |
| `70-hometerminal-drm.rules`, `71-hometerminal-niente-mouse.rules`, `tmpfiles.d/hometerminal-servizi.conf` | `70-drm.rules`, `71-niente-mouse.rules`, `tmpfiles.d/servizi.conf` |
| `/usr/share/hometerminal-{meteo,pc-grafica,flasher}` | `/usr/share/{meteo,pc-grafica,flasher}` |
| `/run/hometerminal-{servizi,monitor}`, `/var/lib/hometerminal-{servizi,monitor,grow-rootfs}` | `/run/{servizi,monitor}`, `/var/lib/{servizi,monitor,grow-rootfs}` |
| `~/.config/hometerminal-meteo.conf`, `~/.cache/hometerminal-meteo/`, `~/.local/share/hometerminal-giochi/` | `~/.config/meteo.conf`, `~/.cache/meteo/`, `~/.local/share/giochi/` |
| utente `hometerminal-monitor` | `monitor` |
| `hometerminal.itb` (FAT di boot) | `custom.itb` |
| feed opkg `uri-beaglebone_hometerminal-0` | `uri-beaglebone-0` |

Il nome del progetto resta solo nei contenuti (non sono nomi di file): `ID=hometerminal`
in os-release, il nome della macchina in `/etc/hostname`, la tabella
nftables `inet hometerminal`, le architetture di opkg.

## 2026-10-24
- Shell degli utenti `/usr/bin/bash` (con usrmerge `/etc/shells` non ha
  `/bin/bash`: dropbear rifiutava utente).

## 2026-10-21
- `pam` nella distro: login, sudo, su, dropbear passano da `/etc/pam.d`.

## 2026-10-11
- Utente **utente** (sostituisce la chiave SSH di root); root solo dalla
  seriale.

## 2026-10-10
- Modalità PC: packagegroup per argomento, italiano, zram, man page,
  sudo per il gruppo `sudo`, bash per root.
