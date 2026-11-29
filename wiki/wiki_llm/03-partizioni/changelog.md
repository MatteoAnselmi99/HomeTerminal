---
status: draft
last_updated: 2026-11-23
phase: coding
related: [03-partizioni/context.md]
---

# Changelog — 03-partizioni

## 2026-11-23
- Sulla FAT di boot `hometerminal.itb` → **`custom.itb`**; `hometerminal-grow-rootfs`
  → `grow-rootfs` (script, servizio, `/var/lib/grow-rootfs`).

## 2026-10-25
- Stessa disposizione anche per `hometerminal-flasher`.

## 2026-10-10
- `hometerminal-grow-rootfs`: il rootfs si allarga da solo al primo avvio
  (provato su una copia del `.wic` allungata a 4 GB; trovati gli spazi in
  coda di `findmnt -o MAJ:MIN`).
