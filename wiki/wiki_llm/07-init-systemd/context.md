---
status: draft
last_updated: 2026-11-29
phase: coding
related: [07-init-systemd/overview.md, 09-modalita-e-menu/context.md, 06-filesystem/context.md, 07-init-systemd/changelog.md]
---


# Contesto — 07-init-systemd: init, servizi, udev

Ricavato dal manuale (`docs/HomeTerminal-Manuale.pdf`) e completato con le note per Claude in fondo. La fonte che vince resta il codice del layer.

## La schermata di avvio: psplash e `splash`

**L'immagine** (`psplash_git.bbappend`): `hometerminal-splash.png`, 800×480,
sfondo nero con la scritta **"HomeTerminal System 1.0"** (40 px, DejaVu
Sans Bold, bianca, al centro, stretta in larghezza per i pixel non
quadrati). La genera
`recipes-core/psplash/files/crea-splash` (Pillow). La recipe di
openembedded-core la converte in un header C e compila un psplash con
l'immagine dentro (`outsuffix=default` produce `psplash-default`, che il
pacchetto `psplash` richiede). Niente barra di avanzamento, sfondo nero.
**L'avvio di upstream è tolto** (`fb.rules`, `psplash-start@.service`,
`psplash-systemd.service`): faceva comparire il login prima dell'immagine
e la chiudeva appena systemd considerava finito l'avvio.

**Quando e per quanto** (`splash.service`, oneshot,
`DefaultDependencies=no`, quindi parte all'inizio dell'avvio, prima di
`getty@tty1`): lo script `/usr/libexec/splash`

1. aspetta `/dev/fb0` fino a 10 s (senza display collegato rinuncia);
2. **tiene aperto tty1** con un processo figlio (`sleep 30 < /dev/tty1`)
   mentre lancia psplash: psplash disegna sul "primo terminale libero"
   (`VT_OPENQRY`), e così prende **tty2** invece di tty1 (dove un login lo
   coprirebbe). Lo fa un figlio perché lo script è capo della sessione e,
   aprendo una tty, ne diventerebbe il terminale di controllo; nasconde
   anche il cursore di tty1;
3. aspetta la fifo di psplash, poi almeno `HOMETERMINAL_SPLASH_SECONDI` secondi
   (5, modificabile in `personale.conf`), poi `udevadm wait --timeout=60
   /dev/fb0`: la stessa condizione (`dev-fb0.device`) che aspettano menu e
   meteo. Senza, al primo avvio, con udev occupato da moduli e firmware,
   lo schermo restava nero per 20 s fra psplash e il menu;
4. `psplash-write QUIT`: psplash rimette tty2 in modo testo e torna su
   tty1.

Nessun altro servizio aspetta questo: rete, SSH e seriale partono in
parallelo. Nel journal compare
`FBIOPUT_VSCREENINFO failed, double buffering disabled`: innocuo
(il framebuffer di tilcdc non ha spazio per un secondo schermo).

## I servizi

| Servizio | Stato | Cosa fa |
|---|---|---|
| `systemd-networkd`, `systemd-resolved`, `systemd-networkd-wait-online` | acceso | rete e DNS (wait-online con `--any`) |
| `systemd-timesyncd` | acceso (lo accende il bbappend di systemd: il preset di openembedded-core è "disable *") | NTP |
| `dropbear.socket` | acceso | SSH, avviato a ogni connessione |
| `wpa_supplicant@wlan0` | legato al **device** `wlan0`: parte con la chiavetta | WiFi |
| `dev-zram0.swap` | acceso | swap compresso |
| `grow-rootfs` | una volta sola | allargamento del rootfs |
| `crond`, `atd` | acceso | cron e at |
| `sysstat` | acceso | statistiche per `sar` |
| `vnstat` | acceso | storico del traffico di rete |
| `serial-getty@ttyS0` | acceso | login sulla seriale |
| `splash` | acceso | psplash all'avvio |
| `menu.target` | acceso (da `multi-user.target`) | il menu all'avvio |
| `applica@{fileserver,monitor,pihole,firewall}` `.service` e `.path` | acceso | applicano le configurazioni dei server all'avvio e a ogni salvataggio |
| `getty@tty1` | **spento**: è il login di riserva della modalità PC | |
| `smb`, `pihole-FTL`, `monitord` | spenti finché non li accende `applica` | server della casa |
| `gpm`, `smartd`, `seatd`, `wpa_supplicant.service` (D-Bus) | **spenti di proposito** | gpm fallirebbe senza `/dev/input/mice`; Weston usa logind e non seatd |

L'elenco completo delle unità del progetto è più sotto, in «Unità systemd».

