---
status: draft
last_updated: 2026-11-29
phase: coding
related: [09-modalita-e-menu/overview.md, 07-init-systemd/context.md, 10-meteo/context.md, 11-giochi/context.md, 12-modalita-pc/context.md, 09-modalita-e-menu/changelog.md]
---


# Contesto — 09-modalita-e-menu: le modalità e il menu

Ricavato dal manuale (`docs/HomeTerminal-Manuale.pdf`) e completato con le note per Claude in fondo. La fonte che vince resta il codice del layer.

## Le modalità

Recipe `recipes-core/modalita`: target, servizi, lo script
`dopo`, il comando `modalita`, le regole udev e le modifiche a logind e
a getty. Funziona così da quando c'è il menu (2026-10-12); le correzioni
più importanti sono del 2026-10-13 (ordine e `PartOf` fra i servizi,
attesa dei dispositivi).

### Un target per modalità

| Target | Cosa avvia | Abilitato all'avvio | In conflitto con |
|---|---|---|---|
| `menu.target` | `menu.service` (`BindsTo`) | **sì** (`WantedBy=multi-user.target`) | meteo, giochi, pc |
| `meteo.target` | `meteo.service` (`BindsTo`) | no | menu, giochi, pc |
| `giochi.target` | `giochi.service` (`BindsTo`) | no | menu, meteo, pc |
| `pc.target` | `pc-grafica.service` (`Wants`): Weston; se non parte, `getty@tty1` | no | menu, meteo, giochi |

- `Conflicts=` incrociati: avviare un target ferma gli altri, quindi c'è
  **una modalità alla volta**.
- `BindsTo=` del target verso il suo servizio: quando il programma esce,
  il target si ferma; `modalita menu` lo fa ripartire.
- `BindsTo=` però lega in **un verso solo**: fermare il target non ferma il
  servizio. Per questo ogni servizio ha anche `PartOf=` del suo target
  (senza, `modalita giochi` da SSH lasciava acceso il menu con la scheda
  video in mano, e il gioco non poteva disegnare).

### Le unità dei programmi del display

Le tre unità (`menu.service`, `meteo.service`,
`giochi.service`) sono costruite allo stesso modo. Quella del
meteo, riga per riga:

```ini
[Unit]
After=splash.service systemd-user-sessions.service network.target
After=getty@tty1.service pc-grafica.service   # chi era su tty1 deve aver finito
Requires=dev-fb0.device        # il framebuffer con i permessi già dati da udev
After=dev-fb0.device           # (i giochi: dev-dri-card0.device)
PartOf=meteo.target     # fermare il target ferma anche il programma
After=menu.service      # ordine fisso: il vecchio si ferma prima che parta il nuovo

[Service]
User=utente                    # niente root: gruppi video e input
WorkingDirectory=~
ExecStart=/usr/bin/meteo
TTYPath=/dev/tty1              # la console del display come terminale
TTYReset=yes
StandardInput=tty              # ... e di controllo: così si può metterla in modo grafico
StandardOutput=journal
StandardError=journal
SuccessExitStatus=10           # Esc: "torna al menu" è un successo
ExecStopPost=+/usr/libexec/modalita/dopo meteo   # "+" = come root
```

L'ordine fra i servizi è sempre nello stesso verso (meteo dopo menu,
giochi dopo menu e meteo, tutti dopo Weston e getty): fra due unità
ordinate systemd esegue lo stop di una prima dello start dell'altra,
qualunque sia il verso del cambio, e così chi esce **rilascia il display
prima** che parta il successivo.

### I codici d'uscita e `dopo`

