---
status: draft
last_updated: 2026-11-23
phase: coding
related: [01-hardware/context.md]
---

# Changelog — 01-hardware

## 2026-10-26
- Il mouse non si usa più (scelta dell'utente): regola udev, vedi
  [07-init-systemd](../07-init-systemd/context.md).

## 2026-10-13
- Arrivati hub e alimentatori: la MT7601U dietro l'hub carica il firmware,
  si associa e prende l'indirizzo.

## 2026-10-11
- Scelti hub ORICO 7 porte e tre alimentatori separati (valutato e
  rimandato un alimentatore unico 5 V 5 A per un futuro contenitore).
- Display provato: niente colonna viola né riga bianca con le patch del
  kernel.

## 2026-10-10
- Scelto il display Raystar; dalla eMMC da 16 GB si capisce che la scheda
  è una **Rev D** (chip HDMI IT66122): device tree cambiato.
- Scelta la chiavetta MT7601U.
