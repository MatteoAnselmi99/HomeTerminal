---
status: draft
last_updated: 2026-11-29
phase: coding
related: [06-filesystem/context.md, 06-filesystem/changelog.md, 07-init-systemd/context.md, 03-partizioni/context.md]
---

# 06-filesystem — il rootfs della scheda

| | |
|---|---|
| Tipo | ext4 in lettura e scrittura, `usrmerge`, partizione 2 |
| In RAM | `/var/log` e `/var/tmp` (`/var/volatile`, tmpfs): **i log si perdono al riavvio** |
| Contenuto | circa 790 MB: base, `packagegroup-pc` (modalità PC), tutti i moduli, pagine man, italiano, Qt6, Weston, Samba, Pi-hole |
| Utenti | `utente` (sudo; display, seriale, SSH a chiave), `root` solo dalla seriale, `monitor`, `pihole`, `nobody` |
| Nomi | dal 2026-11-23 **nessun file o cartella contiene il nome del progetto** ("custom" dove serviva) |
| Lingua | `LANG=it_IT.UTF-8`, `LC_NUMERIC=C.UTF-8`, tastiera italiana, `Europe/Rome` |
| Stato | **provato sulla scheda** nell'impianto (login, sudo, SSH); i nomi nuovi costruiti e provati sul PC il 2026-11-23 |

## Vedi

- [context.md](context.md): mappa dei file, utenti e gruppi, login,
  sudo, lingua, shell, zram, cosa sta in RAM, la regola dei nomi.
