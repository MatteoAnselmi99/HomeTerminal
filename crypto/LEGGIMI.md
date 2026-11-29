# crypto/ — le chiavi del progetto

Questa cartella contiene i segreti di una singola installazione e resta
**fuori da git** (`.gitignore`): nel repository c'è solo questo file.
La build li legge da qui
(`HOMETERMINAL_FIT_SIGN_KEYDIR`, `HOMETERMINAL_SSHDIR`,
`HOMETERMINAL_WIFIDIR` in `build/conf/local.conf`) e si ferma con un
messaggio chiaro se ne manca uno.

```
crypto/
├── fit-image/
│   ├── hometerminal-fit-key.key   chiave privata di firma del FIT (resta qui)
│   └── hometerminal-fit-key.crt   certificato con la chiave pubblica (finisce in U-Boot)
├── ssh/
│   └── authorized_keys            le chiavi pubbliche ammesse via SSH come "utente"
└── wifi/
    └── wpa_supplicant-wlan0.conf  la rete WiFi di partenza (PSK derivato, non la password)
```

## 1. La chiave di firma del FIT

U-Boot avvia solo un FIT (kernel, device tree, script di avvio) firmato
con questa chiave; nella scheda finisce solo la parte pubblica.

```bash
mkdir -p crypto/fit-image && cd crypto/fit-image
openssl genpkey -algorithm RSA -out hometerminal-fit-key.key -pkeyopt rsa_keygen_bits:2048 -pkeyopt rsa_keygen_pubexp:65537
openssl req -batch -new -x509 -key hometerminal-fit-key.key -out hometerminal-fit-key.crt
chmod 600 hometerminal-fit-key.key
```

Cambiando chiave, una scheda già installata con la chiave vecchia va
riscritta avviando il flasher (vedi il manuale, cap. 24.6).

## 2. La chiave SSH

Via SSH si entra solo con una chiave (niente password). Una o più chiavi
pubbliche, una per riga:

```bash
mkdir -p crypto/ssh
cat ~/.ssh/id_ed25519.pub > crypto/ssh/authorized_keys
```

## 3. La rete WiFi di partenza

Facoltativa nell'uso (dalla scheda la rete si cambia con `wifi` o con la
finestra "Reti WiFi"), ma il file deve esistere. Con `wpa_passphrase`
(pacchetto `wpasupplicant` del PC), che chiede la password da tastiera:

```bash
mkdir -p crypto/wifi && cd crypto/wifi
printf 'ctrl_interface=/run/wpa_supplicant\nupdate_config=1\ncountry=IT\n\n' > wpa_supplicant-wlan0.conf
wpa_passphrase "NOME-DELLA-RETE" | grep -v '#psk' >> wpa_supplicant-wlan0.conf
chmod 600 wpa_supplicant-wlan0.conf
```

Nel file resta solo il PSK derivato: `grep -v '#psk'` toglie la riga di
commento con la password in chiaro. La riga `ctrl_interface=` serve: la
build la riscrive per dare il socket di controllo al gruppo `netdev`.