I programmi del display non hanno i permessi per avviare un target.
Comunicano la scelta con il **codice d'uscita**, dichiarato successo
in `SuccessExitStatus`, e `ExecStopPost=+.../dopo <programma>` (come
root, con `SERVICE_RESULT` ed `EXIT_STATUS` nell'ambiente) decide:

| Programma | Come è finito | `dopo` avvia |
|---|---|---|
| menu | uscita 20 (Invio su Meteo) | `meteo.target` |
| menu | uscita 21 (Invio su Giochi) | `giochi.target` |
| menu | uscita 22 (Invio su PC) | `pc.target` |
| menu | fermato (SIGTERM: cambio di modalità, spegnimento) | niente |
| menu | rotto (errore, segnale) | `pc.target`: almeno un login per entrare |
| meteo o giochi | uscita 10 (Esc) | `menu.target` |
| meteo o giochi | fermato | niente |
| meteo o giochi | rotto | `menu.target` |

Durante lo spegnimento (`systemctl is-system-running` = `stopping`)
`dopo` non avvia niente. Il codice "fermato = 0" richiede una cura nei
programmi Qt: il gestore di segnali di Qt su linuxfb uscirebbe con
`_exit(1)`, che `dopo` leggerebbe come "rotto" (e partirebbe la modalità
PC a ogni cambio). Per questo menu e meteo spengono quel gestore
(`QT_QPA_NO_SIGNAL_HANDLER=1`) e leggono SIGINT e SIGTERM da un
`signalfd`, uscendo con 0.

### tty1, la console e i login di riserva

Il display è la console tty1, contesa fra i programmi grafici e i login.
Le regole:

- **Niente login su tty1 all'avvio.** Il preset `10-custom.preset`
  (`disable getty@.service`) viene letto prima di
  `90-systemd.preset` e impedisce al "preset-all" dell'immagine di
  abilitare `getty@tty1` (un `rm` dei link non bastava: il preset-all gira
  dopo e lo rimetteva). In più `logind.conf.d/custom.conf` mette
  **`NAutoVTs=0`**: logind avvierebbe da sé un login sulla console attiva
  appena la trova libera.
- **Il login di riserva su tty6** resta: è il `ReserveVT=6` di logind,
  raggiungibile con Ctrl+Alt+F6 (da provare sulla scheda con i programmi
  grafici attivi).
- **I programmi grafici prendono tty1 per sé**: la mettono in modo
  grafico (`KD_GRAPHICS`: la console non disegna, niente cursore) e le
  tolgono la tastiera (`K_OFF`), così i tasti non arrivano anche a una
  shell rimasta lì (Su + Invio rieseguirebbe l'ultimo comando!). Lo fanno
  i giochi con `vt.c` e Qt da sé per menu e meteo; all'uscita rimettono
  tutto com'era. Possono farlo senza root perché il servizio dà loro la
  console come terminale di controllo.
- **`getty@tty1` appartiene alla modalità PC** (drop-in
  `getty@tty1.service.d/pc.conf`): `PartOf=pc.target`, e
  fermandosi uccide tutto ciò che è rimasto su tty1 (`pkill -KILL -t
  tty1`) prima che un programma del display prenda la console.

### Le regole udev

| Regola | Cosa fa | Perché |
|---|---|---|
| `70-drm.rules` | `TAG+="systemd"` per `card[0-9]*` (DRM) e `fb[0-9]*` (framebuffer) | crea le unità `dev-dri-card0.device` e `dev-fb0.device`, attive solo quando udev ha finito con il nodo, gruppo `video` compreso. Il 2026-10-13 il menu partiva prima di udev, con `/dev/dri/card0` ancora di root, e lo schermo restava sull'immagine di psplash |
| `71-niente-mouse.rules` | `LIBINPUT_IGNORE_DEVICE=1` ai dispositivi di puntamento (mouse, touchpad, trackpoint, tavolette, touchscreen) che **non** sono anche tastiere; a una tastiera con il touchpad toglie solo le proprietà del puntatore | la stazione si usa solo con la tastiera (dal 2026-10-26). libinput, cioè Weston e Qt, non vede i puntatori; i giochi leggono le tastiere da sé e non cambiano. Una tastiera con la rotella resta anche un puntatore per libinput: Weston avrebbe un puntatore che non si muove |

Per controllare un mouse:
`sudo udevadm info /dev/input/eventN | grep -E "ID_INPUT|LIBINPUT_IGNORE"`.

### Il comando `modalita`

`/usr/bin/modalita` (bash):

- senza argomenti dice quale target è attivo (`menu`, `meteo`, `giochi`,
  `pc` o `nessuna`);
- `modalita <nome>` fa `systemctl --no-block start <nome>.target`;
  se non è root si rilancia con `sudo` (chiede la password di `utente`);
- funziona anche da SSH e dalla seriale;
- l'alias **`menu`** (in `/etc/profile.d/pc.sh`) è `modalita menu`.

Passando dalla modalità PC a un'altra la sessione sul display si chiude,
anche quella da cui si è lanciato il comando se è lì.

### Il diagramma delle modalità

```
                         accensione
                             │
                             ▼
              ┌────────▶  MENU  ◀────────────────────────────┐
              │        Invio │  │ Invio                       │
              │         (20) │  │ (21)                        │ Esc (10)
              │              ▼  ▼                             │ o programma rotto
              │          METEO  GIOCHI ───────────────────────┤
              │                                               │
              │        Invio (22) dal menu,                   │
              │        o menu rotto                           │
              │              │                                │
              │              ▼                                │
              └───────────  PC  (Weston; se non parte: login di testo su tty1)
   icona "Menu",
   "menu", "modalita menu"

   Da SSH o dalla seriale "modalita <nome>" porta in qualunque modalità.
```

## Il programma menu delle modalità

Programma `/usr/bin/menu` (sorgente
`recipes-meteo/meteo/files/src/menu-main.cpp`), C++ con Qt6,
nello stesso pacchetto del meteo, con cui condivide pannelli di vetro,
font, fondi, configurazione e cache.

**Cosa mostra** (schema "lista", stile "oceano", scelti dall'utente il
2026-10-12), sul fondo `sfondo-oceano.png` (mare aperto):

| Colonna di sinistra (un pannello di vetro) | Colonna di destra (tre pannelli) |
|---|---|
| "HomeTerminal System 1.0" | **Meteo**, "Previsioni, aria e pollini" |
| l'ora, grande | **Giochi**, "Invaders, Tetris, Pac-Man, Pong" |
| la data | **PC**, "Terminale grafico: ranger, nvim, gcc" |
| il tempo di adesso (icona, temperatura, descrizione), se il meteo ha già scaricato dati per quel luogo | |
| la città | la voce scelta ha un alone e un bordo turchese |
| "Rete": "Cavo · 192.168.1.50", "WiFi · …" o "Rete non collegata" | |
| "Frecce: scegli · Invio: avvia" | |

**Tasti**: frecce su e sinistra per la voce precedente, giù e destra per
la successiva (in giro); **Invio** esce con 20 + voce. **Esc non fa
niente**: il menu è la casa. **Nessun tempo limite.**

**Come è fatto**:

- `QRasterWindow` a tutto schermo disegnata con `QPainter`, piattaforma
  **linuxfb su `/dev/fb0`** (`schermo.cpp`, comune con il meteo): prima
  di creare l'applicazione controlla di poter aprire `/dev/fb0` (se no
  esce con 1, e `dopo` passa alla modalità PC), nasconde il cursore,
  imposta la tastiera italiana per libinput, spegne il gestore di
  segnali di Qt e blocca SIGINT e SIGTERM, poi li legge da un `signalfd`
  in un `QSocketNotifier` e chiude con 0;
- l'indirizzo di rete ogni 5 secondi con `getifaddrs` (pochi
  microsecondi), e si ridisegna la colonna di sinistra solo se cambia;
