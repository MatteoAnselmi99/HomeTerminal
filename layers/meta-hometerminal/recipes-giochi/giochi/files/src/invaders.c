/*
 * invaders - Space Invaders per la stazione (un gioco di giochi.c,
 * vedi gioco.h), in C senza librerie grafiche.
 *
 * Le regole dell'originale (Taito, 1978):
 *   - 55 invasori in 5 file da 11: in alto i calamari (30 punti), poi due
 *     file di granchi (20) e due di polpi (10).
 *   - La formazione avanza a scatti di 2 pixel, ma a ogni fotogramma si
 *     muove un solo invasore: meno ne restano, piu' la formazione e'
 *     veloce. L'ultimo rimasto corre (3 pixel a destra, 2 a sinistra).
 *     Quando uno tocca il bordo, tutti scendono di 8 e cambiano verso.
 *   - Tre tipi di colpo alieno, al massimo uno per tipo sullo schermo: il
 *     "rotante" parte dalla colonna sopra il cannone, lo "stantuffo" e lo
 *     "zig-zag" seguono le tabelle di colonne dell'originale. Lo
 *     stantuffo non spara se resta un solo invasore, lo zig-zag mentre
 *     passa il disco volante. Piu' alto il punteggio, piu' spesso sparano;
 *     con 8 invasori o meno i colpi scendono piu' veloci.
 *   - Il cannone ha un solo colpo sullo schermo. Un colpo del cannone che
 *     incontra un colpo alieno li distrugge entrambi.
 *   - Quattro scudi che si sbriciolano sotto i colpi di tutti e sotto gli
 *     invasori che ci passano sopra; tornano nuovi a ogni ondata.
 *   - Il disco volante passa in alto ogni 25 secondi circa, se restano
 *     almeno 8 invasori: 50, 100, 150 o 300 punti a seconda di quanti
 *     colpi si sono sparati (300 al 23esimo colpo e poi ogni 15). Entra da
 *     destra o da sinistra secondo i colpi pari o dispari.
 *   - 3 vite, una in piu' a 1500 punti. Se gli invasori arrivano all'altezza
 *     del cannone la partita finisce, con qualunque numero di vite.
 *   - Ogni nuova ondata parte piu' in basso (tabella dell'originale), fino
 *     a ricominciare.
 *   - Le fasce colorate della pellicola sullo schermo dell'originale: rosso
 *     in alto, verde in basso (scudi, cannone, vite), bianco in mezzo.
 * Niente suono: la scheda non ha un'uscita audio.
 *
 * Tasti: frecce sinistra/destra muovono, spazio spara (e inizia la
 * partita), P pausa; Esc (giochi.c) torna alla scelta del gioco.
 *
 * Il campo di gioco e' quello dell'originale, 224 pixel di larghezza,
 * alto 240 (senza le scritte, che stanno ai lati), disegnato a scala 2 al
 * centro dello schermo 800x480. Il record resta in
 * ~/.local/share/giochi/invaders.record.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gioco.h"
#include "grafica.h"
#include "record.h"

/* --- il campo --------------------------------------------------------- */

#define CL 224                          /* larghezza logica */
#define CA 240                          /* altezza logica */
#define SCALA 2
#define CX ((SCHERMO_L - CL * SCALA) / 2)   /* 176: inizio a schermo */

#define Y_ROSSO 32                      /* fasce della pellicola */
#define Y_VERDE 168
#define Y_UFO 20
#define Y_FORMAZIONE 48
#define Y_SCUDI 176
#define Y_GIOCATORE 208
#define Y_TERRA 220
#define Y_VITE 226
#define Y_ALTO 28                       /* il colpo del cannone esplode qui */
#define X_MIN 8                         /* bordi della formazione */
#define X_MAX 216
#define CELLA 16                        /* passo fra gli invasori */
#define LARGO 12                        /* larghezza utile di un invasore */
#define RIGHE 5
#define COLONNE 11

#define FOTOGRAMMI_UFO 1536             /* ~25 s */

static uint8_t campo_px[CA * CL];
static uint8_t scudi_px[CA * CL];
static campo_t campo = { campo_px, CL, CA };
static campo_t scudi = { scudi_px, CL, CA };
#define SCUDO(x, y) scudi_px[(y) * CL + (x)]

/* --- gli sprite (dalla grafica dell'originale) ------------------------ */

