---
status: draft
last_updated: 2026-11-23
phase: coding
related: [13-wifi-utente/overview.md, 08-rete/context.md, 12-modalita-pc/context.md, 13-wifi-utente/changelog.md]
---


# Contesto — 13-wifi-utente: il WiFi scelto dall'utente

Ricavato dal manuale (`docs/HomeTerminal-Manuale.pdf`) e completato con le note per Claude in fondo. La fonte che vince resta il codice del layer.

## Il WiFi scelto dall'utente: ~/wifi e reti

Due strumenti per la stessa cosa: scegliere una rete, dare la password,
provarla e salvarla solo se funziona.

### `~/wifi` (bash)

`/home/utente/wifi`, installato da `utente`, lanciabile ovunque con
**`wifi`** (alias valido anche per root): dal terminale della scrivania,
dalla seriale, via SSH sul cavo.

1. Se non è root si rilancia con `sudo`. Se manca `wlan0` lo dice; se il
   supplicant non gira lo avvia.
2. Mostra a cosa si è collegati, cerca le reti (`wpa_cli scan`) e le
   elenca dalla più forte: segnale in %, sicurezza (aperta, WPA, WPA2,
   WPA2/WPA3, WPA3), banda, nome; una rete con più antenne compare una
   volta sola, `*` segna quella in uso.
3. Si sceglie un numero, oppure `r` (cerca di nuovo), `n` (rete nascosta),
   `s` (reti salvate, per dimenticarne una), `q` (esci).
4. Chiede la password senza mostrarla (8–63 caratteri, o il PSK di 64
   cifre esadecimali); per una rete già salvata propone quella salvata.
5. Aggiunge la rete e la prova: fino a 30 s per associarsi, poi fino a
   20 s per l'indirizzo dal DHCP. "Password sbagliata?" se wpa_supplicant
   la mette in `TEMP-DISABLED`.
6. **Se funziona la salva** (`save_config`), toglie le copie vecchie con lo
   stesso nome, le dà la precedenza sulle altre, stampa l'indirizzo.
   **Se no**, o con Ctrl+C a metà, toglie la rete provata e torna a quella
   di prima.

Dettagli: per WPA/WPA2 nel file finisce il **PSK** (`wpa_passphrase`, con
la password sullo stdin, non sulla riga di comando); le reti solo WPA3
vogliono la password vera (SAE). Reti aziendali (802.1X) e WEP non sono
gestite. Gli SSID passano sempre in esadecimale (spazi, accenti, emoji non
danno problemi). Via SSH **sul WiFi** avvisa prima: cambiando rete la
sessione cade. Attenzione a una trappola evitata: `select_network` spegne
in memoria le altre reti, e un `save_config` senza riaccenderle le
salverebbe tutte disabilitate; lo script le riaccende sempre.

### `reti` (Qt6 + C)

La stessa cosa in una **finestra** della scrivania (icona **Reti WiFi**).
Recipe `recipes-networking/reti`; nell'immagine solo il binario
(`/usr/bin/reti`, circa 50 KB; le librerie di Qt sono condivise con
gli altri programmi).

- **Elenco**: le reti della ricerca, una per nome (l'antenna più forte),
  dalla più forte; tacche, sicurezza (aperta, WPA, WPA2, WPA2/WPA3, WPA3,
  aziendale, WEP), banda, segnale, "salvata"; la rete attuale con la
  spunta verde; in alto a destra rete e indirizzo. Si aggiorna da sola ogni
  30 s e a ogni cambio.
- **La prova** è quella di `~/wifi` (30 s, 20 s, salvataggio con
  precedenza, ritorno alla rete di prima). Errori: "password sbagliata",
  "la rete non risponde", "nessun indirizzo dal DHCP".

**Come è fatto** (la regola delle syscall applicata alla lettera):

| File | Cosa |
|---|---|
| `wpa.c` | il protocollo di controllo di wpa_supplicant su **socket Unix a datagrammi** in `/run/wpa_supplicant/wlan0`: `socket`, `bind`, `connect`, `send`, `recv`; due socket come `wpa_cli`, uno per comandi e risposte e uno `ATTACH` per gli eventi (`CTRL-EVENT-...`). Niente `wpa_cli`, niente libwpa_client |
| `indirizzo.c` | l'indirizzo di `wlan0` con `ioctl(SIOCGIFADDR)` e le sue variazioni da un socket **netlink** (`RTMGRP_IPV4_IFADDR`) |
| `psk.c` | il PSK calcolato nel programma (PBKDF2-HMAC-SHA1, come `wpa_passphrase`), verificato con i vettori di prova IEEE 802.11i |
| `app.cpp`, `app.h` | logica e disegno con QPainter |
| `main.cpp` | la `QRasterWindow` (client Wayland, buffer in memoria condivisa, niente barra del titolo), i tasti, i tre socket (Wayland, eventi di wpa_supplicant, netlink) nel ciclo degli eventi con `QSocketNotifier`; i tempi della prova sono due `QTimer` |
| `pc.cpp`, `wpa-pc.c` | la prova sul PC con un wpa_supplicant finto (`reti-pc`, non installato) |

Ferma, la finestra non usa CPU. Serve il gruppo `netdev`: se manca la
chiavetta, se wpa_supplicant è spento o l'utente non è nel gruppo, la
finestra lo dice. Fuori dalla scrivania rimanda a `~/wifi`.

## Per Claude: dove mettere le mani

- `~/wifi`: `recipes-core/utente/files/wifi` (bash); alias in
  `files/wifi.sh` (installato in `/etc/profile.d/wifi.sh`).
- `reti`: `recipes-networking/reti/files/src/` (`wpa.c`,
  `indirizzo.c`, `psk.c` in C; `app.cpp`, `main.cpp` in Qt).
- Il protocollo di controllo di wpa_supplicant: comandi di testo
  (`SCAN`, `SCAN_RESULTS`, `ADD_NETWORK`, `SET_NETWORK n ssid <hex>`,
  `SELECT_NETWORK`, `ENABLE_NETWORK all`, `SAVE_CONFIG`...) su un socket
  Unix a datagrammi in `/run/wpa_supplicant/wlan0`; il socket locale del
  programma è `reti-<pid>-<n>` in `$XDG_RUNTIME_DIR` o `/tmp`.
- Dopo `SELECT_NETWORK` le altre reti sono disabilitate in memoria:
  riaccenderle sempre prima di `SAVE_CONFIG`.
- Prova: `files/pc/prova-sul-pc` (supplicant finto `wpa-pc.c`).
