---
status: draft
last_updated: 2026-11-29
phase: coding
related: [00-panoramica/overview.md, 01-hardware/context.md, 02-build-e-layer/context.md, 19-verifiche/context.md, 00-panoramica/changelog.md]
---


# Contesto — 00-panoramica: il progetto: vincoli, scelte, mappa, sicurezza

Ricavato dal manuale (`docs/HomeTerminal-Manuale.pdf`) e completato con le note per Claude in fondo. La fonte che vince resta il codice del layer.

## HomeTerminal in breve

HomeTerminal è un sistema embedded fatto di una **BeagleBone Black Rev D** e di
un **display HDMI Raystar da 7"** (800×480, senza touch), comandato con
una **tastiera USB**. All'accensione mostra un menu e diventa, una alla
volta, una di queste cose:

| Modalità | Programma sul display | Cosa fa |
|---|---|---|
| **Menu** | `menu` | sceglie la modalità; mostra ora, data, il tempo di adesso, la città e l'indirizzo di rete |
| **Stazione meteo** | `meteo` | dashboard con i dati di Open-Meteo (previsioni, qualità dell'aria, pollini), quattro temi |
| **Stazione giochi** | `giochi` | Space Invaders, Tetris, Pac-Man e ping-pong con le regole degli originali |
| **PC Linux** | Weston (scrivania) | una scrivania con icone e terminali: ranger, neovim, gcc, Python, gli strumenti di un Linux classico, e le finestre di configurazione |

Dal 2026-10-25, **in qualunque modalità**, la scheda fa anche da **server
per la casa**: file server aperto (Samba), monitor dei dispositivi della
rete, Pi-hole (blocco della pubblicità via DNS) e firewall della rete di
casa. Questi servizi si accendono e si configurano dalle finestre della
scrivania e poi girano in background.

Il percorso dall'accensione al lavoro:

```
accensione
   │
   ▼
U-Boot ── sul display "HomeTerminal Boot 1.0" ── Ctrl+C entro 2 s: menu di avvio
   │  carica custom.itb e ne controlla la firma RSA
   ▼
kernel Linux 6.12 ── display nero, messaggi solo sulla seriale
   │
   ▼
psplash ── "HomeTerminal System 1.0" per almeno 5 s, finché il display è pronto
   │
   ▼
menu ──────────┬─────────────────────┬──────────────────────┐
  (frecce, Invio)     ▼                     ▼                      ▼
               meteo          giochi          scrivania Weston
               (Esc: menu)           (Esc: menu)            (icona Menu: menu)

in background, in ogni modalità: SSH, NTP, WiFi, e i server della casa se accesi
```

Tutto sta in **una sola immagine**, `hometerminal-image`, costruita con Yocto
(distro `hometerminal`, macchina `beaglebone-hometerminal`). La build attuale ha
3721 pacchetti, pesa 245 MB compressa (`.wic.xz`) e 1,78 GB scritta, di
cui circa 1,06 GB di blocchi usati. Si installa nella eMMC della scheda
con una seconda immagine, **`hometerminal-flasher`**, una microSD che avvia la
scheda, scrive la eMMC e si spegne.

## I vincoli

Quasi ogni scelta del progetto discende da uno di questi vincoli.

| Vincolo | Conseguenza |
|---|---|
| **512 MB di RAM** (Linux ne vede 476; in uso circa 96 con la scrivania aperta) | niente desktop completo né browser grafico; Qt solo con QtGui (niente QtWidgets né QML); programmi piccoli, vicini alle syscall; swap compresso in RAM (zram) |
| **CPU Cortex-A8 a 1 GHz, un core, ARMv7 a 32 bit** (hard-float, NEON) | si disegna il meno possibile e solo quando serve; nessun programma "sveglio" senza motivo; compilare sulla scheda è possibile ma lento |
| **GPU PowerVR SGX530 inutilizzabile**: il suo driver esiste solo per il kernel di TI | tutta la grafica in CPU: QPainter (Qt), pixman (Weston), buffer DRM disegnati a mano (giochi); Mesa normale al posto di `mesa-pvr` solo per soddisfare le dipendenze |
| **Uscita LCD a 16 linee dati** verso il chip HDMI (cablaggio "straight" della Rev D) | tutto a **16 bit, RGB565**: framebuffer, giochi, Weston (`gbm-format=rgb565`); immagini preparate con un retino per non avere bande |
| **Chip HDMI ITE IT66122** (Rev D) al posto del TDA19988 delle Rev A–C | device tree della Rev D, tre patch al kernel per il "purple line", e in U-Boot lo splash programmato a mano (U-Boot non ha un driver per quel chip) |
| **Display 800×480 a 16:9 fisico, pixel non quadrati** (0,193 × 0,179 mm), EDID a 32 MHz, circa 66 Hz | le immagini si ritagliano a 16:9 e si "stringono" a 800×480; i giochi vanno a 60 passi al secondo misurati con l'orologio, non a ogni fotogramma |
| **Niente touch, una sola porta USB host da 500 mA** | si usa solo la tastiera; hub USB alimentato per tastiera e chiavetta WiFi |
| **L'ambiente di U-Boot non si salva mai** | la scelta della modalità non passa da U-Boot ma da systemd |
| **Ethernet a 100 Mbit/s, una porta sola** | il firewall della casa lavora come gateway sulla stessa rete; verso internet al massimo 80–90 Mbit/s |
| **Chiavetta WiFi MT7601U, solo 2,4 GHz** | la rete di casa deve esistere anche a 2,4 GHz |
| **PC di build senza multilib** (`gcc -m32` non funziona) | niente LuaJIT per ARM a 32 bit: neovim usa PUC Lua 5.1, sysbench è escluso |
| **PC di build con 31 GB di RAM** | la build di Qt in C++ con il parallelismo predefinito esaurisce la memoria: limiti in `local.conf` |

## Le scelte architetturali

Ogni scelta con il suo perché e, dove ci sono state, le alternative
scartate. Le date dicono quando è stata presa: aiutano a leggere la
cronologia (i `changelog.md` della wiki).

### Yocto, con una distro propria sopra poky

- **Scelta**: un'immagine costruita da zero con Yocto (ramo *wrynose*,
  bitbake 2.18), distro `hometerminal` derivata da `poky`, macchina
  `beaglebone-hometerminal` derivata da `beaglebone` di meta-ti.