static const char *const CALAMARO_A[] = {
    "...##...", "..####..", ".######.", "##.##.##",
    "########", "..#..#..", ".#.##.#.", "#.#..#.#",
};
static const char *const CALAMARO_B[] = {
    "...##...", "..####..", ".######.", "##.##.##",
    "########", ".#.##.#.", "#......#", ".#....#.",
};
static const char *const GRANCHIO_A[] = {
    "..#.....#..", "...#...#...", "..#######..", ".##.###.##.",
    "###########", "#.#######.#", "#.#.....#.#", "...##.##...",
};
static const char *const GRANCHIO_B[] = {
    "..#.....#..", "#..#...#..#", "#.#######.#", "###.###.###",
    "###########", ".#########.", "..#.....#..", ".#.......#.",
};
static const char *const POLPO_A[] = {
    "....####....", ".##########.", "############", "###..##..###",
    "############", "...##..##...", "..##.##.##..", "##........##",
};
static const char *const POLPO_B[] = {
    "....####....", ".##########.", "############", "###..##..###",
    "############", "..###..###..", ".##..##..##.", "..##....##..",
};
static const char *const CANNONE[] = {
    "......#......", ".....###.....", ".....###.....", ".###########.",
    "#############", "#############", "#############", "#############",
};
static const char *const UFO[] = {
    ".....######.....", "...##########...", "..############..",
    ".##.##.##.##.##.", "################", "..###..##..###..",
    "...#........#...",
};
static const char *const SCUDO_S[] = {
    "....##############....", "...################...",
    "..##################..", ".####################.",
    "######################", "######################",
    "######################", "######################",
    "######################", "######################",
    "######################", "######################",
    "#######........#######", "######..........######",
    "#####............#####", "#####............#####",
};
static const char *const ESPLOSIONE[] = {
    "....#...#....", ".#...#.#...#.", "..#.......#..", "...#.....#...",
    "##.........##", "...#.....#...", "..#.#...#.#..", ".#..#...#..#.",
};
static const char *const MORTE_A[] = {
    "..#.......#.....", "#....#..#....#..", "..#..#.#...#....",
    ".#.##.##..#..#..", "#.##########.#..", ".############...",
    "##############..", "################",
};
static const char *const MORTE_B[] = {
    "#.....#...#..#..", "..#.......#.....", ".#...##.#.....#.",
    "...#######....#.", "..###########...", ".#############..",
    "##############.#", "################",
};
/* esplosione del colpo del cannone in alto o su uno scudo (anche come
 * maschera che "morde" lo scudo) */
static const char *const BOTTO_ALTO[] = {
    "#...#..#", "..#...#.", ".######.", "########",
    ".######.", "..#..#..", ".#...#..", "#..#...#",
};
/* esplosione di un colpo alieno a terra o su uno scudo */
static const char *const BOTTO_BASSO[] = {
    "#...#.", "..#..#", ".####.", "######",
    ".####.", "#.##.#", "..#...", "#...#.",
};
/* i tre colpi alieni, 3x7, quattro fotogrammi ciascuno */
static const char *const ROTANTE[4][7] = {
    { ".#.", ".#.", ".#.", "##.", ".#.", ".#.", ".#." },
    { ".#.", ".#.", ".#.", ".#.", ".##", ".#.", ".#." },
    { ".#.", "##.", ".#.", ".#.", ".#.", ".#.", ".#." },
    { ".#.", ".#.", ".##", ".#.", ".#.", ".#.", ".#." },
};
static const char *const STANTUFFO[4][7] = {
    { "###", ".#.", ".#.", ".#.", ".#.", ".#.", ".#." },
    { ".#.", ".#.", "###", ".#.", ".#.", ".#.", ".#." },
    { ".#.", ".#.", ".#.", ".#.", "###", ".#.", ".#." },
    { ".#.", ".#.", ".#.", ".#.", ".#.", ".#.", "###" },
};
static const char *const ZIGZAG[4][7] = {
    { ".#.", "#..", ".#.", "..#", ".#.", "#..", ".#." },
    { "#..", ".#.", "..#", ".#.", "#..", ".#.", "..#" },
    { ".#.", "..#", ".#.", "#..", ".#.", "..#", ".#." },
    { "..#", ".#.", "#..", ".#.", "..#", ".#.", "#.." },
};

static sprite_t s_alieno[3][2], s_cannone, s_ufo, s_scudo, s_esplosione, s_morte[2],
    s_botto_alto, s_botto_basso, s_colpo[3][4];

