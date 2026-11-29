---
status: draft
last_updated: 2026-11-23
phase: coding
related: [11-giochi/overview.md, 09-modalita-e-menu/context.md, 11-giochi/changelog.md]
---


# Contesto — 11-giochi: i giochi

Ricavato dal manuale (`docs/HomeTerminal-Manuale.pdf`) e completato con le note per Claude in fondo. La fonte che vince resta il codice del layer.

## giochi

Recipe `recipes-giochi/giochi`: un solo programma in C,
`/usr/bin/giochi`, con i collegamenti `invaders`,
`tetris`, `pacman`, `pong` che aprono direttamente un
gioco. Dipende solo da **libc, libm e libdrm**: niente font né immagini,
il carattere 5×7 e gli sprite sono nel programma. Circa 2 MB di memoria
(i due buffer dello schermo da 768 KB, il campo di Space Invaders, la
maschera dei muri di Pac-Man).

### La struttura

| File | Cosa |
|---|---|
| `giochi.c` | il programma: la scelta del gioco, il ritmo, i tasti, Esc |
| `gioco.h` | l'interfaccia di un gioco (`gioco_t`): nome, id, una riga per la scelta, `entra`, `passo`, `disegna`, `esci`, `record`, `icona` 64×64, il nome del record |
| `invaders.c`, `tetris.c`, `pacman.c`, `pong.c` | i quattro giochi: regole, tabelle degli originali, disegno |
| `schermo.c` | DRM: due *dumb buffer* RGB565 sul modo già impostato, page flip al vblank; all'uscita rimette il CRTC com'era |
| `tastiera.c` | evdev: apre i `/dev/input/event*` che hanno il tasto Spazio (le tastiere: il pulsante POWER, per esempio, non ce l'ha), non bloccanti; se la tastiera manca o si stacca, riprova ogni 2 s |
| `grafica.c` | sprite da stringhe, rettangoli, sfumature, font 5×7, sul campo (1 byte per pixel) e sullo schermo (RGB565) |
| `record.c` | i record in `~/.local/share/giochi/<gioco>.record` |
| `vt.c` | tty1 in modo grafico e senza tastiera finché il programma gira |
| `pc.c`, `vt-pc.c` | la prova sul PC (`make pc`) |

**Ritmo fisso**: i giochi fanno **60 passi al secondo misurati con
l'orologio**, qualunque sia il refresh del display (il Raystar va a circa
66 Hz); si disegna una volta per fotogramma. Prima Space Invaders faceva
un passo per fotogramma ed era il 10% più veloce dell'originale. Un
fotogramma ogni tanto non ha nessun passo: i tasti premuti si tengono per
il passo dopo.

**Niente cambi di modo**: `schermo.c` usa il modo già impostato sul CRTC
(se è almeno 800×480) invece del "preferito" del connettore, così aprire
i giochi è solo un altro buffer, non uno spegnimento e una
riprogrammazione dell'uscita HDMI. I lati di ogni gioco si ridisegnano
solo quando cambia un valore; il campo a ogni fotogramma.

**Per aggiungere un gioco**: un file in `src/` che definisce un `gioco_t`,
il suo nome in `giochi[]` di `giochi.c`, e nel Makefile in `OGGETTI`,
`GIOCHI` e nella regola `pc`.

### Space Invaders (Taito, 1978)

- 55 invasori in 5 file da 11: calamari in alto (30 punti), due file di
  granchi (20), due di polpi (10).
- La formazione si muove a scatti di 2 pixel, **un invasore per
  fotogramma**: meno ne restano, più va veloce; l'ultimo corre. Quando
  uno tocca il bordo, tutti scendono di 8 e cambiano verso.
- **Tre tipi di colpo alieno** (al massimo uno per tipo): il "rotante"
  parte sopra il cannone, lo "stantuffo" e lo "zig-zag" seguono le tabelle
  di colonne dell'originale. Più alto il punteggio, più spesso sparano.
- Il cannone ha **un colpo solo** sullo schermo; due colpi che si
  incontrano si distruggono.