- **Perché**: controllo completo di ciò che finisce sulla scheda, boot
  firmato, kernel patchato, immagine riproducibile. Il progetto nasce da
  un progetto precedente per BeagleBone:
  stessa base di avvio, stessi layer agli stessi commit, togliendo tutto
  ciò che non è avvio, kernel e filesystem (MQTT, pipeline dati,
  aggiornamenti A/B con RAUC, partizione `/data`).
- **Scartato**: le immagini Debian di BeagleBoard (niente controllo
  sull'avvio, troppo grandi per i principi del progetto).
- **Dettaglio importante**: in `hometerminal.conf` il `require
  conf/distro/poky.conf` va **prima** delle variabili proprie, perché
  `poky.conf` comincia con `DISTRO = "poky"` e, messo dopo,
  sovrascriverebbe il nome in silenzio. `DISTROOVERRIDES = "poky:hometerminal"`
  tiene attivi gli override `:poky` dei layer.

### Una sola immagine per tutte le modalità

- **Scelta**: `hometerminal-image` contiene menu, meteo, giochi, modalità PC e
  server; la modalità si sceglie a sistema acceso.
- **Perché**: una sola cosa da costruire, scrivere e tenere aggiornata;
  passare da una modalità all'altra non richiede di riavviare né di
  riscrivere niente.
- **Come è organizzata**: il contenuto della modalità PC sta in un
  packagegroup diviso per argomento (`-shell`, `-rete`, `-sviluppo`...),
  così le altre modalità potrebbero riusarne dei pezzi senza tirarsi
  dietro il compilatore. Ciò che serve a tutte (rete, SSH, NTP,
  allargamento del rootfs) sta nella base, fuori dai packagegroup.

### Tutto esplicito: `NO_RECOMMENDATIONS = "1"`

- **Scelta**: l'immagine ignora tutti gli `RRECOMMENDS`; ogni pacchetto
  entra solo perché qualcuno lo nomina (`IMAGE_INSTALL` o un `RDEPENDS`).
- **Perché**: l'immagine contiene esattamente ciò che è scritto, niente
  arriva "per raccomandazione".
- **Il prezzo**: ciò che manca non dà errori, si scopre sulla scheda.
  Per questo ogni recipe del layer elenca negli `RDEPENDS` ogni programma
  che usa (util-linux programma per programma, i plugin di Qt, i moduli
  PAM, il firmware della chiavetta, `systemd-networkd`...). È la prima
  delle trappole del progetto (17-trappole, 1).

### Avvio verificato con un FIT firmato

- **Scelta**: kernel, device tree e lo script che costruisce i bootargs
  stanno in un'unica immagine FIT (`custom.itb`) la cui configurazione è
  firmata **RSA-2048 con SHA-256**; U-Boot contiene la chiave pubblica e
  rifiuta un FIT senza firma valida. Fuori dal FIT c'è solo un
  `boot.scr` minimo che lo carica.
- **Perché**: chi ha in mano la microSD non deve poter far partire un
  kernel diverso, né il kernel autentico su un rootfs preparato apposta.
  Per questo anche `root=` è deciso **dentro** lo script firmato.
- **Limiti dichiarati**: `boot.scr` non è firmato (sta su una FAT), l'AM335x
  non verifica `MLO` e `u-boot.img`, e dalla seriale si ferma U-Boot. La
  firma garantisce che *quando parte `custom.itb`* kernel, device tree e
  bootargs sono quelli costruiti qui (sotto, «Il modello di sicurezza»).
- **Lezione imparata** (2026-10-24): `uboot-sign` metteva la chiave solo in
  `u-boot.dtb`, che `u-boot.img` non usa; U-Boot controllava solo gli
  hash e avrebbe avviato anche un FIT non firmato. Ora la chiave è
  generata come `.dtsi` e inclusa in tutti gli 11 device tree di
  `u-boot.img` ([04-boot](../04-boot/context.md)).

### Il kernel di BeagleBoard 6.12, con patch proprie

- **Scelta**: `linux-bb.org` 6.12.34 con la configurazione ufficiale
  `bb.org_defconfig`, due *fragment* di configurazione e cinque patch.
- **Perché**: è il kernel che BeagleBoard mantiene per queste schede.
  Il kernel di TI porterebbe il driver della GPU ma è un altro mondo da
  mantenere; sui kernel 7.0-rc l'HDMI delle Rev D è rotto del tutto, e il
  manutentore di BeagleBoard consiglia di restare su 6.12/6.18 con patch.
- **Le patch**: tre per l'HDMI della Rev D ("purple line"), una per non
  riempire la seriale di tracce dalla chiavetta WiFi, una per un falso
  errore di tilcdc al primo probe ([05-kernel](../05-kernel/context.md)).

### systemd, networkd e resolved

- **Scelta**: systemd come init (niente sysvinit), `usrmerge`, rete con
  `systemd-networkd` e `systemd-resolved`, ora con `systemd-timesyncd`.
- **Perché**: sono già nel sistema e coprono tutto: Ethernet statica,
  WiFi in DHCP, DNS, server DHCP per il firewall, ordinamento dei
  servizi, sessioni utente (logind) per Weston. NetworkManager e connman
  sarebbero strati in più.

### Una modalità è un target systemd

- **Scelta** (2026-10-12): un target per modalità (`menu`,
  `meteo`, `giochi`, `pc`), uno alla volta grazie ai
  `Conflicts=` incrociati; si parte nel menu, che **aspetta senza limite
  di tempo** (decisione dell'utente: niente scelta automatica). Il
  comando `modalita` cambia modalità anche da SSH.
- **Come passa la scelta**: i programmi sul display girano **senza
  privilegi** (utente `utente`) e non possono avviare unità di sistema;
  allora **escono con un codice** (il menu con 20, 21 o 22; meteo e giochi
  con 10 su Esc) e uno script eseguito come root alla loro fine
  (`ExecStopPost=+.../dopo`) decide quale target avviare.
- **Scartato**: scegliere la modalità in U-Boot (l'ambiente non si salva,
  e il menu di U-Boot non è il posto per un'interfaccia da usare ogni
  giorno).

### Grafica in CPU, a 16 bit, con tre tecniche diverse

Senza GPU, ogni programma disegna con la CPU. Ma non tutti allo stesso
modo, e la differenza è voluta:

| Chi | Come disegna | Perché così |
|---|---|---|
| menu e meteo | Qt6 su **`/dev/fb0`** (piattaforma `linuxfb`) | non prendono la scheda video (DRM master) e non cambiano il modo video: passare da menu a meteo e viceversa non tocca mai l'HDMI, e i giochi trovano la scheda libera |
| giochi | **DRM diretto**: due *dumb buffer* RGB565, page flip al vblank | ridisegnano tutto a 60 fotogrammi al secondo: il modo più economico è scrivere i pixel da sé, con la sola libdrm |
| scrivania (PC) | **Weston** con il renderer **pixman** su DRM | serve un compositor vero per avere più finestre (terminali, finestre Qt); pixman è il renderer software di Weston |
| finestre della scrivania | client **Wayland** di Qt6, buffer in memoria condivisa | sono finestre normali dentro Weston |

Tutti a **RGB565**: l'uscita LCD della Rev D ha 16 linee dati e tilcdc
con il cablaggio "straight" rifiuta i formati a 32 bit (Weston con il suo
XRGB8888 predefinito non partiva: "failed to create kms fb").

### Da LVGL a Qt6

- **2026-10-11**: per meteo, menu e giochi viene scelta **LVGL** (leggera,
  in meta-oe, disegna su DRM con NEON). Scartati allora Qt6 (senza GPU
  QML va in software, build lunghissime, decine di MB) e SDL2/SDL3,
  pygame, raylib (senza desktop disegnano solo via EGL/OpenGL, che qui
  sarebbe emulato e lentissimo).
- **2026-10-12**: i **giochi** escono da LVGL e diventano C puro su DRM
  (sotto).
- **2026-10-24**: su richiesta dell'utente ("è più stabile") **menu, meteo
  e `reti` passano a Qt6**. Prima di farlo gli è stato spiegato che
  i blocchi visti venivano da udev e systemd più che da LVGL, e quanto
  costava il passaggio; ha confermato. Per tenere bassi i costi: **solo
  QtGui e QtNetwork**, niente QtWidgets né QML, ogni schermo è una
  `QRasterWindow` disegnata con `QPainter`, Qt costruito **senza OpenGL,
  X11, ICU, glib, dbus** ([02-build-e-layer](../02-build-e-layer/context.md)). La versione LVGL è conservata in
  `archivio/lvgl-2026-10-24`.

### I giochi in C, un solo programma

- **Scelta** (2026-10-12 e 2026-10-21): un solo eseguibile,
  `giochi`, scritto in C, che contiene la scelta del gioco e i
  quattro giochi come moduli; dipende solo da libc, libm e libdrm.
- **Perché**: richiesta dell'utente di consumare il meno possibile; un
  gioco ridisegna tutto a ogni fotogramma e una libreria di interfacce
  non gli serve. Un programma solo, e non uno per gioco, perché i
  passaggi fra programmi che usano DRM sono il momento delicato: così la
  scheda video si apre una volta e cambiare gioco non cambia né padrone
  del display né modo video.

### Solo tastiera

- **Scelta**: tutto si usa con la tastiera. Il display non ha il touch;
  dal 2026-10-26 anche il mouse è **escluso ovunque** (decisione
  dell'utente): una regola udev lo nasconde a libinput, quindi a Weston e
  a Qt.
- **Conseguenze**: la scrivania ha icone guidate da frecce e
  Invio (patch a Weston), le finestre Qt hanno un fuoco visibile e
  si usano con Tab, Spazio e Invio; nei terminali si copia con la ricerca
  di foot.

### Programmi vicini alle syscall

Regola vincolante del progetto (richiesta dell'utente, 2026-10-21; vale
anche per il C++ con Qt dal 2026-10-24):

- usare direttamente `open`/`read`/`write`/`ioctl`/`poll`, i socket,
  `mmap`, `signalfd`, `timerfd`, `inotify`;
- **niente `system()`, `popen()`, `QProcess`** per lanciare programmi
  esterni (per esempio `wpa_cli` o `ip` dentro un programma);
- librerie solo dove farne a meno sarebbe sproporzionato (libdrm, Qt6
  con solo QtGui e QtNetwork, SQLite per leggere vnStat);
- niente attese attive: `poll()` o `QSocketNotifier` invece di cicli con
  `sleep`, nessun timer che sveglia il programma senza motivo (perfino il
  cursore delle caselle di testo non lampeggia, apposta);
- poca memoria, buffer fissi dove bastano, nell'immagine solo il binario.

Esempi concreti: `reti` parla con wpa_supplicant sul suo socket di
controllo e legge gli indirizzi da netlink; `monitord` fa l'ARP da
un socket `AF_PACKET`; `onda` accende i LED con `pwrite` su sysfs e
un `timerfd`; menu e meteo prendono SIGTERM da un `signalfd`.

### Chi entra, e da dove

- **utente** è l'utente della stazione: password e `sudo`, gruppi per
  usare display, tastiera, seriali, WiFi e server senza root.
- **root** ha la password vuota ma entra **solo dalla seriale** (chi ci
  arriva ha già la scheda in mano): `/etc/securetty` toglie le console del
  display, `dropbear -w` toglie l'SSH.
- **SSH solo a chiave** (`dropbear -s`): la password di `utente` non vale
  sulla porta 22.
- Il display entra **da solo** come `utente` nella modalità PC (sessione
  PAM senza password), perché la stazione è un oggetto di casa; il login
  di testo resta come riserva.

### Segreti fuori dal layer

Chiave di firma del FIT, chiave pubblica SSH e credenziali WiFi stanno in
`crypto/`, fuori dal layer; l'hash della password di `utente` sta in
`build/conf/personale.conf`; `crypto/` e `personale.conf` restano fuori da
git (`.gitignore`), e nel repository c'è solo il modello
`personale.conf.esempio`. Le recipe li leggono con
`do_install[file-checksums] += "...:True"`: se il file manca la build si
ferma subito (invece di produrre un'immagine che non si collega o in cui
non si entra), e se cambia il pacchetto si ricostruisce (senza, nell'hash
del task entrerebbe solo il percorso e sstate ridarebbe il pacchetto
vecchio). La chiave **privata** di firma non entra mai in un'immagine.

### Pacchetti ipk e opkg, con il feed sul PC

- **Scelta**: `PACKAGE_CLASSES = "package_ipk"` e opkg sulla scheda, al
  posto di rpm e dnf (il predefinito di poky).
- **Perché**: dnf vuole Python e decine di MB di RAM per ogni operazione;
  opkg è un piccolo eseguibile C. Il PC di build serve i pacchetti in
  HTTP (`build/serve-feed`), così si installa qualcosa senza riscrivere
  la memoria.
- **Limite**: il feed non è firmato e viaggia in chiaro: va bene solo
  sulla rete di casa.

### Italiano, ma i numeri con il punto

`LANG=it_IT.UTF-8` con `LC_NUMERIC=C.UTF-8`: messaggi, date e
ordinamento in italiano, numeri con il punto decimale. Con la virgola
italiana `printf '%.1f' 3.5` in bash fallisce e gli script che leggono
numeri si rompono; per lo stesso motivo i programmi Qt leggono e scrivono
le coordinate con la lingua "C" (`uselocale`), qualunque sia quella del
sistema. Tastiera italiana su console, Weston e Qt; fuso `Europe/Rome`.

### Installazione nella eMMC e rootfs che si allarga

- **`hometerminal-flasher`** (2026-10-25): una seconda immagine, da scrivere su
  microSD, che si avvia come `hometerminal-image`, scrive `hometerminal-image` nella
  eMMC con bmaptool (solo i blocchi usati, verificati con SHA-256),
  mostra l'avanzamento sul display, fa l'onda con i quattro LED e alla
  fine **spegne la scheda** (se restasse accesa e ripartisse con la
  microSD dentro, riscriverebbe la eMMC). Provato dall'utente: funziona.
  Da allora l'utente prova ogni build con il flasher.
- **`grow-rootfs`**: il `.wic` ha un rootfs grande quanto il suo
  contenuto; al primo avvio un servizio porta la partizione e il suo ext4
  fino alla fine della memoria, qualunque sia la taglia.

### I server della casa: finestre senza privilegi, uno script root

- **Scelta** (2026-10-25): ogni servizio ha una finestra Qt sulla
  scrivania che **scrive solo un file** di configurazione in
  `/etc/servizi/` (cartella del gruppo `servizi`); una unità
  `.path` di systemd vede il cambiamento e lancia come root lo script
  `applica`, che **controlla ogni valore**, genera i file veri
  (`smb.conf`, regole nftables, configurazione di Pi-hole, drop-in di
  networkd), accende o spegne i servizi e scrive l'esito, che la finestra
  legge con inotify.
- **Perché**: le finestre restano programmi Qt senza sudo e senza
  processi esterni (regola 3.12); tutto ciò che vuole root sta in un
  punto solo, che non si fida dei valori che legge.
- **Tutto spento all'avvio** finché non lo si accende; poi resta acceso
  anche negli avvii successivi.

### Pi-hole compilato, firewall come gateway

- **Pi-hole** non esiste per Yocto (il suo installatore vuole apt, dnf o
  apk): il motore `pihole-FTL` 6.8 è compilato dai sorgenti, gli script e
  il pannello web sono installati dove li mette l'installatore ufficiale.
  Il pannello va solo in **http**: FTL 6.8 vuole mbedTLS 4, nei layer c'è
  la 3.6. Pi-hole risponde sugli indirizzi di eth0 e lascia
  `127.0.0.53` a systemd-resolved, che resta il DNS della scheda.
- **Firewall della casa**: la scheda ha una sola porta Ethernet, quindi
  fa da **gateway sulla stessa rete**: i dispositivi mandano il traffico
  a lei invece che al router, lei lo filtra con nftables e lo passa al
  router con il proprio indirizzo (*masquerade*), così le risposte
  tornano da lei. Con il suo DHCP (networkd) si annuncia da sola come
  gateway. Limiti scritti anche nella finestra ([14-servizi-casa](../14-servizi-casa/context.md)).

### Cosa non c'è, e perché

| Cosa | Perché no |
|---|---|
| Google Chrome o altro browser grafico | Chrome non esiste per Linux ARM a 32 bit; Chromium con 512 MB e senza GPU non sarebbe usabile: l'utente ha scelto di non mettere un browser (c'è `links`, testuale) |
| Bluetooth, NFC, 3G, zeroconf, NFS | tolti da `DISTRO_FEATURES`: superficie d'attacco e niente hardware |
| La feature `wifi` | il WiFi c'è, ma entra solo con i pacchetti scelti da `wifi`, non con i packagegroup generici di poky |
| OpenGL, Vulkan, X11, Xwayland | niente GPU usabile; niente programmi X |
| Audio | non previsto: la scheda non ha un'uscita audio analogica e l'audio via HDMI (McASP0, nel device tree) non è usato; i giochi sono muti |
| Mouse | scelta dell'utente: solo tastiera |
| sysbench, LuaJIT | non si costruiscono sul PC senza multilib |
| Aggiornamenti A/B (RAUC), partizione `/data` | tolti dalla base di partenza: un solo rootfs; si aggiorna riscrivendo la eMMC con il flasher, o pacchetto per pacchetto con opkg |
| `allow-root-login` | toglierebbe il `-w` di dropbear e farebbe entrare root via SSH |

## La mappa del sistema


### Gli strati

```
┌─────────────────────────────────────────────────────────────────────────┐
│ APPLICATIVI                                                             │
│  display: menu · meteo · giochi · Weston + foot    │
│  scrivania: reti · meteo-imposta · file-server ·   │
│             monitor · custom-pihole · firewall            │
│  terminale: ranger · nvim · tmux · htop · gcc · python3 · ~/wifi ...    │
├─────────────────────────────────────────────────────────────────────────┤
│ SERVIZI DELLA CASA (spenti finché non li si accende)                    │
│  smbd (Samba) · pihole-FTL · monitord · vnstat · nftables        │
│  applica@<nome>.path/.service (lo script "applica", root)        │
├─────────────────────────────────────────────────────────────────────────┤
│ MODALITÀ (systemd)                                                      │
│  menu.target | meteo.target | giochi.target |      │
│  pc.target   — uno alla volta; "dopo" decide il successivo       │
├─────────────────────────────────────────────────────────────────────────┤
│ SISTEMA DI BASE                                                         │
│  systemd 259 · networkd · resolved · timesyncd · logind · udev          │
│  wpa_supplicant@wlan0 · dropbear · zram · cron/at · sysstat             │
│  splash (psplash) · grow-rootfs (primo avvio)             │
├─────────────────────────────────────────────────────────────────────────┤
│ KERNEL Linux 6.12.34 (bb.org)                                           │
│  tilcdc + it66121 (HDMI Rev D, patch 0001-0003, 0005) · fbdev · fbcon   │
│  mt7601u (patch 0004) · nf_tables · zram · tutti i moduli               │
├─────────────────────────────────────────────────────────────────────────┤
│ AVVIO                                                                   │
│  ROM → MLO → U-Boot 2025.10 (splash, menu Ctrl+C, chiave RSA)           │
│      → boot.scr → custom.itb firmato (zImage + dtb Rev D + boot.cmd)    │
├─────────────────────────────────────────────────────────────────────────┤
│ HARDWARE                                                                │
│  BeagleBone Black Rev D (AM3358, 512 MB, eMMC 16 GB) · IT66122 →        │
│  Raystar 7" 800×480 · hub USB alimentato: tastiera, MT7601U · Ethernet  │
└─────────────────────────────────────────────────────────────────────────┘
```

### Chi usa il display, e come

Il display è una risorsa che un solo programma alla volta può comandare.
Le regole del progetto per non contenderselo:

| Programma | Terminale virtuale | Dispositivo | Padrone della scheda video (DRM master)? |
|---|---|---|---|
| psplash (`splash`) | tty2 | `/dev/fb0` | no |
| `menu`, `meteo` | tty1 (modo grafico, tastiera tolta) | `/dev/fb0` (Qt linuxfb) | no |
| `giochi` | tty1 (modo grafico, tastiera tolta) | `/dev/dri/card0` | sì |
| Weston (`pc-grafica`) | tty1, sessione di logind | `/dev/dri/card0` | sì |
| login di riserva | tty1 (solo in modalità PC, se Weston non parte) e tty6 | console di testo (fbcon) | no |

- I servizi del display aspettano che udev abbia finito con il loro
  dispositivo (`dev-fb0.device` o `dev-dri-card0.device`, create da una
  regola udev): all'avvio i nodi sono ancora solo di root.
- Fra i servizi c'è un **ordine fisso** (`After=`), così systemd ferma il
  vecchio programma prima di avviare il nuovo, in qualunque verso si
  cambi modalità.
- Il modo video (800×480) lo imposta il kernel e nessuno lo cambia: i
  giochi riusano il modo già impostato invece del "preferito".

### Dove stanno le cose

| Dove | Cosa |
|---|---|
| `layers/meta-hometerminal/` | il layer del progetto: configurazione di distro e macchina, tutte le recipe e i sorgenti dei programmi |
| `layers/` (il resto) | i layer upstream: openembedded-core, bitbake, meta-yocto, meta-arm, meta-ti, meta-openembedded, meta-qt6 |
| `build/conf/` | `local.conf` (in git), `personale.conf` (password, rete, feed: fuori da git), `bblayers.conf` (percorsi relativi), `site.conf` (facoltativo, fuori da git) |
| `build/deploy-ti/images/beaglebone-hometerminal/` | ciò che si scrive sulla scheda (`.wic.xz`, `.wic.bmap`) e i file di avvio |
| `crypto/` | i segreti: chiave di firma, chiave SSH, credenziali WiFi |
| `archivio/lvgl-2026-10-24/` | la versione LVGL di meteo, menu e `reti`, non più usata |
| i file `.md` della cartella | la documentazione (l'indice della wiki ([_index](../_index.md))) |

## Il modello di sicurezza


### Cosa è protetto e come

| Minaccia | Difesa |
|---|---|
| kernel, device tree o bootargs modificati sulla microSD/eMMC | FIT firmato RSA-2048/SHA-256, chiave pubblica in tutti i device tree di U-Boot con `required = "conf"`; `root=` deciso dallo script firmato |
| accesso via rete con password | dropbear `-s`: solo chiave; `-w`: niente root |
| root dal display | `/etc/securetty` senza console virtuali, e `pam_securetty` |
| credenziali WiFi leggibili | nel file c'è il **PSK derivato**, non la passphrase; file 0600; `UMask=0077` a wpa_supplicant perché lo riscriva 0600 |
| socket di wpa_supplicant aperto a tutti | gruppo `netdev` (0770) |
| finestre con privilegi | le finestre scrivono un file; solo lo script `applica` è root, e controlla ogni valore (numeri, IPv4, MAC, nomi, porte) prima di usarlo |
| demone di rete con troppi permessi | `monitord` gira come utente dedicato con la sola `CAP_NET_RAW`, `ProtectSystem=strict`, `ProtectHome`, `NoNewPrivileges` |
| servizi in ascolto non voluti | tolti bluetooth, avahi, rpcbind, NFS; gpm, smartd, seatd spenti; Samba, Pi-hole e monitor spenti finché non li si accende; il firewall, se acceso, chiude tutto tranne i servizi scelti |
| segreti nel layer o nel repository | stanno in `crypto/` e `personale.conf`, fuori da git; la chiave privata di firma non entra mai in un'immagine |

### Cosa resta scoperto (scelte consapevoli)

- `boot.scr` non è firmato: chi può riscrivere la memoria può cambiarlo e
  avviare un kernel suo con `bootz`; può anche sostituire `MLO` e
  `u-boot.img` (l'AM335x in versione GP non verifica il bootloader).
  Chiudere anche questo vorrebbe un `bootcmd` che carica direttamente il
  FIT e un U-Boot senza `bootz`, immagini legacy e prompt: non fatto.
- La **seriale** dà root senza password e il prompt di U-Boot: chi la usa
  ha la scheda in mano.
- Il **feed opkg** è HTTP in chiaro e non firmato.
- Il **file server** è aperto per scelta: chiunque sia sulla rete di casa
  legge (e, se permesso, scrive) `/srv/condivisa`.
- Il **pannello di Pi-hole** è in http; la password è facoltativa.
- Con il **firewall come gateway**, l'IPv6 del router non passa dalla
  scheda: i dispositivi che lo usano escono senza filtro.

### Porte in ascolto

| Porta | Servizio | Quando |
|---|---|---|
| 22/tcp | SSH (dropbear, attivato dal socket) | sempre |
| 445/tcp | Samba | solo con il file server acceso |
| 53/udp e tcp | Pi-hole (DNS) | solo con Pi-hole acceso, sugli indirizzi di eth0 |
| 80/tcp | pannello web di Pi-hole | solo con Pi-hole acceso |
| 67/udp | server DHCP (networkd) | solo con firewall, gateway e DHCP accesi |

Il DNS interno di systemd-resolved (`127.0.0.53`) ascolta solo sulla
scheda stessa. La porta 8000 del feed opkg è sul **PC di build**, non
sulla scheda.

## Glossario

| Termine | Significato |
|---|---|
| **AM3358 / AM335x** | il SoC di Texas Instruments della BeagleBone (Sitara) |
| **ARP** | il protocollo che chiede "chi ha questo indirizzo IP?" sulla rete locale; il monitor lo usa per vedere chi c'è |
| **bitbake** | il motore di build di Yocto: esegue i task delle recipe |
| **bmap, bmaptool** | la mappa dei blocchi usati di un'immagine, e lo strumento che scrive solo quelli, verificandoli |
| **BindsTo, PartOf, Conflicts** | dipendenze di systemd: legare un'unità a un'altra, fermarla con un'altra, non farle stare insieme |
| **CRTC** | la parte del controller video che legge un buffer e lo manda all'uscita |
| **DE (Data Enable)** | il segnale che dice al chip HDMI quando i pixel sono validi; l'IT66122 lo rigenera (patch 0002) |
| **device tree (dtb)** | la descrizione dell'hardware che il kernel riceve all'avvio |
| **DHCP** | il protocollo che dà gli indirizzi ai dispositivi della rete |
| **DRM, KMS** | l'interfaccia del kernel per le schede video; "master" è il programma che le comanda |
| **dumb buffer** | un buffer video in memoria normale, disegnato dalla CPU |
| **EDID** | i dati con cui il display dichiara le risoluzioni che accetta |
| **eMMC** | la memoria saldata sulla scheda (16 GB) |
| **evdev** | l'interfaccia del kernel per tastiere e altri dispositivi di input (`/dev/input/event*`) |
| **fbcon, fbdev, linuxfb** | la console di testo sul framebuffer; il framebuffer (`/dev/fb0`); la piattaforma di Qt che ci disegna |
| **FIT (.itb)** | un'immagine di U-Boot che contiene più parti (kernel, device tree, script) con hash e firme |
| **firma RSA, `required = "conf"`** | la configurazione del FIT è firmata; U-Boot rifiuta ciò che non ha una firma valida della chiave che conosce |
| **gateway** | il dispositivo verso cui si manda il traffico per uscire dalla rete locale |
| **layer, recipe, bbappend** | in Yocto: una raccolta di recipe; la ricetta di un pacchetto; una modifica a una ricetta di un altro layer |
| **libinput** | la libreria che legge tastiere e puntatori per Weston e Qt |
| **logind, sessione, seat** | il servizio di systemd che gestisce gli utenti collegati e dà loro i dispositivi |
| **masquerade (NAT)** | far uscire il traffico di altri con il proprio indirizzo, così le risposte tornano a sé |
| **MLO, SPL** | il primo pezzo di U-Boot, caricato dalla ROM nella RAM interna |
| **nftables** | il firewall del kernel Linux (successore di iptables) |
| **`NO_RECOMMENDATIONS`** | l'impostazione che esclude dall'immagine i pacchetti solo "raccomandati" |
| **packagegroup** | una recipe vuota che raggruppa pacchetti |
| **PAM** | il sistema di autenticazione dei login |
| **pixman** | la libreria di disegno in CPU usata da Weston |
| **preset (systemd)** | le regole che decidono quali servizi abilitare all'installazione |
| **PSK** | la chiave WPA derivata da nome della rete e password (PBKDF2) |
| **psplash** | il programma che mostra un'immagine durante l'avvio |
| **QPainter, QRasterWindow** | il disegno in CPU di Qt e la finestra che lo usa |
| **RGB565** | i colori a 16 bit (5 rosso, 6 verde, 5 blu) |
| **SAE** | l'autenticazione di WPA3, che vuole la password vera |
| **sstate** | la cache dei task di Yocto già costruiti |
| **tilcdc** | il driver del controller LCD dell'AM335x |
| **tty, VT** | le console di testo del kernel (tty1 è il display) |
| **udev** | il servizio che prepara i dispositivi in `/dev` e i loro permessi |
| **U-Boot** | il bootloader |
| **Wayland, Weston** | il protocollo delle finestre e il compositor che lo implementa |
| **wic, wks** | lo strumento di Yocto che crea l'immagine con le partizioni, e il file che le descrive |
| **zram** | uno swap compresso in RAM |

## Diagramma: gli strati

```mermaid
flowchart TB
    HW["Hardware: BBB Rev D, IT66122, Raystar 800x480, hub USB, MT7601U"]
    BOOT["Avvio: ROM, MLO, U-Boot 2025.10, boot.scr, custom.itb firmato"]
    KER["Kernel 6.12 bb.org con le patch HDMI e mt7601u"]
    INIT["systemd: rete, SSH, NTP, splash, grow-rootfs"]
    MOD["Modalità: menu.target, meteo.target, giochi.target, pc.target"]
    APP["Programmi: menu, meteo, giochi, Weston + foot, reti, meteo-imposta, finestre dei server"]
    SRV["Server della casa: smbd, pihole-FTL, monitord, nftables"]
    HW --> BOOT --> KER --> INIT --> MOD --> APP
    INIT --> SRV
    APP -. "le finestre scrivono /etc/servizi" .-> SRV
```

## Per Claude: le decisioni dell'utente da non rimettere in discussione

| Data | Decisione |
|---|---|
| 2026-10-10 | una sola immagine con tutte le modalità; un packagegroup per argomento |
| 2026-10-11 | utente **utente** con sudo; root solo dalla seriale; SSH solo a chiave |
| 2026-10-12 | il menu all'avvio **aspetta senza limite di tempo** (niente scelta automatica); schema "lista", stile "oceano" |
| 2026-10-12 | meteo: tema **prato**, città **Roma** |
| 2026-10-12 | i giochi in **C senza librerie grafiche** (consumare il meno possibile) |
| 2026-10-21 | programmi **vicini alle syscall**, rapidi e leggeri (regola vincolante, anche per il C++) |
| 2026-10-24 | **Qt6** per menu, meteo e finestre ("è più stabile"); i giochi restano in C |
| 2026-10-24 | i file di avvio e la eMMC li scrive l'utente: Claude non scrive né riavvia |
| 2026-10-25 | si prova **sempre con il flasher**: ogni build è `bitbake hometerminal-flasher` |
| 2026-10-25 | niente browser (Chrome non esiste per ARM a 32 bit) |
| 2026-10-25 | server della casa: firewall per **tutta la rete** (gateway), monitor senza traffico per dispositivo, file condivisi sulla eMMC |
| 2026-10-25 | splash di U-Boot con un'immagine propria; niente immagine durante il kernel |
| 2026-10-26 | **solo tastiera**, mouse escluso ovunque; Esc chiude solo le finestre grafiche, Maiusc+Esc tutte |
| 2026-11-23 | **niente nome del progetto nei nomi sulla scheda**; "custom" dove il nome resterebbe vuoto o in conflitto; layer, distro, macchina, immagini, chiave, cartelle del PC restano |
| sempre | il DHCP del router lo spegne l'utente, se e quando lo decide |

## Per Claude: dove si trova cosa

| Cerco | Argomento |
|---|---|
| la scheda, il display, la USB | [01-hardware](../01-hardware/context.md) |
| layer, recipe, variabili, immagini | [02-build-e-layer](../02-build-e-layer/context.md) |
| partizioni, allargamento del rootfs | [03-partizioni](../03-partizioni/context.md) |
| U-Boot, FIT, firma, bootargs, splash | [04-boot](../04-boot/context.md) |
| kernel, patch, device tree, moduli | [05-kernel](../05-kernel/context.md) |
| file sulla scheda, utenti, lingua, nomi | [06-filesystem](../06-filesystem/context.md) |
| systemd, servizi, preset, udev, psplash | [07-init-systemd](../07-init-systemd/context.md) |
| rete, SSH, NTP, opkg | [08-rete](../08-rete/context.md) |
| le modalità e il menu | [09-modalita-e-menu](../09-modalita-e-menu/context.md) |
| meteo | [10-meteo](../10-meteo/context.md) |
| giochi | [11-giochi](../11-giochi/context.md) |
| scrivania e strumenti | [12-modalita-pc](../12-modalita-pc/context.md) |
| WiFi scelto dall'utente | [13-wifi-utente](../13-wifi-utente/context.md) |
| server della casa | [14-servizi-casa](../14-servizi-casa/context.md) |
| scrittura della eMMC | [15-flasher](../15-flasher/context.md) |
| provare sul PC | [16-prove-sul-pc](../16-prove-sul-pc/context.md) |
| errori già fatti | [17-trappole](../17-trappole/context.md) |
| comandi e tasti | [18-comandi](../18-comandi/context.md) |
| cosa è stato provato | [19-verifiche](../19-verifiche/context.md) |