**Cosa sta in RAM.** Il rootfs è montato in lettura e scrittura, ma come
in ogni immagine di openembedded-core `/var/log` e `/var/tmp` sono
collegamenti a `/var/volatile`, un tmpfs: **i log del journal si perdono
a ogni riavvio** (`journalctl -b -1` non c'è). Per un problema
dell'avvio precedente serve la seriale. Il resto di `/var` (per esempio
`/var/lib`, con vnStat e il monitor) e `/srv` restano sulla memoria: i
servizi di `volatile-binds` che li porterebbero in RAM partono solo con un
rootfs in sola lettura.

## Unità systemd

| Unità | Recipe | Abilitata | Cosa fa |
|---|---|---|---|
| `menu.target` | modalita | sì | modalità menu (l'avvio) |
| `meteo.target`, `giochi.target`, `pc.target` | modalita | no | le altre modalità |
| `menu.service`, `meteo.service`, `giochi.service` | modalita | (dai target) | i programmi del display, come `utente` su tty1 |
| `pc-grafica.service` | pc-grafica | (dal target PC) | Weston |
| `getty@tty1.service` | systemd (+ drop-in) | no | login di riserva della modalità PC |
| `splash.service` | splash | sì (`getty.target`) | psplash all'avvio |
| `grow-rootfs.service` | grow-rootfs | sì, una volta | allargamento del rootfs |
| `applica@fileserver`, `@monitor`, `@pihole`, `@firewall` (`.service` e `.path`) | servizi | sì | applicano le configurazioni dei server |
| `monitord.service` | servizi | la accende `applica` | il monitor di rete |
| `smb.service` | samba | la accende `applica` | il file server |
| `pihole-FTL.service` | pihole | la accende `applica` | Pi-hole |
| `wpa_supplicant@wlan0.service` | wpa-supplicant | con il device `wlan0` | WiFi |
| `systemd-timesyncd.service` | systemd (bbappend) | sì | NTP |
| `dropbear.socket` | dropbear | sì | SSH |
| `dev-zram0.swap` | zram | sì | swap compresso |
| `vnstat.service`, `sysstat.service`, `crond.service`, `atd.service` | | sì | traffico, statistiche, cron, at |
| `logrotate.timer` | logrotate (arriva con Pi-hole) | sì | rotazione dei log |
| `systemd-resolved.service`, `systemd-networkd.service`, `systemd-networkd-wait-online.service` | systemd | sì | rete e DNS |
| `gpm.service`, `seatd.service`, `smartd.service`, `wpa_supplicant.service` | | **no**, di proposito | |
| `scrivi-emmc.service` | scrivi-emmc | solo nel flasher | scrive la eMMC |

## Diagramma: cosa parte all'avvio

```mermaid
flowchart TD
    K["kernel: init = systemd"] --> SI["sysinit: udev, tmpfiles, resolved, timesyncd"]
    SI --> SP["splash.service: psplash su tty2, almeno 5 s e fino a dev-fb0.device"]
    SI --> FW["applica@firewall.service: prima della rete"]
    SI --> NW["systemd-networkd: eth0 statica, wlan0 DHCP"]
    NW --> WO["wait-online --any"]
    SI --> MU["multi-user.target"]
    MU --> GR["grow-rootfs.service: solo al primo avvio"]
    MU --> AP["applica@fileserver, monitor, pihole + i .path"]
    MU --> MT["menu.target"]
    MT --> MS["menu.service: dopo splash, dev-fb0.device, getty@tty1"]
    USB["chiavetta WiFi inserita"] --> WPA["wpa_supplicant@wlan0"]
    SO["dropbear.socket"] --> SSH["dropbear, una istanza per connessione"]
```

## Per Claude: aggiungere o cambiare un servizio

1. L'unità nella recipe, installata in `${systemd_system_unitdir}`, con
   un nome **senza il nome del progetto**.
2. Abilitata all'avvio con `SYSTEMD_SERVICE:${PN}` (e
   `SYSTEMD_AUTO_ENABLE`), oppure non abilitata e avviata da chi serve
   (come smb, pihole-FTL, monitord da `applica`).
3. Per un dispositivo USB: il link nei `.wants` del **device**, non in
   `multi-user.target` (esempio: `wpa_supplicant@wlan0`).
4. Un servizio che arriva acceso da un pacchetto upstream si spegne con
   un bbappend (`SYSTEMD_AUTO_ENABLE = "disable"`): un preset non basta,
   il `preset-all` dell'immagine gira in modo enable-only.
5. Dopo la build: `ls build/tmp/work/beaglebone_hometerminal-poky-linux-gnueabi/hometerminal-image/1.0/rootfs/etc/systemd/system/*.wants/`.
6. Un service non si mette `Before=` di una socket unit (ciclo con
   `sockets.target` e `basic.target`: visto in un progetto precedente).

I log stanno in RAM: per capire un avvio che si blocca serve la seriale.
