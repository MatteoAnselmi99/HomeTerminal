---
status: draft
last_updated: 2026-11-23
phase: coding
related: [03-partizioni/overview.md, 04-boot/context.md, 15-flasher/context.md, 03-partizioni/changelog.md]
---


# Contesto — 03-partizioni: partizioni e rootfs che si allarga

Ricavato dal manuale (`docs/HomeTerminal-Manuale.pdf`) e completato con le note per Claude in fondo. La fonte che vince resta il codice del layer.

## La disposizione della memoria

`recipes-images/prod-image/wks/hometerminal.wks`, tabella **GPT**:

| Zona | Contenuto |
|---|---|
| settori grezzi a 128 KiB | `MLO`, letto dalla ROM |
| settori grezzi a 384 KiB | `u-boot.img`, letto da MLO (circa 2 MiB) |
| p1 `boot`, FAT, 64 MiB, a partire da 4 MiB, flag "bootable" | `boot.scr`, `custom.itb` |
| p2 `rootfs`, ext4 | il sistema |

- Il bootloader non sta in una partizione: la prima comincia a 4 MiB per
  non scrivergli sopra.
- `--active` sulla FAT: U-Boot cerca lo script di avvio solo nelle
  partizioni "bootable".
- Solo il rootfs ha un punto di montaggio: la FAT a sistema acceso non
  serve (il kernel arriva dal FIT caricato da U-Boot).
- Il rootfs **deve restare l'ultima partizione**: lo allarga
  `grow-rootfs` al primo avvio.

## Il primo avvio: `grow-rootfs`

Il `.wic` ha un rootfs grande quanto il suo contenuto. Al primo avvio
`grow-rootfs.service` (oneshot, `ConditionPathExists=!/var/lib/grow-rootfs/fatto`)
lancia `/usr/libexec/grow-rootfs`:

1. trova partizione e disco del rootfs da `MAJ:MIN` via sysfs (`findmnt`
   può dire `/dev/root`, che non è un device vero; e allinea la colonna
   con spazi da togliere);
2. se la tabella è GPT, `sfdisk --relocate gpt-bak-std`: sposta in fondo
   al disco la copia di riserva della tabella, che il `.wic` aveva scritto
   alla fine dei suoi circa 1,8 GB;
3. `echo ", +" | sfdisk --no-reread --force -N 2`: stessa partenza,
   dimensione massima, UUID, nome e tipo invariati;
4. `partx -u --nr 2`: il kernel aggiorna la partizione montata;
5. `resize2fs`: ext4 si allarga anche montato.

Alla riuscita crea `/var/lib/grow-rootfs/fatto` e non gira più; se
fallisce riprova all'avvio dopo (`journalctl -u grow-rootfs`).
Rilanciarlo a mano non fa danni. Provato sul PC su una copia del `.wic`
allungata a 4 GB; la parte a sistema acceso (partx, resize2fs online) si
vede solo sulla scheda.

## Per Claude: cosa toccare e cosa no

- `wks/hometerminal.wks` è condiviso da `hometerminal-image` e `hometerminal-flasher`.
- Non abbassare l'inizio della prima partizione sotto 4 MiB
  (`--align 4096`): sotto ci sono `MLO` e `u-boot.img` (circa 2 MiB).
- Nessuna partizione dopo il rootfs: bloccherebbe `grow-rootfs`.
- Nessun punto di montaggio oltre a `/` (wic scriverebbe righe in
  `/etc/fstab`); la FAT a sistema acceso non serve.
- La FAT è fissa a 64 MiB: ci stanno `boot.scr` (4 KB) e `custom.itb`
  (circa 9 MB).
- Lo script `grow-rootfs` va tenuto idempotente (rilanciato non fa danni)
  e con ogni programma che usa negli `RDEPENDS` (`util-linux-findmnt`,
  `-sfdisk`, `-partx`, `e2fsprogs-resize2fs`).
- La eMMC si scrive solo con il flasher, e lo fa l'utente.