static void carica_sprite(void)
{
    sprite_carica(&s_alieno[0][0], CALAMARO_A, 8);
    sprite_carica(&s_alieno[0][1], CALAMARO_B, 8);
    sprite_carica(&s_alieno[1][0], GRANCHIO_A, 8);
    sprite_carica(&s_alieno[1][1], GRANCHIO_B, 8);
    sprite_carica(&s_alieno[2][0], POLPO_A, 8);
    sprite_carica(&s_alieno[2][1], POLPO_B, 8);
    sprite_carica(&s_cannone, CANNONE, 8);
    sprite_carica(&s_ufo, UFO, 7);
    sprite_carica(&s_scudo, SCUDO_S, 16);
    sprite_carica(&s_esplosione, ESPLOSIONE, 8);
    sprite_carica(&s_morte[0], MORTE_A, 8);
    sprite_carica(&s_morte[1], MORTE_B, 8);
    sprite_carica(&s_botto_alto, BOTTO_ALTO, 8);
    sprite_carica(&s_botto_basso, BOTTO_BASSO, 8);
    for (int f = 0; f < 4; f++) {
        sprite_carica(&s_colpo[0][f], ROTANTE[f], 7);
        sprite_carica(&s_colpo[1][f], STANTUFFO[f], 7);
        sprite_carica(&s_colpo[2][f], ZIGZAG[f], 7);
    }
}

/* --- tabelle dell'originale ------------------------------------------ */

/* colonne (da 1) da cui partono stantuffo e zig-zag */
static const int tab_stantuffo[16] = { 1, 7, 1, 1, 1, 4, 11, 1, 6, 3, 1, 1, 11, 9, 2, 8 };
static const int tab_zigzag[15] = { 11, 1, 6, 3, 1, 1, 11, 9, 2, 8, 2, 11, 4, 7, 10 };
/* punti del disco volante, secondo i colpi sparati */
static const int tab_ufo[15] = {
    100, 50, 50, 100, 150, 100, 100, 50, 300, 100, 100, 100, 50, 150, 100,
};
/* quanto piu' in basso parte ogni ondata (dalla seconda in poi l'originale
 * usa 0x60, 0x50, 0x48... rispetto a 0x78) */
static const int tab_ondate[9] = { 0, 24, 40, 48, 48, 48, 56, 56, 56 };
static const int punti_fila[3] = { 30, 20, 10 };

/* --- lo stato --------------------------------------------------------- */

enum { TITOLO, GIOCO, MORTE, ONDATA, FINE };

typedef struct {
    int vivo, x, y, anim;
} alieno_t;

typedef struct {
    int attivo, x, y, anim;
    int botto;          /* > 0: sta esplodendo (fotogrammi rimasti) */
} colpo_t;

static int stato = TITOLO, pausa, timer;
static unsigned long fotogramma;
static int punti, record, vite, vita_extra, ondata, invasione;
static int colpi_sparati;

static alieno_t alieni[RIGHE][COLONNE];
static int vivi, verso, scendi, cursore;
static struct { int timer, x, y; } esplosione;

static int gx;                                  /* x del cannone */
static colpo_t colpo;                           /* colpo del cannone */
static colpo_t colpi_alieni[3];                 /* rotante, stantuffo, zig-zag */
static int da_ultimo_sparo, i_stantuffo, i_zigzag;

static struct {
    int attivo, x, verso, punti_timer, valore, timer;
} ufo;

static int tipo_fila(int r)
{
    return r == 0 ? 0 : r < 3 ? 1 : 2;
}

static int x_sprite(int r, int x)
{
    return x + (LARGO - s_alieno[tipo_fila(r)][0].l) / 2;
}

/* --- record ---------------------------------------------------------- */

static void salva_record(void)
{
    record_salva("invaders", record);
}

/* --- inizio partita e ondate ------------------------------------------ */

static void metti_scudi(void)
{
    memset(scudi_px, 0, sizeof(scudi_px));
    for (int i = 0; i < 4; i++)
        campo_sprite(&scudi, &s_scudo, 32 + i * 45, Y_SCUDI);
}

