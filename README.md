# HomeTerminal

**Progetto accademico di sistemi embedded**: una distribuzione Linux
costruita da zero con [Yocto](https://www.yoctoproject.org/) per la
**BeagleBone Black**, con un display HDMI da 7" e una tastiera USB.
All'accensione un menu sul display la trasforma, una modalità alla volta,
in:

- **stazione meteo**: previsioni, qualità dell'aria e pollini da
  [Open-Meteo](https://open-meteo.com/), con quattro temi grafici;
- **stazione giochi**: Space Invaders, Tetris, Pac-Man e ping-pong, scritti
  in C direttamente su DRM ed evdev;
- **PC Linux**: una scrivania Wayland (Weston) usabile solo da tastiera,
  con terminali, editor, compilatori e strumenti di sistema.

In qualunque modalità fa anche da **server per la casa**: file server
(Samba), monitor dei dispositivi della rete, Pi-hole e firewall
(nftables), ciascuno con una finestra di configurazione.

Il vincolo che guida ogni scelta è l'hardware: **512 MB di RAM, un
Cortex-A8 a 1 GHz a 32 bit, nessuna GPU usabile, uscita video a 16 bit**.

## Caratteristiche tecniche

| Area | Scelte |
|---|---|
| Build | Yocto *wrynose* (bitbake 2.18), distro `hometerminal` derivata da poky, macchina `beaglebone-hometerminal`, `NO_RECOMMENDATIONS` (ogni pacchetto è nominato) |
| Avvio | MLO e U-Boot 2025.10 → FIT image (kernel, device tree, script) **firmato RSA** e verificato da U-Boot; splash sul display già da U-Boot (driver scritto a mano per il bridge HDMI IT66122); menu di avvio con Ctrl+C |
| Kernel | linux-bb.org 6.12 con patch proprie per l'HDMI della BeagleBone Black Rev D (tilcdc + IT66122) e per la chiavetta WiFi MT7601U |
| Sistema | systemd, networkd, resolved; una modalità = un target systemd; rootfs ext4 che si allarga da solo al primo avvio |
| Grafica | Qt6 (solo QtGui e QtNetwork, disegno in CPU con QPainter) su `/dev/fb0` per menu e meteo; Weston con pixman per la scrivania; DRM diretto per i giochi |
| Programmi | C e C++ vicini alle syscall (`poll`, `signalfd`, socket, `ioctl`), niente processi esterni, niente attese attive |
| Sicurezza | SSH (dropbear) solo a chiave, root solo dalla seriale, finestre di configurazione senza privilegi e uno script root che controlla ogni valore |
| Installazione | una microSD "flasher" che scrive l'immagine nella eMMC con bmaptool, con l'avanzamento sul display |

## Hardware

| Componente | Modello |
|---|---|
| Scheda | BeagleBone Black **Rev D** (AM3358, eMMC 16 GB, HDMI con ITE IT66122) |
| Display | Raystar RFF700G-1IW-DHN, 7", 800×480, HDMI, senza touch |
| WiFi | chiavetta USB MT7601U (2,4 GHz) |
| USB | hub alimentato (la porta della scheda non regge display e periferiche) |
| Tastiera | qualsiasi tastiera USB |

Con una BeagleBone Black Rev A–C basta cambiare il device tree
(`HOMETERMINAL_DTB_NAME = "am335x-boneblack.dtb"`).

## Struttura del repository

```
HomeTerminal/
├── README.md, LICENSE
├── docs/HomeTerminal-Manuale.pdf   il manuale completo: architettura, componenti, tutorial
├── wiki/                           la wiki tecnica (una cartella per argomento)
├── layers/
│   ├── meta-hometerminal/          il layer del progetto: distro, macchina, immagini,
│   │                               recipe e sorgenti di tutti i programmi
│   ├── bitbake/                    ┐
│   ├── openembedded-core/          │
│   ├── meta-yocto/                 │ layer upstream, come submodule git
│   ├── meta-arm/                   │ fissati ai commit usati
│   ├── meta-ti/                    │
│   ├── meta-openembedded/          │
│   └── meta-qt6/                   ┘
├── build/
│   ├── init-build-env              prepara la shell per bitbake
│   ├── serve-feed                  serve i pacchetti alla scheda (opkg)
│   ├── meteo-dati/                 dati di prova per il meteo sul PC
│   └── conf/                       local.conf, bblayers.conf e i modelli
│                                   personale.conf.esempio, site.conf.esempio
└── crypto/                         le chiavi (fuori da git): vedi crypto/LEGGIMI.md
```

## Costruire l'immagine

Serve un PC Linux con i
[pacchetti richiesti da Yocto](https://docs.yoctoproject.org/ref-manual/system-requirements.html),
almeno 150 GB liberi (sorgenti, shared state e lavoro di bitbake) e
molta RAM: la build di Qt è pesante, e i limiti di parallelismo in
`build/conf/local.conf` sono pensati per un PC con 32 GB.

```bash
git clone --recursive https://github.com/MatteoAnselmi99/HomeTerminal.git ~/HomeTerminal
cd ~/HomeTerminal
cp build/conf/personale.conf.esempio build/conf/personale.conf
```

Poi, una volta sola:

1. in `build/conf/personale.conf` l'hash della password dell'utente della
   scheda (`openssl passwd -6 'password' | sed 's/\$/\\$/g'`) e, se serve,
   l'indirizzo del feed opkg e la rete;
2. in `crypto/` la chiave di firma del FIT, la chiave pubblica SSH e la
   rete WiFi di partenza, come spiega [crypto/LEGGIMI.md](crypto/LEGGIMI.md).

Senza uno di questi la build si ferma e dice cosa manca. Infine:

```bash
. build/init-build-env
bitbake hometerminal-flasher
```

`hometerminal-flasher` ricostruisce prima `hometerminal-image` e poi la
microSD che la installa. I risultati sono in
`build/deploy-ti/images/beaglebone-hometerminal/`.

## Installare sulla scheda

```bash
bmaptool copy hometerminal-flasher-beaglebone-hometerminal.rootfs.wic.xz /dev/sdX
```

Con questa microSD la scheda parte (tenendo premuto S2 se nella eMMC c'è
un altro sistema; con HomeTerminal già installato non serve),
scrive `hometerminal-image` nella eMMC mostrando l'avanzamento sul
display e si spegne; si toglie la microSD e si riaccende. In alternativa,
`hometerminal-image-beaglebone-hometerminal.rootfs.wic.xz` scritta su una
microSD parte direttamente da lì, senza installare.

Sulla scheda si entra come `utente` (password dal display, solo chiave
via SSH all'indirizzo predefinito `192.168.1.50`); root entra solo dalla
seriale.

## Documentazione

- **[Il manuale](docs/HomeTerminal-Manuale.pdf)** (PDF, in italiano):
  le scelte architetturali con le alternative scartate, ogni componente in
  dettaglio (avvio firmato, kernel, servizi, ogni programma), i tutorial di
  ogni applicativo, le appendici (file, utenti, servizi, porte, tasti,
  variabili, comandi, glossario).
- **[La wiki](wiki/wiki_llm/_index.md)**: la base di conoscenza tecnica,
  scritta per un assistente AI (Claude) che lavora sul progetto ma
  leggibile da chiunque; per ogni argomento lo stato, i dettagli, la
  storia, tutte le trappole incontrate e tutte le prove fatte o da fare.

## Stato

Avvio dalla eMMC, display, psplash, utenti, SSH, WiFi e il flasher sono
provati sulla scheda. Menu, meteo, giochi, scrivania e server della casa
sono provati sul PC di build (i binari ARM eseguiti con qemu-arm, con
prove automatiche) e in attesa delle prove sulla scheda; l'elenco
numerato delle prove sta nella wiki
([19-verifiche](wiki/wiki_llm/19-verifiche/context.md)).

## Licenza

Il codice di questo repository (layer `meta-hometerminal`, configurazione
della build, documentazione) è distribuito con licenza [MIT](LICENSE). I
layer upstream e il software che la build scarica hanno le loro licenze.
