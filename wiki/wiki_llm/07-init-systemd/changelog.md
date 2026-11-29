---
status: draft
last_updated: 2026-11-29
phase: coding
related: [07-init-systemd/context.md, 06-filesystem/changelog.md]
---

# Changelog — 07-init-systemd

## 2026-11-29
- psplash mostra "HomeTerminal System 1.0", bianca al centro su sfondo
  nero (`crea-splash` senza foto di partenza).

## 2026-11-23
- Unità e preset senza il nome del progetto: `splash.service`, `grow-rootfs.service`,
  `menu.target`..., `10-custom.preset`, `logind.conf.d/custom.conf`,
  `70-drm.rules`, `71-niente-mouse.rules`.

## 2026-10-26
- `71-hometerminal-niente-mouse.rules`: libinput ignora i puntatori.

## 2026-10-24
- Weston: `Restart=on-success` e `After=getty@tty1` (il ciclo
  login/nero); menu e meteo aspettano `dev-fb0.device`; psplash resta
  finché udev non ha preparato `/dev/fb0`.

## 2026-10-13
- `70-hometerminal-drm.rules` e attesa dei dispositivi (il menu partiva prima
  di udev); `PartOf=` e ordine fra i servizi del display.

## 2026-10-12
- Target delle modalità, preset contro `getty@tty1`, `NAutoVTs=0`.

## 2026-10-10
- `hometerminal-splash` al posto dell'avvio di upstream di psplash; timesyncd
  acceso; `wpa_supplicant@wlan0` legato al device; wait-online `--any`.