static void nuova_ondata(void)
{
    int k = ondata < 9 ? ondata : 1 + (ondata - 1) % 8;
    for (int r = 0; r < RIGHE; r++)
        for (int c = 0; c < COLONNE; c++)
            alieni[r][c] = (alieno_t){ 1, 24 + c * CELLA, Y_FORMAZIONE + tab_ondate[k] + r * CELLA, 0 };
    vivi = RIGHE * COLONNE;
    verso = 1;
    scendi = 0;
    cursore = 0;
    esplosione.timer = 0;
    metti_scudi();
    memset(&colpo, 0, sizeof(colpo));
    memset(colpi_alieni, 0, sizeof(colpi_alieni));
    memset(&ufo, 0, sizeof(ufo));
    ufo.timer = FOTOGRAMMI_UFO;
    da_ultimo_sparo = 0;
    gx = 16;
}

static void nuova_partita(void)
{
    punti = 0;
    vite = 3;
    vita_extra = 0;
    ondata = 0;
    invasione = 0;
    colpi_sparati = 0;
    i_stantuffo = i_zigzag = 0;
    nuova_ondata();
    stato = GIOCO;
}

static void aggiungi_punti(int n)
{
    punti += n;
    if (!vita_extra && punti >= 1500) {
        vita_extra = 1;
        vite++;
    }
    if (punti > record)
        record = punti;
}

/* --- collisioni ------------------------------------------------------ */

static int sovrapposti(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh)
{
    return ax < bx + bw && bx < ax + aw && ay < by + bh && by < ay + ah;
}

/* il primo pixel di scudo sotto lo sprite s in (x, y), -1 se nessuno */
static int tocca_scudo(const sprite_t *s, int x, int y, int *hx, int *hy)
{
    for (int r = 0; r < s->a; r++)
        for (int k = 0; k < s->l; k++) {
            int px = x + k, py = y + r;
            if (s->p[r][k] && px >= 0 && px < CL && py >= 0 && py < CA && SCUDO(px, py)) {
                *hx = px;
                *hy = py;
                return 1;
            }
        }
    return 0;
}

/* "morde" lo scudo con la forma dell'esplosione centrata in (cx, cy) */
static void morde_scudo(const sprite_t *m, int cx, int cy)
{
    int x0 = cx - m->l / 2, y0 = cy - m->a / 2;
    for (int r = 0; r < m->a; r++)
        for (int k = 0; k < m->l; k++) {
            int px = x0 + k, py = y0 + r;
            if (m->p[r][k] && px >= 0 && px < CL && py >= 0 && py < CA)
                SCUDO(px, py) = 0;
        }
}

/* --- il cannone e il suo colpo --------------------------------------- */

static void muovi_cannone(const tasti_t *t)
{
    if (t->sinistra && !t->destra && gx > X_MIN)
        gx--;
    if (t->destra && !t->sinistra && gx < CL - X_MIN - s_cannone.l)
        gx++;
    if (t->fuoco && !colpo.attivo && !colpo.botto) {
        colpo = (colpo_t){ 1, gx + 6, Y_GIOCATORE - 4, 0, 0 };
        colpi_sparati++;
    }
}

static void colpisci_ufo(void)
{
    ufo.valore = tab_ufo[colpi_sparati % 15];
    aggiungi_punti(ufo.valore);
    ufo.attivo = 0;
    ufo.punti_timer = 60;
}

static void muovi_colpo(void)
{
    if (colpo.botto) {
        colpo.botto--;
        return;
    }
    if (!colpo.attivo)
        return;
    colpo.y -= 4;
    if (colpo.y <= Y_ALTO) {
        colpo.attivo = 0;
        colpo.y = Y_ALTO;
        colpo.botto = 16;
        return;
    }
    if (ufo.attivo && sovrapposti(colpo.x, colpo.y, 1, 4, ufo.x, Y_UFO, s_ufo.l, s_ufo.a)) {
        colpo.attivo = 0;
        colpisci_ufo();
        return;
    }
    for (int i = 0; i < 3; i++) {
        colpo_t *a = &colpi_alieni[i];
        if (a->attivo && sovrapposti(colpo.x, colpo.y, 1, 4, a->x, a->y, 3, 7)) {
            colpo.attivo = 0;
            a->attivo = 0;
            a->botto = 8;
            return;
        }
    }
    for (int r = 0; r < RIGHE; r++)
        for (int c = 0; c < COLONNE; c++) {
            alieno_t *a = &alieni[r][c];
            const sprite_t *s = &s_alieno[tipo_fila(r)][0];
            if (a->vivo && sovrapposti(colpo.x, colpo.y, 1, 4, x_sprite(r, a->x), a->y, s->l, s->a)) {
                a->vivo = 0;
                vivi--;
                colpo.attivo = 0;
                aggiungi_punti(punti_fila[tipo_fila(r)]);
                esplosione.timer = 16;      /* la formazione si ferma */
                esplosione.x = a->x - 1;
                esplosione.y = a->y;
                return;
            }
        }
    for (int y = colpo.y; y < colpo.y + 4; y++)
        if (y >= 0 && y < CA && SCUDO(colpo.x, y)) {
            colpo.attivo = 0;
            morde_scudo(&s_botto_alto, colpo.x, y - 2);
            colpo.y = y - 6;
            colpo.botto = 8;
            return;
        }
}

