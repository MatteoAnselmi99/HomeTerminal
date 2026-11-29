---
status: draft
last_updated: 2026-11-29
phase: coding
related: [06-filesystem/overview.md, 06-filesystem/changelog.md, 07-init-systemd/context.md, 12-modalita-pc/context.md, 06-filesystem/changelog.md]
---


# Contesto — 06-filesystem: il filesystem della scheda

Ricavato dal manuale (`docs/HomeTerminal-Manuale.pdf`) e completato con le note per Claude in fondo. La fonte che vince resta il codice del layer.

## Il sistema di base


### Utenti e gruppi

**utente** (`utente.bb`, `inherit useradd`): home
`/home/utente`, shell `/usr/bin/bash` (con usrmerge `/etc/shells` elenca
`/usr/bin/bash`, e dropbear rifiuta chi ha una shell fuori elenco), gruppi:

| Gruppo | Per cosa |
|---|---|
| `sudo` | tutti i permessi di root, con la propria password |
| `video` | framebuffer e scheda video (menu, meteo, giochi) |
| `input` | le tastiere (`/dev/input/event*`), evtest |
| `dialout` | adattatori USB-seriale (picocom, tio) |
| `audio`, `plugdev` | audio e chiavette |
| `netdev` | il socket di controllo di wpa_supplicant (`reti` senza sudo) |
| `servizi` | `/etc/servizi` (le finestre dei server) |

La password arriva da `HOMETERMINAL_UTENTE_PASSWD` (hash); se è vuota la build
si ferma (useradd creerebbe un utente senza password). La home e `.ssh`
sono di `utente` con i modi che dropbear pretende (home 0755, `.ssh` 0700,
chiave 0600). Gli altri utenti di sistema del progetto (`monitor`,
`pihole`, `nobody` per Samba) sono più sotto, in «Utenti e gruppi».

### Dove si entra, e come

| Da dove | Chi | Come |
|---|---|---|
| display, modalità PC | utente | **da solo**, senza password (sessione PAM `pc-grafica`) |
| display, login di riserva (tty1 se Weston non parte, tty6) | utente con la password | root **no** (`/etc/securetty` senza console virtuali) |
| seriale (`ttyS0`) | utente con la password, **root senza password** | |
| SSH | utente **solo con la chiave** | root no (`-w`), password no (`-s`) |

Con `pam` fra le feature della distro (dal 2026-10-21) login, sudo, su e
dropbear passano da `/etc/pam.d`: root resta escluso dal display da
`pam_securetty`, e la password vuota di root sulla seriale vale perché
`allow-empty-password` trasforma `nullok_secure` in `nullok`.

### sudo

`/etc/sudoers.d/10-sudo` (0440, in una cartella 0750: sudo ignora
in silenzio i file con altri modi):

```
%sudo ALL=(ALL:ALL) ALL
```

`sudo -i` dà una shell di root. Siccome root non ha password, anche `su`
da `utente` dà root senza chiederla.

### Lingua, tastiera, ora