- **Quattro scudi** che si sbriciolano, nuovi a ogni ondata.
- **Disco volante** ogni 25 s circa: 50, 100, 150 o 300 punti secondo il
  numero di colpi sparati (300 al 23° colpo, e poi ogni 15).
- **3 vite**, una in più a 1500 punti; se gli invasori arrivano
  all'altezza del cannone la partita finisce. Ogni nuova ondata parte più
  in basso.
- Il campo dell'originale, 224×240, ingrandito ×2 e centrato, con le
  fasce colorate della pellicola (rosso in alto, verde in basso).

### Tetris (NES, Nintendo 1989)

- Campo 10×20, sette pezzi; **rotazione "Nintendo"**, senza "calci" contro
  i muri; **estrazione** della NES (stesso pezzo due volte di fila nel
  3,6% dei casi).
- **Gravità** in fotogrammi per riga secondo il livello (48, 43, 38 ... 1
  dal 29), **nessun ritardo di blocco**.
- **DAS** della NES: un passo subito, poi dopo 16 fotogrammi e ogni 6.
- **Punti**: 40, 100, 300, 1200 per 1, 2, 3, 4 righe, per (livello + 1);
  un livello ogni 10 righe, partendo da quello scelto sul titolo (0–9).
  Giù tenuto: 1 punto per riga.
- In più rispetto alla NES: **Spazio** fa cadere il pezzo (2 punti per
  riga), i colori dei pezzi sono quelli di oggi. In pausa il campo si
  nasconde, come sulla NES.

### Pac-Man (Namco, 1980)

- Il labirinto dell'originale (28×31 caselle): 240 puntini (10 punti), 4
  pillole (50), il tunnel ai lati, la casa dei fantasmi.
- **Quattro fantasmi con il loro bersaglio**: Blinky (rosso) punta a
  Pac-Man, Pinky (rosa) 4 caselle davanti a lui, Inky (azzurro) il punto
  simmetrico di Blinky rispetto a 2 caselle davanti a Pac-Man, Clyde
  (arancio) come Blinky ma a meno di 8 caselle torna nel suo angolo. Con
  Pac-Man rivolto in su, Pinky e Inky sbagliano anche a sinistra, come
  nell'originale.
- **Dispersione e caccia** a tempo con le tabelle dell'originale; a ogni
  cambio i fantasmi invertono la marcia.
- Una **pillola** li rende blu per un tempo che cala coi livelli; mangiarli
  vale 200, 400, 800, 1600 punti; gli occhi tornano a casa.
- Velocità dell'originale per Pac-Man e fantasmi; "Cruise Elroy" (Blinky
  accelera con pochi puntini); uscita dalla casa a contatori; **frutta**
  dopo 70 e 170 puntini (da 100 a 5000 punti).
- **3 vite**, una in più a 10000. Semplificazioni dichiarate: i fantasmi
  decidono al centro della casella, Pac-Man non "taglia" le curve (la
  direzione premuta resta prenotata finché si può girare).

### Ping-pong (Pong, Atari 1972)

- Bianco su nero, rete tratteggiata, punteggi grandi.
- La **racchetta è divisa in 8 parti**: dritta al centro, sempre più
  inclinata verso le punte; la palla accelera dopo 4 e 12 colpi; le
  racchette non arrivano fino in cima.
- **Vince chi arriva a 11.** 1 giocatore contro il computer (che si può
  battere) o 2 sulla stessa tastiera; il "record" sono le partite vinte
  contro il computer.

## Per Claude: dove mettere le mani

- Un gioco nuovo: un file in `src/` con un `gioco_t` (`gioco.h`), il nome
  in `giochi[]` di `giochi.c`, nel `Makefile` in `OGGETTI`, `GIOCHI` (il
  collegamento `/usr/bin/<id>`) e nella regola `pc`. Il collegamento ha
  il nome esatto dell'id (`giochi.c` confronta `argv[0]` con l'id).
- Niente font né immagini da file: tutto nel programma (sprite come
  stringhe di `#`).
- Prova: `make -C recipes-giochi/giochi/files/src pc` (in
  `build/giochi-pc/`, mai in `src/`).
- Non aprire una seconda volta la scheda video né cambiare modo: i
  passaggi fra programmi DRM sono il momento delicato.