/* --- la formazione ------------------------------------------------------ */

static int bordo_toccato(void)
{
    for (int r = 0; r < RIGHE; r++)
        for (int c = 0; c < COLONNE; c++) {
            alieno_t *a = &alieni[r][c];
            if (a->vivo && ((verso > 0 && a->x + LARGO >= X_MAX) || (verso < 0 && a->x <= X_MIN)))
                return 1;
        }
    return 0;
}

static void fine_passata(void)
{
    if (scendi) {
        scendi = 0;
        verso = -verso;
    } else if (bordo_toccato()) {
        scendi = 1;
    }
}

/* Un invasore per fotogramma, dal basso a sinistra verso l'alto a destra,
 * come l'originale: da qui viene l'accelerazione. */
static void muovi_formazione(void)
{
    if (vivi == 0)
        return;
    for (;;) {
        int k = cursore;
        cursore = (cursore + 1) % (RIGHE * COLONNE);
        int r = RIGHE - 1 - k / COLONNE, c = k % COLONNE;
        alieno_t *a = &alieni[r][c];
        int vivo = a->vivo;
        if (vivo) {
            if (scendi)
                a->y += 8;
            else
                a->x += vivi == 1 ? (verso > 0 ? 3 : -2) : 2 * verso;
            a->anim ^= 1;
            if (a->y + 8 > Y_SCUDI)         /* passando cancella gli scudi */
                for (int y = a->y; y < a->y + 8 && y < CA; y++)
                    for (int x = a->x; x < a->x + LARGO && x < CL; x++)
                        if (x >= 0 && y >= 0)
                            SCUDO(x, y) = 0;
            if (a->y + 8 >= Y_GIOCATORE)
                invasione = 1;
        }
        if (cursore == 0)
            fine_passata();
        if (vivo)
            return;
    }
}

/* --- i colpi alieni ----------------------------------------------------- */

static int ricarica(void)
{
    if (punti < 200) return 48;
    if (punti < 1000) return 16;
    if (punti < 2000) return 11;
    if (punti < 3000) return 8;
    return 7;
}

/* l'invasore piu' in basso della colonna c, NULL se la colonna e' vuota */
static alieno_t *piu_basso(int c)
{
    for (int r = RIGHE - 1; r >= 0; r--)
        if (alieni[r][c].vivo)
            return &alieni[r][c];
    return NULL;
}

static int colonna_rotante(void)
{
    int centro = gx + 6, scelta = -1, dist = 1 << 30;
    for (int c = 0; c < COLONNE; c++) {
        alieno_t *a = piu_basso(c);
        if (!a)
            continue;
        int d = abs(a->x + LARGO / 2 - centro);
        if (d < dist) {
            dist = d;
            scelta = c;
        }
    }
    return scelta;
}

static void spara_alieni(void)
{
    da_ultimo_sparo++;
    int tipo = fotogramma % 3;
    colpo_t *s = &colpi_alieni[tipo];
    if (s->attivo || s->botto || da_ultimo_sparo < ricarica())
        return;
    int col = -1;
    if (tipo == 0) {
        col = colonna_rotante();
    } else if (tipo == 1) {
        if (vivi == 1)
            return;
        col = tab_stantuffo[i_stantuffo] - 1;
        i_stantuffo = (i_stantuffo + 1) % 16;
    } else {
        if (ufo.attivo)
            return;
        col = tab_zigzag[i_zigzag] - 1;
        i_zigzag = (i_zigzag + 1) % 15;
    }
    alieno_t *a = col >= 0 ? piu_basso(col) : NULL;
    if (!a)
        return;
    *s = (colpo_t){ 1, a->x + LARGO / 2 - 1, a->y + 8, 0, 0 };
    da_ultimo_sparo = 0;
}

