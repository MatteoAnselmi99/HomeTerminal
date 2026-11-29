---
status: draft
last_updated: 2026-11-29
phase: coding
related: [07-init-systemd/context.md, 07-init-systemd/changelog.md, 09-modalita-e-menu/context.md, 06-filesystem/context.md]
---

# 07-init-systemd — init, servizi, udev

| | |
|---|---|
| Init | **systemd 259.5** (niente sysvinit), logind, udev, networkd, resolved, timesyncd |
| All'avvio | `splash.service` (psplash), `grow-rootfs.service` (una volta), `menu.target` (la modalità di partenza), `applica@*.service/.path` (server), rete, dropbear.socket, zram, cron, at, sysstat, vnstat |
| Spenti di proposito | `getty@tty1` (riserva della modalità PC), gpm, seatd, smartd, `wpa_supplicant.service`, smb, pihole-FTL, monitord (li accende `applica`) |
| Legati al device | `wpa_supplicant@wlan0` parte con la chiavetta |
| Preset | `10-custom.preset` (`disable getty@.service`), `98-<pacchetto>.preset` dalle recipe |
| udev | `70-drm.rules` (unità `dev-fb0.device`, `dev-dri-card0.device`), `71-niente-mouse.rules` |
| logind | `NAutoVTs=0` (`logind.conf.d/custom.conf`); riserva su tty6 |
| Stato | **provato sulla scheda** nell'impianto; nomi generici costruiti e provati sul PC; psplash nero del 2026-11-29 costruito |

## Vedi

- [context.md](context.md); le modalità in
  [09-modalita-e-menu](../09-modalita-e-menu/context.md).
