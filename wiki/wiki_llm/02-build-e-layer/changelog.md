---
status: draft
last_updated: 2026-11-29
phase: coding
related: [02-build-e-layer/context.md, 06-filesystem/changelog.md]
---

# Changelog — 02-build-e-layer

## 2026-11-29
- Tutti i commenti del layer e di `build/` riscritti in inglese, al massimo
  3 per file e di 3 righe; tolte le docstring degli script Python e i
  commenti dentro i file generati da `applica`. Patch: tolti i commenti
  nelle righe aggiunte, conteggi dei blocchi ricalcolati.
- Layer rinominato `meta-hometerminal`; distro `hometerminal`
  (`conf/distro/hometerminal.conf`), macchina `beaglebone-hometerminal`,
  immagini `hometerminal-image.bb` e `hometerminal-flasher.bb`,
  `boot-hometerminal.bb`, `hometerminal.its`, `hometerminal.wks`, chiave
  `hometerminal-fit-key`, variabili `HOMETERMINAL_*`. Le cartelle delle
  recipe perdono il prefisso (`recipes-meteo/meteo`, `recipes-core/servizi`...).
- Recipe del progetto con `LICENSE = "MIT"` e `LIC_FILES_CHKSUM` sul
  testo comune di openembedded-core (prima `CLOSED`).
- Build senza percorsi assoluti: `bblayers.conf` ricava
  `HOMETERMINAL_TOP` dalla propria posizione, `local.conf` usa
  `${HOMETERMINAL_TOP}/crypto/...`, `init-build-env` e `serve-feed`
  trovano da sé la cartella. Password, feed e rete in
  `build/conf/personale.conf` (fuori da git, `include` in `local.conf`,
  modello `personale.conf.esempio`); `site.conf` fuori da git (modello
  `site.conf.esempio`).
- Repository git: `.gitignore` a elenco di permessi (entra solo ciò che
  è nominato), i sette layer upstream come submodule.
- `bitbake hometerminal-flasher` costruito con tutti i nomi nuovi.

## 2026-11-23
- Recipe rinominate perché i pacchetti sulla scheda non contengano
  il nome del progetto: `hometerminal-meteo_1.0.bb` → `meteo_1.0.bb`, `hometerminal-giochi_1.0.bb`
  → `giochi_1.0.bb`, `hometerminal-reti_1.0.bb` → `reti_1.0.bb`,
  `hometerminal-servizi_1.0.bb` → `servizi_1.0.bb`, `hometerminal-modalita.bb` →
  `modalita.bb`, `hometerminal-pc-grafica.bb` → `pc-grafica.bb`,
  `hometerminal-pc-config.bb` → `pc-config.bb`, `hometerminal-splash.bb` →
  `splash.bb`, `hometerminal-grow-rootfs.bb` → `grow-rootfs.bb`,
  `hometerminal-utente.bb` → `utente.bb`, `hometerminal-wifi.bb` → `wifi.bb`,
  `hometerminal-network.bb` → `network.bb`, `hometerminal-scrivi-emmc_1.0.bb` →
  `scrivi-emmc_1.0.bb`, `packagegroup-hometerminal-pc.bb` → `packagegroup-pc.bb`.
  Cartelle, layer, distro, macchina, immagini invariati.
- `hometerminal-image.bb`: `IMAGE_INSTALL` con i nomi nuovi; `custom.itb`;
  nome del feed della macchina senza il nome del progetto (`IMAGE_PREPROCESS_COMMAND`).
- Copia di prima in `archivio/prima-della-rinomina-2026-11-23.tar.gz`.

## 2026-10-25
- Limiti di parallelismo in `local.conf` (la build di Qt esauriva i 31 GB).
- `hometerminal-flasher.bb`.

## 2026-10-24
- meta-qt6 (ramo 6.12) fra i layer; `qtbase_%.bbappend` senza GL, X11,
  ICU, dbus.

## 2026-10-21
- `pam` fra le feature della distro, `vulkan` tolta; Mesa normale al posto
  di `mesa-pvr`; weechat con gli header Python della scheda.

## 2026-10-10
- `packagegroup-hometerminal-pc` (oggi `packagegroup-pc`), neovim, ranger,
  tree-sitter, unibilium scritti da zero; ipk e opkg; `kernel-modules`;
  `IMAGE_LINGUAS` italiano.