static void muovi_colpi_alieni(void)
{
    int velocita = vivi <= 8 ? 5 : 4;
    for (int i = 0; i < 3; i++) {
        colpo_t *s = &colpi_alieni[i];
        if (s->botto) {
            s->botto--;
            continue;
        }
        if (!s->attivo)
            continue;
        s->y += velocita;
        if (fotogramma % 3 == 0)
            s->anim = (s->anim + 1) % 4;
        int hx, hy;
        if (stato == GIOCO &&
            sovrapposti(s->x, s->y, 3, 7, gx, Y_GIOCATORE, s_cannone.l, s_cannone.a)) {
            s->attivo = 0;
            stato = MORTE;
            timer = 120;
            return;
        }
        if (tocca_scudo(&s_colpo[i][s->anim], s->x, s->y, &hx, &hy)) {
            s->attivo = 0;
            morde_scudo(&s_botto_basso, hx, hy + 2);
            s->y = hy - 4;
            s->botto = 8;
        } else if (s->y + 7 >= Y_TERRA) {
            s->attivo = 0;
            s->y = Y_TERRA - 8;
            s->botto = 8;
        }
    }
}

/* --- il disco volante -------------------------------------------------- */

static void muovi_ufo(void)
{
    if (ufo.punti_timer)
        ufo.punti_timer--;
    if (!ufo.attivo) {
        if (--ufo.timer <= 0) {
            ufo.timer = FOTOGRAMMI_UFO;
            if (vivi >= 8 && !ufo.punti_timer) {
                ufo.attivo = 1;
                ufo.verso = colpi_sparati % 2 ? -1 : 1;
                ufo.x = ufo.verso > 0 ? -s_ufo.l : CL;
            }
        }
        return;
    }
    ufo.x += ufo.verso;
    if (ufo.x > CL || ufo.x < -s_ufo.l)
        ufo.attivo = 0;
}

/* --- un fotogramma di gioco ------------------------------------------ */

static void aggiorna(const tasti_t *t)
{
    fotogramma++;
    if (t->pausa && stato != TITOLO && stato != FINE)
        pausa = !pausa;
    if (pausa)
        return;
    switch (stato) {
    case TITOLO:
        if (t->fuoco || t->invio)
            nuova_partita();
        break;
    case GIOCO:
        muovi_cannone(t);
        muovi_colpo();
        if (esplosione.timer > 0)
            esplosione.timer--;
        else
            muovi_formazione();
        if (invasione) {
            stato = MORTE;
            timer = 120;
            break;
        }
        spara_alieni();
        muovi_colpi_alieni();
        muovi_ufo();
        if (stato == GIOCO && vivi == 0 && esplosione.timer == 0) {
            stato = ONDATA;
            timer = 120;
        }
        break;
    case MORTE:
        muovi_colpo();
        if (ufo.attivo)
            muovi_ufo();
        if (--timer > 0)
            break;
        memset(colpi_alieni, 0, sizeof(colpi_alieni));
        vite--;
        if (invasione || vite <= 0) {
            stato = FINE;
            timer = 240;
            salva_record();
        } else {
            gx = 16;
            stato = GIOCO;
        }
        break;
    case ONDATA:
        if (--timer == 0) {
            ondata++;
            nuova_ondata();
            stato = GIOCO;
        }
        break;
    case FINE:
        if (--timer == 0 || (timer < 180 && (t->fuoco || t->invio)))
            stato = TITOLO;
        break;
    }
}

/* --- disegno ---------------------------------------------------------- */

static void disegna_titolo(void)
{
    static const char *const righe[] = { "= ? MISTERO", "= 30 PUNTI", "= 20 PUNTI", "= 10 PUNTI" };
    campo_testo_centrato(&campo, 40, 2, "SPACE");
    campo_testo_centrato(&campo, 60, 2, "INVADERS");
    campo_testo_centrato(&campo, 92, 1, "*TABELLA PUNTI*");
    for (int i = 0; i < 4; i++) {
        int y = 110 + i * 14;
        const sprite_t *s = i == 0 ? &s_ufo : &s_alieno[i - 1][fotogramma / 32 % 2];
        campo_sprite(&campo, s, 64 + (16 - s->l) / 2, y);
        campo_testo(&campo, 88, y, 1, righe[i]);
    }
    if (fotogramma / 30 % 2 == 0)
        campo_testo_centrato(&campo, 184, 1, "PREMI SPAZIO PER GIOCARE");
    char b[32];
    snprintf(b, sizeof(b), "ESC: TORNA %s", esc_porta_a()[0] == 'M' ? "AL MENU" : "AI GIOCHI");
    campo_testo_centrato(&campo, 204, 1, b);
}

