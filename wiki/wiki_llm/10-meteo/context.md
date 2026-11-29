---
status: draft
last_updated: 2026-11-29
phase: coding
related: [10-meteo/overview.md, 09-modalita-e-menu/context.md, 12-modalita-pc/context.md, 10-meteo/changelog.md]
---


# Contesto — 10-meteo: meteo e meteo-imposta

Ricavato dal manuale (`docs/HomeTerminal-Manuale.pdf`) e completato con le note per Claude in fondo. La fonte che vince resta il codice del layer.

## meteo e meteo-imposta

Recipe `recipes-meteo/meteo`: tre programmi C++ con Qt6
(`meteo`, `menu`, `meteo-imposta`), i PNG in
`/usr/share/meteo/`, la configurazione `/etc/meteo.conf`.
`RDEPENDS`: `qtbase-plugins` (linuxfb, wayland, offscreen, il backend TLS
di OpenSSL), `ttf-roboto`, `ca-certificates`. Stato: **provato sul PC**
(anche il download https dal rootfs vero), mai avviato sulla scheda nella
versione Qt.

### La dashboard

Stile **Frutiger Aero**: pannelli di vetro semitrasparente (si vede il
fondo sfocato, con una tinta, un riflesso in alto, un bordo chiaro e
un'ombra) su paesaggi luminosi. Quattro temi; quello predefinito è **prato**,
con la città **Roma**.

| Tema | Fondo | Vetro e testo | Disposizione |
|---|---|---|---|
| **cielo** | cielo azzurro con sole, nuvole, bolle | chiaro, testo blu notte | barra con città, data e ora; "adesso" a sinistra; i dettagli in riquadri a griglia a destra; ore e giorni in basso |
| **prato** | colline verdi sotto il cielo | chiaro, testo scuro | colonna "adesso" con i dettagli in righe; a destra il grafico delle 24 ore, il sole (arco con alba, tramonto, luna), aria e pollini, i sette giorni |
| **acqua** | fondale con raggi di luce e bolle | blu scuro, testo bianco | "adesso"; orologio grande con data, città, alba e tramonto; i dettagli in bolle rotonde; ore e giorni in basso |
| **aurora** | notte stellata con aurora | quasi nero, testo bianco, accento verde | riquadri uguali: adesso, orologio con sole e luna, vento con la rosa, 12 ore, aria e pollini, settimana con le barre minima-massima |

**I temi si adattano ai dati scelti** (dal 2026-10-25): ogni tema tiene la
sua disposizione e la riempie con ciò che c'è. I pannelli presenti
prendono lo spazio di quelli tolti (le altezze si dividono in
proporzione; riquadri e bolle si rimettono in griglia), caratteri, rosa
dei venti, arco del sole e icone crescono con il pannello, e in un
pannello alto i giorni passano da colonne a righe. Nei riquadri stretti le
note hanno una versione corta ("NE · raff. 8"). Senza niente, "adesso"
in grande.

Una **riga di stato** in ogni tema dice com'è la rete:

| Riga | Significa |
|---|---|
| `Aggiornato alle 14:20 · prossimo 14:50` | tutto a posto |
| `Senza rete · dati delle 14:20 · riprovo 14:51` | l'ultimo tentativo è fallito, si mostrano gli ultimi dati buoni |
| `Nessuna connessione · riprovo alle 14:51` | nessun dato mai arrivato, l'ultimo tentativo è fallito |
| `In attesa dei dati · riprovo alle …` | appena partito, il primo download in corso |

### I dati

Da **Open-Meteo**, gratuito e senza chiave (uso non commerciale), solo
https:

| Servizio | Cosa |
|---|---|
| `api.open-meteo.com/v1/forecast` | **adesso**: temperatura e percepita, umidità, punto di rugiada, pressione al livello del mare e al suolo, vento (velocità, direzione, raffiche), nuvole, visibilità, UV, precipitazione (pioggia, rovesci, neve), codice del tempo, giorno/notte; **24 ore**: temperatura, probabilità e quantità di pioggia, tempo; **7 giorni**: massima e minima (anche percepite), tempo, pioggia (mm, ore, probabilità), vento massimo e direzione dominante, UV massimo, alba, tramonto, durata del giorno e del sole |
| `air-quality-api.open-meteo.com/v1/air-quality` | indice europeo della qualità dell'aria, PM2,5, PM10, ozono, biossido di azoto e di zolfo, monossido di carbonio, **pollini** (ontano, betulla, graminacee, artemisia, olivo, ambrosia; solo in Europa e in stagione) |

In più, calcolata dal programma: la **fase lunare** con l'illuminazione.
Fuso `Europe/Rome`, vento in km/h; le descrizioni italiane dei codici del
tempo (WMO), le categorie di UV e qualità dell'aria sono in `meteo.cpp`.

**Aggiornamento**: ogni **30 minuti**; se fallisce, ogni **minuto** finché
non riesce. `QNetworkAccessManager` lavora nel ciclo degli eventi, senza
thread propri, con un timeout di 30 s: l'interfaccia non si ferma mai.
Conta il servizio delle previsioni; se manca solo quello dell'aria si
tiene l'ultima qualità dell'aria buona. Il servizio dell'aria si chiede
solo se aria o pollini sono sulla schermata.

**Cache**: l'ultima risposta buona si salva in `~/.cache/meteo/`
(con `QSaveFile`: mai mezzo file) e alla partenza si mostra subito, anche
senza rete, **se è dello stesso luogo** (coordinate entro un decimo di
grado: Open-Meteo risponde con il punto della sua griglia). All'accensione,
finché NTP non ha messo l'ora giusta, https può fallire per certificati
"non ancora validi": si riprova da soli ogni minuto.

**Costo**: si ridisegna quando arrivano dati nuovi, quando si cambia tema,
quando cambia lo stato della rete e una volta al minuto per l'orologio;
per il resto il programma dorme.

### La configurazione

Due file, letti uno dopo l'altro alla partenza (meteo e menu), con righe
`chiave = valore`:

| File | Chi lo scrive |
|---|---|
| `/etc/meteo.conf` | la distro (Roma, prato); a mano con `sudo nvim` |
| `~/.config/meteo.conf` | `meteo-imposta`; vale **sopra** l'altro, chiave per chiave |

```
citta = Roma
latitudine = 41.8919
longitudine = 12.5113
tema = prato
dati = ore giorni umidita vento pressione uv visibilita sole aria pollini
```

I dati possibili (città, ora e tempo di adesso ci sono sempre):

| Nel file | Sulla schermata |
|---|---|
| `ore` | grafico delle prossime 24 (o 12) ore: temperatura, probabilità di pioggia |
| `giorni` | i prossimi 7 giorni (meno se manca il posto): tempo, massima e minima, pioggia |
| `umidita` | umidità e punto di rugiada |
| `vento` | velocità, direzione (con la rosa se c'è posto), raffiche |
| `pressione` | al livello del mare e al suolo |
| `pioggia` | la pioggia di oggi: millimetri e probabilità |
| `uv` | indice UV adesso e massimo di oggi |
| `visibilita` | visibilità e nuvole |
| `sole` | alba, tramonto, durata del giorno, fase lunare |
| `aria` | indice europeo, PM2,5, PM10, ozono, NO2 |
| `pollini` | i più alti |

Senza la riga `dati` valgono i **predefiniti**: tutto tranne la pioggia
di oggi (la dashboard com'era prima della scelta). I numeri si leggono e
si scrivono sempre con il punto, qualunque sia la lingua (`uselocale` in
`conf.cpp`). Il file dell'utente si scrive accanto e si rinomina (`open`,
`write`, `fsync`, `rename`): chi legge trova sempre il vecchio o il nuovo,
mai mezzo.

### Il codice

| File | Cosa |
|---|---|
| `meteo-main.cpp` | `meteo`: configurazione, finestra, tasti, orologio, riga di stato |
| `rete.cpp`, `rete.h` | download, cache, tempi (`RETE_INTERVALLO` 30 min, `RETE_RIPROVA` 60 s) |
| `meteo.cpp`, `meteo.h` | lettura del JSON (`QJsonDocument`), codici WMO, UV, qualità dell'aria, fase lunare, cache per il menu |
| `disegno.cpp`, `disegno.h` | il pannello di vetro (`Pannello`), ombre, font, icone, orologio, grafico delle ore, giorni, rosa dei venti, arco del sole, aria |
| `temi.cpp`, `temi.h` | i quattro temi: colori e disposizioni adattive |
| `conf.cpp`, `conf.h` | lettura dei due file e scrittura di quello dell'utente, comune ai tre programmi |
| `schermo.cpp`, `schermo.h` | comune a meteo e menu: linuxfb, segnali, finestra a tutto schermo, PNG per le prove |
| `menu-main.cpp` | `menu` |
| `imposta.cpp`, `imposta.h`, `imposta-main.cpp` | `meteo-imposta`: logica e disegno; finestra Wayland e rete |
| `imposta-pc.cpp` | la sua prova sul PC (`meteo-imposta-pc`, costruito ma non installato) |
| `CMakeLists.txt` | una libreria statica `comune` e i programmi (bitbake con `qt6-cmake`) |
| `../risorse/crea-risorse` | genera fondi, vetri e icone (Python e Pillow, sul PC) |
| `../pc/prova-sul-pc` | la prova sul PC sotto qemu-arm |

Opzioni di `meteo`: `-t tema`, `-c file` (solo quella
configurazione), `-r risorse`, `-f font`, `-l` (elenca i temi); per le
prove `-o file.png`, `-d cartella`, `-T ora finta`. Tasti: **Esc** esce con
10 (torna al menu), **frecce sinistra/destra** cambiano tema (fino alla
prossima partenza: quello di partenza è nella configurazione). Ctrl+C e
SIGTERM chiudono pulito con 0.

### Come si ottiene il vetro senza GPU

Una sfocatura vera in tempo reale costerebbe troppo al Cortex-A8. Il
trucco:

1. per ogni tema lo script `crea-risorse` prepara sul PC, oltre al fondo
   `sfondo-<tema>.png`, una sua copia **già sfocata**, `vetro-<tema>.png`;
2. un pannello si riempie con quell'immagine usata come pennello **nella
   posizione del fondo vero**, dentro un rettangolo arrotondato (bordi
   lisci): attraverso il "vetro" si vede lo stesso paesaggio, sfocato;
3. sopra, una tinta semitrasparente, un riflesso sfumato in alto e il
   bordo chiaro;
4. sotto, l'**ombra**: il rettangolo arrotondato sfocato con tre passate di
   sfocatura a scatola (quasi una gaussiana), **calcolata una volta** per
   misura e colore e tenuta in memoria.

Così un pannello costa quanto disegnare un'immagine. Le immagini sono
caricate una volta e tenute in memoria; i fondi sono già ridotti a
RGB565 con un retino ordinato, per non avere bande nei cieli sfumati. I
font sono **Roboto** Light, Regular e Medium (`ttf-roboto`) caricati da
file. Le **icone** del tempo (sole, luna, sole e nuvola, luna e nuvola,
nuvola, nebbia, pioviggine, pioggia, neve, temporale) a 128, 64, 40 e 24
px, più la freccia del vento e le icone del menu: tutte disegnate dallo
script, nessuna presa altrove.

### `meteo-imposta`

La finestra delle impostazioni del meteo nella scrivania (icona
**Meteo**): un client Wayland (QtGui, buffer in memoria condivisa, niente
GL), solo tastiera, che salva `~/.config/meteo.conf`. Senza sudo:
il meteo gira come `utente`, lo stesso utente della scrivania.

| Parte | Cosa fa |
|---|---|
| **Città** | si scrive il nome e Invio (o "Cerca"): il geocoding di Open-Meteo (`geocoding-api.open-meteo.com/v1/search`, in italiano) dà fino a **sei luoghi** con provincia, regione e nazione; si sceglie con frecce e Invio. Nel file vanno nome e coordinate (quattro decimali) |
| **Dati sulla schermata** | le undici caselle della tabella sopra |
| **Tema** | le frecce "‹ ›" accanto al nome |
| **Anteprima** | a destra la dashboard **vera** (lo stesso `temi.cpp`), disegnata a 800×480 e ridotta, con i dati della cache o, dopo un cambio di città, con quelli scaricati apposta; si ridisegna solo quando cambia qualcosa |
| **Salva** (o Ctrl+S) | scrive il file; se la città è cambiata, le previsioni scaricate per l'anteprima diventano la cache del meteo (il menu le mostra subito); senza, la cache vecchia si toglie |
| **Chiudi** (o Esc) | con modifiche non salvate prima avvisa; una seconda volta esce senza salvare |

Senza rete la ricerca dice che non riesce e l'anteprima resta senza dati;
caselle e tema si salvano lo stesso. A finestra ferma il programma dorme
(niente timer; il cursore della casella non lampeggia, apposta).

## Per Claude: dove mettere le mani

| Cosa | Dove |
|---|---|
| città e tema predefiniti | `files/meteo.conf` (diventa `/etc/meteo.conf`) e i predefiniti in `conf.cpp` |
| percorsi | `conf.h` (`CONF_FILE` = `/etc/meteo.conf`), `conf.cpp` (`~/.config/meteo.conf`), `meteo.cpp` (`~/.cache/meteo`), `disegno.cpp` (`/usr/share/meteo`) |
| URL e tempi di Open-Meteo | `rete.cpp`, `rete.h` |
| un tema | `temi.cpp` (colori in `Tema`, disposizione) e i suoi fondi in `risorse/crea-risorse` |
| fondi, vetri, icone | `risorse/crea-risorse` (Pillow, sul PC), poi i PNG nel layer |
| un dato nuovo sulla schermata | `conf.h` (`DATO_*`), `conf.cpp` (nomi), `temi.cpp`, `imposta.cpp` (casella) |
| la prova sul PC | `files/pc/prova-sul-pc` |

Il programma `menu` sta nella stessa recipe e usa `disegno.cpp`,
`conf.cpp`, `meteo.cpp` e `schermo.cpp`. I numeri della configurazione
sempre con il punto (`uselocale`).
