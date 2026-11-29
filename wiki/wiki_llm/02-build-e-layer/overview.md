---
status: draft
last_updated: 2026-11-29
phase: coding
related: [02-build-e-layer/context.md, 02-build-e-layer/changelog.md, 03-partizioni/context.md, 17-trappole/context.md, 18-comandi/context.md]
---

# 02-build-e-layer — Yocto, layer, distro, macchina, immagini

| | |
|---|---|
| Yocto | **wrynose** (bitbake 2.18); layer upstream agli stessi commit di un progetto precedente, più meta-qt6 6.12 |
| Layer del progetto | `layers/meta-hometerminal` (priorità 6) |
| Distro | `hometerminal` su poky: systemd, usrmerge, `pam`, ipk/opkg; via bluetooth, wifi, nfc, 3g, zeroconf, nfs, vulkan |
| Macchina | `beaglebone-hometerminal` su `beaglebone`: zImage, device tree Rev D (`HOMETERMINAL_DTB_NAME`), GL da Mesa normale |
| Immagini | `hometerminal-image` (3700 pacchetti circa, 245 MB `.wic.xz`), `hometerminal-flasher` |
| Build | `. build/init-build-env` e **`bitbake hometerminal-flasher`** |
| Configurazione locale | `build/conf/local.conf` (in git): macchina, distro, cartelle delle chiavi `HOMETERMINAL_*`, limiti di parallelismo per Qt; `build/conf/personale.conf` (fuori da git): password, rete, feed |

## In breve

- `NO_RECOMMENDATIONS = "1"`: ogni pacchetto va nominato.
- Segreti in `crypto/`, letti con `file-checksums ...:True`.
- `DL_DIR` e `SSTATE_DIR` condivisi con altri progetti (site.conf).
- **Nomi**: i file `.bb` delle recipe che installano qualcosa sulla
  scheda non contengono il nome del progetto (`meteo_1.0.bb` dentro
  `recipes-meteo/meteo/`); le cartelle sì.

## Vedi

- [context.md](context.md): PC di build, layer, variabili, distro,
  macchina, Qt senza GPU, tutte le recipe, le immagini, le convenzioni.
- `README.md` del repository; il manuale, cap. 7.