static void disegna_campo(void)
{
    char b[32];
    memset(campo_px, 0, sizeof(campo_px));
    if (stato == TITOLO) {
        disegna_titolo();
        return;
    }
    for (int i = 0; i < CA * CL; i++)
        campo_px[i] |= scudi_px[i];
    for (int r = 0; r < RIGHE; r++)
        for (int c = 0; c < COLONNE; c++) {
            alieno_t *a = &alieni[r][c];
            if (a->vivo)
                campo_sprite(&campo, &s_alieno[tipo_fila(r)][a->anim], x_sprite(r, a->x), a->y);
        }
    if (esplosione.timer)
        campo_sprite(&campo, &s_esplosione, esplosione.x, esplosione.y);
    if (ufo.attivo)
        campo_sprite(&campo, &s_ufo, ufo.x, Y_UFO);
    else if (ufo.punti_timer) {
        snprintf(b, sizeof(b), "%d", ufo.valore);
        int x = ufo.x < 0 ? 0 : ufo.x > CL - 18 ? CL - 18 : ufo.x;
        campo_testo(&campo, x, Y_UFO, 1, b);
    }
    if (stato == MORTE)
        campo_sprite(&campo, &s_morte[timer / 6 % 2], gx - 1, Y_GIOCATORE);
    else if (stato != FINE)
        campo_sprite(&campo, &s_cannone, gx, Y_GIOCATORE);
    if (colpo.attivo)
        campo_rett(&campo, colpo.x, colpo.y, 1, 4);
    else if (colpo.botto)
        campo_sprite(&campo, &s_botto_alto, colpo.x - 4, colpo.y);
    for (int i = 0; i < 3; i++) {
        colpo_t *s = &colpi_alieni[i];
        if (s->attivo)
            campo_sprite(&campo, &s_colpo[i][s->anim], s->x, s->y);
        else if (s->botto)
            campo_sprite(&campo, &s_botto_basso, s->x - 1, s->y);
    }
    campo_rett(&campo, 0, Y_TERRA, CL, 1);
    snprintf(b, sizeof(b), "%d", vite < 0 ? 0 : vite);
    campo_testo(&campo, 8, Y_VITE, 1, b);
    for (int i = 0; i < vite - 1 && i < 5; i++)
        campo_sprite(&campo, &s_cannone, 24 + i * 16, Y_VITE);

    if (stato == ONDATA) {
        snprintf(b, sizeof(b), "ONDATA %d", ondata + 2);
        campo_testo_centrato(&campo, 110, 2, b);
    } else if (stato == FINE) {
        campo_testo_centrato(&campo, 90, 2, "PARTITA");
        campo_testo_centrato(&campo, 110, 2, "FINITA");
        if (invasione)
            campo_testo_centrato(&campo, 136, 1, "GLI INVASORI SONO ATTERRATI");
    }
    if (pausa)
        campo_testo_centrato(&campo, 140, 2, "PAUSA");
}

/* campo logico -> schermo a scala 2, con le fasce della pellicola */
static void espandi(tela_t *t)
{
    const uint16_t rosso = rgb(255, 50, 50), bianco = rgb(255, 255, 255),
                   verde = rgb(60, 255, 90);
    for (int y = 0; y < CA; y++) {
        uint16_t c = y < Y_ROSSO ? rosso : y >= Y_VERDE ? verde : bianco;
        uint16_t *r0 = t->px + (2 * y) * t->passo + CX;
        uint16_t *r1 = r0 + t->passo;
        const uint8_t *s = campo_px + y * CL;
        for (int x = 0; x < CL; x++) {
            uint16_t v = s[x] ? c : 0;
            r0[2 * x] = r0[2 * x + 1] = r1[2 * x] = r1[2 * x + 1] = v;
        }
    }
}

/* I lati: punteggi a sinistra, tabella e tasti a destra. Si ridisegnano
 * solo quando cambia qualcosa (in entrambi i buffer: due volte). */