- l'orologio: un timer singolo fino al prossimo cambio di minuto;
- cambiando voce si ridisegna **solo la colonna di destra**;
- il meteo viene dalla **cache** di `meteo`
  (`~/.cache/meteo/`), solo se le coordinate della risposta sono
  quelle della città configurata.

Opzioni: `-r <cartella risorse>`, `-f <cartella font>`; per le prove sul
PC `-o file.png` (disegna in un PNG), `-s voce`, `-d cartella dati`, `-T
AAAA-MM-GGThh:mm` (finge l'ora). Lanciare `menu` a mano non serve:
fuori dal suo servizio, scegliendo una voce non succederebbe niente.

La versione LVGL aveva altri schemi e stili (schede, bolle, dock,
varianti dell'oceano, retro, tron); la versione Qt ha solo quello
scelto. I loro fondi sono ancora fra le risorse installate.

## Diagramma: le modalità

```mermaid
stateDiagram-v2
    [*] --> menu: avvio (menu.target)
    menu --> meteo: Invio su Meteo (uscita 20)
    menu --> giochi: Invio su Giochi (uscita 21)
    menu --> pc: Invio su PC (uscita 22) o menu rotto
    meteo --> menu: Esc (uscita 10) o meteo rotto
    giochi --> menu: Esc dalla scelta (uscita 10) o giochi rotto
    pc --> menu: icona Menu, alias menu, modalita menu
    note right of pc
        Weston (pc-grafica.service);
        se non parte, login di testo su tty1
    end note
```

Da SSH o dalla seriale `modalita <nome>` porta in qualunque stato; un
programma fermato da un cambio di modalità o dallo spegnimento esce con 0
e `dopo` non avvia niente.

## Per Claude: aggiungere una modalità

1. `recipes-core/modalita/files/<nome>.target` (`BindsTo=` il suo
   servizio, `Conflicts=` con tutti gli altri target) e
   `<nome>.service` (`User=@UTENTE@`, `TTYPath=/dev/tty1`,
   `StandardInput=tty`, `Requires=`/`After=` il dispositivo del display,
   `PartOf=` il target, `After=` gli altri servizi del display,
   `SuccessExitStatus=10`, `ExecStopPost=+@LIBEXEC@/dopo <nome>`); e il
   nuovo target nei `Conflicts=` degli altri.
2. In `modalita.bb`: `SRC_URI` e il ciclo di `do_install`.
3. In `dopo`: i casi `<nome>:success:10` (menu) e `<nome>:*` (rotto).
4. In `modalita`: il nome fra quelli ammessi.
5. Nel menu (`menu-main.cpp`): una voce in `modi[]`, l'icona
   `menu-<id>-96.png` (da `crea-risorse`), il codice d'uscita 20 + voce, e
   il caso in `dopo`.
6. Nomi senza il nome del progetto.

## Per Claude: i file

| File | Cosa |
|---|---|
| `recipes-core/modalita/files/*.target`, `*.service` | i target e i servizi del display |
| `files/dopo` | cosa avviare dopo un programma del display |
| `files/modalita` | il comando |
| `files/10-custom.preset`, `logind-hometerminal.conf` (installato come `logind.conf.d/custom.conf`), `getty-tty1-hometerminal.conf` (installato come `getty@tty1.service.d/pc.conf`) | il login su tty1 solo nella modalità PC |
| `files/70-drm.rules`, `71-niente-mouse.rules` | dispositivi del display come unità; niente mouse |
| `recipes-meteo/meteo/files/src/menu-main.cpp` | il programma `menu` |
