---
status: draft
last_updated: 2026-11-29
phase: coding
related: [19-verifiche/context.md]
---

# Changelog — 19-verifiche

## 2026-11-29
- `bitbake hometerminal-flasher` riuscito con i nomi nuovi; controlli
  sul rootfs (nessun file con il nome del progetto), sulla FAT di boot e
  sulla firma. Da provare sulla scheda: le immagini di avvio nere (prova
  15bis) e l'accesso come `utente`.

## 2026-11-23
- Build con i nomi nuovi: nei rootfs nessun file o cartella con
  il nome del progetto; servizi abilitati come prima; `custom.itb` sulla FAT;
  firma verificata; prove sul PC (meteo, reti, server, giochi,
  scrivania) tutte OK.

## 2026-10-26
- Scrivania solo tastiera sul PC (12 controlli); U-Boot con il menu
  costruito.

## 2026-10-25
- Flasher provato dall'utente; server, Qt, impostazioni del meteo
  provati sul PC.

## 2026-10-24
- Scrivania e PAM sulla scheda; firma del FIT non controllata scoperta e
  corretta.

## 2026-10-13
- WiFi con l'hub, menu all'avvio dopo la correzione di udev.

## 2026-10-11
- Primo avvio sulla scheda, display corretto.