static int lati_ultimi[5], lati_da_fare;

static void disegna_lati(tela_t *t)
{
    int ora[5] = { punti, record, ondata, vite, stato == TITOLO };
    if (memcmp(ora, lati_ultimi, sizeof(ora))) {
        memcpy(lati_ultimi, ora, sizeof(ora));
        lati_da_fare = 2;
    }
    if (!lati_da_fare)
        return;
    lati_da_fare--;
    const uint16_t azzurro = rgb(80, 220, 255), bianco = rgb(255, 255, 255),
                   verde = rgb(60, 255, 90), rosso = rgb(255, 50, 50), grigio = rgb(140, 170, 200);
    char b[32];
    for (int lato = 0; lato < 2; lato++) {
        int x0 = lato ? CX + CL * SCALA : 0;
        tela_sfumatura(t, x0, 0, CX, SCHERMO_A, 4, 18, 48, 0, 0, 8);
        tela_rett(t, lato ? x0 : CX - 3, 0, 3, SCHERMO_A, rgb(0, 150, 220));
    }
    tela_testo(t, 16, 24, 3, azzurro, "PUNTI");
    snprintf(b, sizeof(b), "%04d", punti);
    tela_testo(t, 16, 54, 4, bianco, b);
    tela_testo(t, 16, 124, 3, azzurro, "RECORD");
    snprintf(b, sizeof(b), "%04d", record);
    tela_testo(t, 16, 154, 4, bianco, b);
    tela_testo(t, 16, 224, 3, azzurro, "ONDATA");
    snprintf(b, sizeof(b), "%d", stato == TITOLO ? 1 : ondata + 1);
    tela_testo(t, 16, 254, 4, bianco, b);
    tela_testo(t, 16, 324, 3, azzurro, "VITE");
    for (int i = 0; i < vite && i < 5 && stato != TITOLO; i++)
        tela_sprite(t, &s_cannone, 16 + (i % 4) * 36, 360 + (i / 4) * 24, 2, verde);
    tela_testo(t, 16, 430, 2, grigio, "VITA IN PIU'");
    tela_testo(t, 16, 448, 2, grigio, "A 1500 PUNTI");

    int x = CX + CL * SCALA + 14;
    tela_testo(t, x, 24, 3, azzurro, "PUNTI");
    tela_sprite(t, &s_ufo, x, 70, 2, rosso);
    tela_testo(t, x + 44, 70, 2, bianco, "= ?");
    for (int i = 0; i < 3; i++) {
        const sprite_t *s = &s_alieno[i][0];
        tela_sprite(t, s, x + (24 - 2 * s->l) / 2, 104 + i * 32, 2, bianco);
        snprintf(b, sizeof(b), "= %d", punti_fila[i]);
        tela_testo(t, x + 44, 104 + i * 32, 2, bianco, b);
    }
    tela_testo(t, x, 260, 3, azzurro, "TASTI");
    tela_testo(t, x, 300, 2, bianco, "< >  MUOVI");
    tela_testo(t, x, 324, 2, bianco, "SPAZIO SPARA");
    tela_testo(t, x, 348, 2, bianco, "P    PAUSA");
    snprintf(b, sizeof(b), "ESC  %s", esc_porta_a());
    tela_testo(t, x, 372, 2, bianco, b);
}

/* --- il gioco per giochi.c ------------------------------------------ */

static void entra(void)
{
    carica_sprite();
    record = record_leggi("invaders");
    stato = TITOLO;
    pausa = 0;
    memset(lati_ultimi, 0xff, sizeof(lati_ultimi));
    lati_da_fare = 2;
}

static void disegna(tela_t *t)
{
    disegna_campo();
    espandi(t);
    disegna_lati(t);
}

static void esci(void)
{
    if (punti >= record && punti > 0)
        salva_record();
}

static int leggi(void)
{
    return record_leggi("invaders");
}

static void icona(tela_t *t, int x, int y)
{
    sprite_t s;
    sprite_carica(&s, GRANCHIO_A, 8);
    tela_sprite(t, &s, x + (64 - 4 * s.l) / 2, y + 16, 4, rgb(60, 255, 90));
}

const gioco_t gioco_invaders = {
    "SPACE INVADERS", "invaders", "TAITO 1978: FERMA L'INVASIONE",
    entra, aggiorna, disegna, esci, leggi, icona, NULL,
};
