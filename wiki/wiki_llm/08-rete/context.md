---
status: draft
last_updated: 2026-11-23
phase: coding
related: [08-rete/overview.md, 13-wifi-utente/context.md, 14-servizi-casa/context.md, 08-rete/changelog.md]
---


# Contesto — 08-rete: rete, SSH, NTP, pacchetti

Ricavato dal manuale (`docs/HomeTerminal-Manuale.pdf`) e completato con le note per Claude in fondo. La fonte che vince resta il codice del layer.

## L'ora: NTP

`systemd-timesyncd` con i quattro indirizzi anycast di time.google.com
scritti **in numeri** (`216.239.35.0`, `.4`, `.8`, `.12`), tutti in `NTP=`:
l'ora si sincronizza anche se il DNS non risponde. Tutti in `NTP=` e non
in `FallbackNTP=` perché i server di riserva si usano solo se non ne è
configurato nessun altro (una versione precedente, con il router in
`NTP=`, non ha mai sincronizzato). L'ora giusta conta: finché manca, https
può fallire con certificati "non ancora validi".

## Rete, WiFi, SSH e pacchetti


### Le due interfacce

| Interfaccia | Configurazione | File |
|---|---|---|
| `eth0` | statica: `192.168.1.50/24`, gateway e DNS `192.168.1.1` | `/etc/systemd/network/10-lan.network` |
| `wlan0` (chiavetta) | DHCP, rotta di default con **metrica 600** | `/etc/systemd/network/20-wifi.network` |

Possono essere attive insieme: la rotta statica di eth0 ha metrica 0,
quindi **con il cavo si esce dall'Ethernet, senza cavo dal WiFi**.

- Gli indirizzi di eth0 vengono da `HOMETERMINAL_LAN_ADDRESS`, `_GATEWAY`, `_DNS`
  (in `personale.conf`): il file `.network` ha dei segnaposto (`@LAN_ADDRESS@`)
  che la recipe sostituisce. Non scriverci indirizzi a mano nel layer.
- Il match è per nome (`eth0`, la porta CPSW): un'eventuale gadget USB
  (`usb0`) resta fuori.
- openembedded-core spegne i nomi "prevedibili" di systemd: la chiavetta
  resta `wlan0` (non `wlx<mac>`), ed è il nome su cui contano il `.network`
  e il servizio del supplicant.

### DNS

`systemd-resolved` è attivo; `/etc/resolv.conf` punta a
`/run/systemd/resolve/resolv.conf` (la versione "non stub"), che elenca
**solo i server dichiarati** (con `DNS=` o dal DHCP), non quelli di riserva
compilati in systemd. Per questo eth0 ha `DNS=` esplicito: senza, nessun
nome si risolveva (curl, opkg, le API meteo). Su wlan0 i DNS li dà il
router.

### "In rete" basta una interfaccia

`systemd-networkd-wait-online` di default aspetta **tutte** le interfacce
con `RequiredForOnline`: usando la scheda solo in WiFi, eth0 senza cavo
non sarebbe mai "online" e ogni avvio resterebbe fermo 2 minuti. Un
drop-in di `wifi` aggiunge **`--any`**.

### Il WiFi

| Pezzo | Perché |
|---|---|
| modulo `mt7601u` (+ `cfg80211`, `mac80211`) | il driver (in `kernel-modules`) |
| `linux-firmware-mt7601u` | il firmware: senza, `wlan0` non compare |
| `wireless-regdb-static` | il database regolatorio firmato |
| `wpa-supplicant` | l'associazione alla rete (networkd non parla WPA) |
| `wpa-supplicant-cli`, `wpa-supplicant-passphrase` | `wpa_cli`, `wpa_passphrase` (diagnostica e `~/wifi`) |
| `iw` | `iw dev`, `iw wlan0 link`, scansioni |

