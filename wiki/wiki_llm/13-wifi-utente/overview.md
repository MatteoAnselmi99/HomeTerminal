---
status: draft
last_updated: 2026-11-23
phase: coding
related: [13-wifi-utente/context.md, 13-wifi-utente/changelog.md, 08-rete/context.md]
---

# 13-wifi-utente — `~/wifi` e la finestra `reti`

| | |
|---|---|
| `~/wifi` | bash, `/home/utente/wifi`, alias `wifi`; parla con wpa_supplicant via `wpa_cli`, con sudo |
| `reti` | `/usr/bin/reti`, finestra Qt6 della scrivania (icona Reti WiFi); C per il sistema: socket di controllo di wpa_supplicant, netlink, PSK calcolato |
| Comportamento | cerca, elenca, chiede la password, prova (30 s associazione, 20 s DHCP), salva solo se funziona con la precedenza; se no torna alla rete di prima |
| Recipe | `utente.bb` (`~/wifi`), `recipes-networking/reti/reti_1.0.bb` |
| Stato | **provati sul PC** (supplicant finto); con la chiavetta vera da provare |

## Vedi

- [context.md](context.md); il manuale, capp. 12, 34 e 35.