- `/etc/locale.conf`: `LANG=it_IT.UTF-8`, `LC_NUMERIC=C.UTF-8`;
- `/etc/vconsole.conf`: `KEYMAP=it`, `FONT=ter-v16n` (Terminus 8×16);
- fuso `Europe/Rome`; `timedatectl set-timezone` per cambiarlo;
- traduzioni italiane di ogni pacchetto (`IMAGE_LINGUAS`);
- **limite noto**: i messaggi di errore di glibc ("No such file or
  directory") restano in inglese, il pacchetto `glibc-locale-it` di questa
  build è vuoto.

### La shell

`/etc/profile.d/pc.sh` (shell di login: seriale, SSH, terminali
della scrivania, tmux):

- carica `/etc/locale.conf` se `LANG` è vuota (le sessioni SSH di dropbear
  non la ricevono da systemd); se manca anche quello, `C.UTF-8`;
- `EDITOR=nvim`, `VISUAL=nvim`, `PAGER=less`, `LESS=-R`;
- alias: `ls` e `grep` a colori, `ll`, `la`, `vi` e `vim` → `nvim`,
  **`menu`** → `modalita menu`;
- `/etc/profile.d/wifi.sh`: alias **`wifi`** → `/home/utente/wifi`
  (percorso assoluto, vale anche per root).

busybox resta installato, ma update-alternatives dà la precedenza alle
versioni GNU complete. `/etc/tmux.conf` ha `mouse off`.

### Memoria: zram

All'avvio `dev-zram0.swap` crea uno **swap compresso in RAM**
(`/dev/zram0`, lz4) grande quanto la RAM fisica, che occupa solo ciò che
contiene. Con 512 MB fa la differenza fra una compilazione lenta e
l'intervento dell'OOM killer. Si regola con `/etc/default/zram`
(`ZRAM_SIZE_PERCENT`, `ZRAM_ALGORITHM`, `ZRAM_SIZE_LIMIT`), che di default
non esiste. Controllo: `swapon --show`, `zramctl`.

## I file sulla scheda

**Programmi del progetto**

| Percorso | Cosa | Recipe |
|---|---|---|
| `/usr/bin/menu` | il menu delle modalità | meteo |
| `/usr/bin/meteo` | la dashboard meteo | meteo |
| `/usr/bin/meteo-imposta` | le impostazioni del meteo (scrivania) | meteo |
| `/usr/bin/giochi` e `invaders`, `tetris`, `pacman`, `pong` | i giochi | giochi |
| `/usr/bin/reti` | la finestra del WiFi | reti |
| `/usr/bin/foto` | il visore delle foto | foto |
| `/usr/bin/file-server`, `monitor`, `custom-pihole`, `firewall` | le finestre dei server | servizi |
| `/usr/sbin/monitord` | il demone del monitor | servizi |
| `/usr/libexec/servizi/applica` | lo script dei server (root) | servizi |
| `/usr/bin/modalita` | il comando delle modalità | modalita |
| `/usr/libexec/modalita/dopo` | cosa avviare dopo un programma del display | modalita |
| `/usr/libexec/pc-grafica/apri` | ciò che lanciano le icone | pc-grafica |
| `/usr/libexec/splash` | la schermata di avvio | splash |
| `/usr/libexec/grow-rootfs` | l'allargamento del rootfs | grow-rootfs |
| `/home/utente/wifi` | l'utility del WiFi | utente |

**Configurazione**

| Percorso | Cosa | Chi lo scrive |
|---|---|---|
| `/etc/meteo.conf` | città, coordinate, tema, dati di base del meteo | la distro (a mano con sudo) |
| `~/.config/meteo.conf` | le scelte dell'utente, sopra l'altro | `meteo-imposta` |
| `/etc/servizi/{fileserver,monitor,pihole,firewall}.conf` | le configurazioni dei server | le finestre della scrivania |
| `/etc/xdg/weston/weston.ini` | la scrivania, le icone | la distro |
| `/etc/xdg/foot/foot.ini` | il terminale | la distro |
| `/etc/pam.d/pc-grafica` | la sessione della scrivania senza password | la distro |
| `/etc/systemd/network/10-lan.network` | eth0 statica | la build (`HOMETERMINAL_LAN_*`) |
| `/etc/systemd/network/20-wifi.network` | wlan0 in DHCP | la distro |
| `/etc/systemd/network/*.network.d/50-firewall.conf` | inoltro e DHCP del firewall | `applica` |
| `/etc/systemd/system/systemd-networkd-wait-online.service.d/10-any.conf` | `--any` | la distro |
| `/etc/wpa_supplicant/wpa_supplicant-wlan0.conf` | reti WiFi (PSK), 0600 | la build, poi `wifi` e `reti` |
| `/etc/systemd/system/wpa_supplicant@.service.d/10-umask.conf` | `UMask=0077` | la distro |
| `/etc/systemd/timesyncd.conf.d/10-ntp.conf` | server NTP | la distro |
| `/etc/default/dropbear` | `-s -w` | la distro |
| `/etc/securetty` | dove root può entrare (la seriale) | la distro |
| `/etc/sudoers.d/10-sudo` | il gruppo `sudo` | la distro |
| `/etc/profile.d/pc.sh`, `wifi.sh` | profilo e alias | la distro |
| `/etc/locale.conf`, `/etc/vconsole.conf`, `/etc/tmux.conf` | lingua, tastiera e carattere della console, tmux | la distro |
| `/etc/systemd/logind.conf.d/custom.conf` | `NAutoVTs=0` | la distro |
| `/etc/systemd/system/getty@tty1.service.d/pc.conf` | il login di tty1 legato alla modalità PC | la distro |
| `/usr/lib/systemd/system-preset/10-custom.preset` | `getty@` non abilitato | la distro |
| `/usr/lib/udev/rules.d/70-drm.rules`, `71-niente-mouse.rules` | dispositivi del display, niente mouse | la distro |
| `/etc/samba/smb.conf` | Samba | `applica` |
| `/etc/pihole/` | configurazione e database di Pi-hole | `applica`, Pi-hole |
| `/etc/opkg/base-feeds.conf` | il feed dei pacchetti | la build (`HOMETERMINAL_FEED_URI`) |

**Dati e stato**

| Percorso | Cosa |
|---|---|
| `~/.cache/meteo/` | l'ultima risposta buona di Open-Meteo (anche per il menu) |
| `~/.local/share/giochi/*.record` | i record dei giochi |
| `/srv/condivisa/` | la cartella del file server |
| `/var/lib/monitor/dispositivi` | i dispositivi visti dal monitor |
| `/run/monitor/stato`, `richiesta` | stato del monitor, richieste della finestra |
| `/run/servizi/*.stato` | l'esito dell'ultima applicazione di ogni server |
| `/var/lib/servizi/firewall.nft` | le regole del firewall generate |
| `/var/lib/vnstat/vnstat.db` | lo storico del traffico |
| `/var/lib/grow-rootfs/fatto` | l'allargamento è stato fatto |
| `/home/utente/.ssh/authorized_keys` | la chiave SSH ammessa |

**Risorse**

| Percorso | Cosa |
|---|---|
| `/usr/share/meteo/` | fondi, vetri e icone di meteo e menu (anche lo sfondo della scrivania) |
| `/usr/share/pc-grafica/icone/` | le icone della scrivania |
| `/usr/share/foto/` | le foto, già a misura del display |
| `/opt/pihole/`, `/etc/.pihole/`, `/var/www/html/admin/` | script, repository e pannello web di Pi-hole |

**Solo nel flasher**: `/usr/share/flasher/` (l'immagine da
scrivere), `/usr/libexec/flasher/scrivi`, `/usr/bin/onda`.

## Utenti e gruppi

| Utente | Tipo | Shell | Ruolo |
|---|---|---|---|
| `root` | amministratore | bash | entra solo dalla seriale, senza password |
| `utente` | l'utente della stazione | bash | display, seriale, SSH a chiave; sudo; fa girare menu, meteo, giochi e scrivania |
| `monitor` | di sistema (gruppo `servizi`) | nologin | il demone del monitor, con la sola `CAP_NET_RAW` |
| `pihole` | di sistema | | il motore di Pi-hole |
| `nobody` | di sistema | | l'ospite di Samba (i file però si scrivono come `utente`) |

| Gruppo | Chi | Per cosa |
|---|---|---|
| `sudo` | utente | diventare root con la propria password |
| `video` | utente | `/dev/fb0`, `/dev/dri/card0` |
| `input` | utente | `/dev/input/event*` |
| `dialout` | utente | adattatori seriali |
| `audio`, `plugdev` | utente | audio, chiavette |
| `netdev` | utente | il socket di controllo di wpa_supplicant |
| `servizi` | utente, monitor | `/etc/servizi`, `/run/monitor` |

## Cosa sta in RAM

Il rootfs è montato in lettura e scrittura, ma come in ogni immagine di
openembedded-core `/var/log` e `/var/tmp` sono collegamenti a
`/var/volatile`, un tmpfs: **i log del journal si perdono a ogni
riavvio** (`journalctl -b -1` non c'è; per un problema dell'avvio
precedente serve la seriale). Il resto di `/var` (per esempio
`/var/lib`, con vnStat e il monitor) e `/srv` restano sulla memoria: i
servizi di `volatile-binds` che li porterebbero in RAM partono solo con
un rootfs in sola lettura.

## Per Claude: la regola dei nomi

Nessun nome di file o cartella sulla scheda contiene il nome del progetto (dal
2026-11-23). L'elenco vecchio → nuovo è in [changelog.md](changelog.md);
la regola completa in
[02-build-e-layer](../02-build-e-layer/context.md). Il nome del progetto resta solo
nei contenuti: `ID=hometerminal` e `NAME="HomeTerminal - BeagleBone Black"` in
`/usr/lib/os-release` (dalla distro), `beaglebone-hometerminal` in
`/etc/hostname` (dalla macchina; è anche il nome che il DHCP manda al
router), la tabella nftables `inet hometerminal`, le architetture in
`/etc/opkg/arch.conf` e l'indirizzo del feed. Cambiarli vorrebbe
toccare distro e macchina, che l'utente ha voluto tenere.

## Per Claude: dove mettere le mani

| Cosa | Dove |
|---|---|
| utente `utente`, gruppi, chiave SSH, `~/wifi` | `recipes-core/utente/utente.bb` |
| password di `utente` | `HOMETERMINAL_UTENTE_PASSWD` in `personale.conf` (hash, `$` scritti `\$`) |
| profilo, alias, sudo, lingua, tastiera della console, tmux | `recipes-core/pc-config/` (`pc.sh`, `10-sudo`, `locale.conf`, `vconsole.conf`, `tmux.conf`) |
| root solo dalla seriale | `recipes-extended/shadow/shadow-securetty_%.bbappend` |
| bash per root, motd, `/etc/issue` | `hometerminal-image.bb` |
| shell degli utenti | sempre `${base_bindir}/bash` (`/usr/bin/bash`): `/etc/shells` con usrmerge non ha `/bin/bash` |