**Il supplicant parte con la chiavetta, non con l'avvio.** Il bbappend di
wpa-supplicant mette il link in
`/etc/systemd/system/sys-subsystem-net-devices-wlan0.device.wants/`: il
servizio parte quando la chiavetta compare (anche dopo l'avvio) e si
ferma quando la si toglie. Lo schema abituale (abilitarlo per
`multi-user.target`) sbaglierebbe due volte: senza chiavetta l'avvio
aspetterebbe 90 s un `wlan0` che non arriva, e una chiavetta inserita dopo
non verrebbe mai usata.

**Le credenziali.** `/etc/wpa_supplicant/wpa_supplicant-wlan0.conf`
(nome obbligato dal servizio `wpa_supplicant@.service`), modo 0600, viene
da `crypto/wifi/` (`HOMETERMINAL_WIFIDIR`). Contiene `country=IT`,
`key_mgmt=WPA-PSK` e il **PSK derivato** (PBKDF2-HMAC-SHA1 con l'SSID come
sale, 4096 iterazioni, 32 byte), **non la passphrase**. Si crea con
`wpa_passphrase` come in `crypto/LEGGIMI.md` (manuale, cap. 34.4); resta
fuori da git.

**Il controllo al gruppo `netdev`.** Il bbappend riscrive la riga
`ctrl_interface=DIR=/run/wpa_supplicant GROUP=netdev` (la build si ferma
se la riga non c'è) e crea il gruppo: utente può comandare il WiFi senza
sudo, e così può farlo `reti`. E aggiunge `UMask=0077` al servizio:
quando wpa_supplicant salva la configurazione (`SAVE_CONFIG`) scrive un
file nuovo, che con la maschera di default sarebbe leggibile da tutti.

### SSH

- **dropbear** (non OpenSSH): stessa funzione, una frazione di spazio e di
  superficie; avviato via socket.
- `/etc/default/dropbear`: `DROPBEAR_EXTRA_ARGS="-s -w"`: `-s` niente
  password, `-w` niente root.
- La chiave ammessa viene da `crypto/ssh/authorized_keys` (è la chiave
  pubblica del PC di build) ed è installata in
  `/home/utente/.ssh/authorized_keys`.
- `openssh-sftp-server` permette `sftp` e lo `scp` moderno.
- **Mai** `allow-root-login` in `EXTRA_IMAGE_FEATURES`: toglierebbe il
  `-w` dalla riga di dropbear.

### I pacchetti: opkg e il feed sul PC

- La distro produce pacchetti **ipk**; l'immagine ha opkg e il suo
  database (`package-management`).
- `/etc/opkg/base-feeds.conf` ha tre righe, una per architettura:

  ```
  src/gz uri-all-0 http://192.168.1.4:8000/ipk/all
  src/gz uri-armv7at2hf-neon-0 http://192.168.1.4:8000/ipk/armv7at2hf-neon
  src/gz uri-beaglebone_hometerminal-0 http://192.168.1.4:8000/ipk/beaglebone_hometerminal
  ```

- Sul PC `build/serve-feed` rigenera l'indice (`bitbake package-index`) e
  pubblica `build/tmp/deploy` con `python3 -m http.server 8000`. Il feed
  contiene **tutti** i pacchetti costruiti (circa 9000, compresi i `-dev`,
  `-dbg`, `-doc`), non solo quelli dell'immagine.
- L'indirizzo del PC è in DHCP: se cambia va aggiornato `HOMETERMINAL_FEED_URI`
  (e ricostruita l'immagine) o, a mano, il file sulla scheda.

## Porte di rete

**In ascolto sulla scheda**

| Porta | Servizio | Quando |
|---|---|---|
| 22/tcp | SSH (dropbear) | sempre |
| 445/tcp | Samba | file server acceso |
| 53/udp, 53/tcp | Pi-hole | Pi-hole acceso (indirizzi di eth0) |
| 80/tcp | pannello di Pi-hole | Pi-hole acceso |
| 67/udp | server DHCP | firewall con gateway e DHCP |
| 127.0.0.53:53 | systemd-resolved | sempre, solo locale |

**Verso l'esterno**

| Destinazione | Per cosa |
|---|---|
| `api.open-meteo.com`, `air-quality-api.open-meteo.com`, `geocoding-api.open-meteo.com` (443) | meteo e ricerca delle città |
| 216.239.35.0/4/8/12 (123/udp) | NTP |
| il router o i DNS scelti per Pi-hole (53) | DNS |
| le liste di Pi-hole (443) | blocco della pubblicità |
| il PC di build, 192.168.1.4:8000 | pacchetti opkg |

## Per Claude: dove mettere le mani

| Cosa | Dove |
|---|---|
| indirizzo, gateway, DNS di eth0 | `HOMETERMINAL_LAN_*` in `personale.conf` (segnaposto in `files/10-lan.network`, non scriverci indirizzi) |
| WiFi in DHCP, metrica, wait-online | `recipes-networking/wifi/wifi.bb` (`20-wifi.network`, `10-hometerminal-wait-online-any.conf` installato come `10-any.conf`) |
| credenziali di partenza | `crypto/wifi/wpa_supplicant-wlan0.conf` (fuori da git; come crearlo in `crypto/LEGGIMI.md`) |
| avvio del supplicant, gruppo `netdev`, `UMask` | `recipes-connectivity/wpa-supplicant/wpa-supplicant_%.bbappend` |
| SSH | `recipes-core/dropbear/` (`-s -w`); chiave in `crypto/ssh/authorized_keys` |
| NTP | `recipes-core/systemd/` (`10-ntp.conf`) |
| feed opkg | `HOMETERMINAL_FEED_URI` in `personale.conf`; `build/serve-feed` |

Lo script `applica` dei server legge indirizzo e router da
`/etc/systemd/network/10-lan.network`: cambiando quel file a mano sulla
scheda va riapplicato il firewall.
