/*
 * pacman - Pac-Man per la stazione (un gioco di giochi.c, vedi
 * gioco.h), con le regole della macchina Namco del 1980:
 *   - Il labirinto dell'originale, 28x31 caselle da 8 pixel: 240 puntini
 *     (10 punti) e 4 pillole (50), il tunnel ai lati, la casa dei fantasmi
 *     al centro.
 *   - Quattro fantasmi, ognuno con il suo bersaglio: Blinky (rosso) punta
 *     dritto a Pac-Man; Pinky (rosa) 4 caselle davanti a lui; Inky
 *     (azzurro) il punto simmetrico di Blinky rispetto a 2 caselle davanti
 *     a Pac-Man; Clyde (arancio) come Blinky, ma quando e' a meno di 8
 *     caselle torna nel suo angolo. Con Pac-Man rivolto in su, Pinky e
 *     Inky mirano anche altrettante caselle a sinistra (l'errore
 *     dell'originale).
 *   - A ogni incrocio un fantasma va dove la casella successiva e' piu'
 *     vicina al bersaglio (a pari distanza: su, sinistra, giu', destra),
 *     mai all'indietro; nelle quattro caselle sopra la casa e sopra la
 *     partenza di Pac-Man non gira in su.
 *   - Dispersione e inseguimento a tempo (livello 1: 7 s dispersi, 20 a
 *     caccia, 7, 20, 5, 20, 5, poi sempre a caccia; dal 2 e dal 5 le
 *     tabelle dell'originale). Nella dispersione ognuno va verso il suo
 *     angolo. A ogni cambio i fantasmi fuori dalla casa invertono la
 *     marcia.
 *   - Una pillola li fa diventare blu per un tempo che cala coi livelli
 *     (6 s al primo, poi 5, 4, 3, 2, 5, 2, 2, 1... e 0 dal 19, con i lampi
 *     prima della fine): girano a caso, piu' lenti, e mangiarli da' 200,
 *     400, 800, 1600 punti. Gli occhi tornano alla casa e il fantasma
 *     riesce.
 *   - Velocita' per livello (in % della massima): Pac-Man 80, 90, 100;
 *     fantasmi 75, 85, 95; blu e nel tunnel piu' lenti. Pac-Man si ferma
 *     un fotogramma per ogni puntino e tre per ogni pillola. Con pochi
 *     puntini rimasti Blinky accelera ("Cruise Elroy") e insegue anche
 *     nella dispersione.
 *   - Uscita dalla casa: Pinky subito, Inky dopo 30 puntini e Clyde dopo
 *     60 (al livello 1; 0 e 50 al 2; subito dal 3); dopo una vita persa
 *     un contatore comune (7, 17, 32). Se Pac-Man non mangia per 4 s (3
 *     dal livello 5), esce comunque il prossimo.
 *   - Frutta sotto la casa dopo 70 e 170 puntini, per circa 10 s:
 *     ciliegia 100, fragola 300, arancia 500, mela 700, melone 1000,
 *     galaxian 2000, campana 3000, chiave 5000, secondo il livello.
 *   - 3 vite, una in piu' a 10000 punti.
 * Semplificazioni: i fantasmi decidono al centro della casella invece
 * che una casella prima, Pac-Man non "taglia" le curve, i tempi della
 * casa e degli occhi sono approssimati. Niente suono (la scheda non ha
 * l'audio).
 *
 * Tasti: frecce (la direzione resta prenotata finche' si puo' girare), P
 * pausa. Il labirinto e' disegnato a scala 2 al centro dello schermo,
 * con il bordo in alto e in basso tagliato a meta' (31 caselle x 16 =
 * 496 pixel su 480). Il record resta in
 * ~/.local/share/giochi/pacman.record.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "gioco.h"
#include "grafica.h"
#include "record.h"

#define ML 28                   /* caselle */
#define MA 31
#define CX 176                  /* zona centrale a schermo */
#define CL_PX 448
#define SY (-8)                 /* la riga 0 e' per meta' fuori dallo schermo */
#define SX(x) (CX + 2 * (x))    /* pixel dell'originale -> schermo */
#define SYP(y) (2 * (y) + SY)
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static const char *const LABIRINTO[MA] = {
    "############################",
    "#............##............#",
    "#.####.#####.##.#####.####.#",
    "#o####.#####.##.#####.####o#",
    "#.####.#####.##.#####.####.#",
    "#..........................#",
    "#.####.##.########.##.####.#",
    "#.####.##.########.##.####.#",
    "#......##....##....##......#",
    "######.##### ## #####.######",
    "     #.##### ## #####.#     ",
    "     #.##          ##.#     ",
    "     #.## ###--### ##.#     ",
    "######.## #      # ##.######",
    "      .   #      #   .      ",
    "######.## #      # ##.######",
    "     #.## ######## ##.#     ",
    "     #.##          ##.#     ",
    "     #.## ######## ##.#     ",
    "######.## ######## ##.######",
    "#............##............#",
    "#.####.#####.##.#####.####.#",
    "#.####.#####.##.#####.####.#",
    "#o..##.......  .......##..o#",
    "###.##.##.########.##.##.###",
    "###.##.##.########.##.##.###",
    "#......##....##....##......#",
    "#.##########.##.##########.#",
    "#.##########.##.##########.#",
    "#..........................#",
    "############################",
};
#define PUNTINI 244

enum { SU, SINISTRA, GIU, DESTRA };     /* l'ordine dei pareggi */
static const int DX[4] = { 0, -1, 0, 1 }, DY[4] = { -1, 0, 1, 0 };
#define OPPOSTO(d) ((d) ^ 2)

enum { BLINKY, PINKY, INKY, CLYDE };
enum { CASA, ESCE, FUORI, OCCHI, ENTRA };
enum { TITOLO, PRONTI, GIOCO, MANGIATO, MORTE, LIVELLO_FATTO, FINE };

typedef struct {
    int x, y;                   /* centro, in pixel dell'originale */
    int dir;
    int acc;                    /* frazioni di pixel (velocita') */
} mobile_t;

typedef struct {
    mobile_t m;
    int stato, blu, casa_x;
    int puntini;                /* contatore personale per uscire */
    int inverti;
} fantasma_t;

typedef struct {
    int pac, pac_blu, fan, fan_blu, tunnel;
    int elroy1, elroy1_v, elroy2, elroy2_v;
    int blu_s, lampi;
} dati_t;

static char lab[MA][ML];
static uint8_t muri[SCHERMO_A][CL_PX];  /* maschera dei muri a schermo */
static int muri_pronti;

static int stato, timer, pausa;
static int punti, record, vite, vita_extra, livello;
static int rimasti, mangiati;
static mobile_t pac;
static int voluto, pac_ferma, pac_passi, pac_fermo;
static fantasma_t fan[4];
static int modo_i, modo_timer, blu_timer, catena;
static int globale, usa_globale, senza_mangiare, elroy_sospeso;
static int frutto_timer, frutto_punti_timer, frutto_valore;
static int mangiato_i, mangiato_valore;
static dati_t d;
static unsigned long tic;
static unsigned int seme = 1;

static unsigned int caso(void)
{
    seme ^= seme << 13;
    seme ^= seme >> 17;
    seme ^= seme << 5;
    return seme;
}

/* --- tabelle per livello ------------------------------------------- */

static void dati_livello(int lv)
{
    static const int blu[18] = { 6, 5, 4, 3, 2, 5, 2, 2, 1, 5, 2, 1, 1, 3, 1, 1, 0, 1 };
    static const int lampi[18] = { 5, 5, 5, 5, 5, 5, 5, 5, 3, 5, 5, 3, 3, 5, 3, 3, 0, 3 };
    memset(&d, 0, sizeof(d));
    if (lv == 1)
        d = (dati_t){ 80, 90, 75, 50, 40, 20, 80, 10, 85, 0, 0 };
    else if (lv <= 4)
        d = (dati_t){ 90, 95, 85, 55, 45, lv == 2 ? 30 : 40, 90, lv == 2 ? 15 : 20, 95, 0, 0 };
    else if (lv <= 20)
        d = (dati_t){ 100, 100, 95, 60, 50, 0, 100, 0, 105, 0, 0 };
    else
        d = (dati_t){ 90, 90, 95, 95, 50, 120, 100, 60, 105, 0, 0 };
    if (lv >= 5 && lv <= 20) {
        d.elroy1 = lv == 5 ? 40 : lv <= 8 ? 50 : lv <= 11 ? 60 : lv <= 14 ? 80 : lv <= 18 ? 100 : 120;
        d.elroy2 = d.elroy1 / 2;
    }
    if (lv <= 18) {
        d.blu_s = blu[lv - 1];
        d.lampi = lampi[lv - 1];
    }
}

/* durata delle fasi in passi (pari: dispersione, dispari: caccia); -1 per
 * sempre */
static int durata_modo(int i)
{
    static const int l1[8] = { 7, 20, 7, 20, 5, 20, 5, -1 };
    static const int l2[8] = { 7, 20, 7, 20, 5, 1033, 0, -1 };
    static const int l5[8] = { 5, 20, 5, 20, 5, 1037, 0, -1 };
    const int *t = livello == 1 ? l1 : livello <= 4 ? l2 : l5;
    if (i >= 7)
        return -1;
    return t[i] ? t[i] * 60 : 1;        /* 0 = un sessantesimo di secondo */
}

/* --- il labirinto ---------------------------------------------------- */

static char casella(int tx, int ty)
{
    if (ty < 0 || ty >= MA)
        return '#';
    if (tx < 0 || tx >= ML)
        return ty == 14 ? ' ' : '#';    /* il tunnel continua oltre il bordo */
    return lab[ty][tx];
}

static int libera(int tx, int ty)
{
    char c = casella(tx, ty);
    return c != '#' && c != '-';
}

static int muro_orig(int tx, int ty)
{
    if (tx < 0 || tx >= ML || ty < 0 || ty >= MA)
        return 0;
    return LABIRINTO[ty][tx] == '#';
}

/* un segmento di pixel dell'originale nella maschera dei muri (scala 2) */
static void segna(int x0, int y0, int x1, int y1)
{
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
            for (int k = 0; k < 4; k++) {
                int sx = 2 * x + (k & 1), sy = SYP(y) + (k >> 1);
                if (sx >= 0 && sx < CL_PX && sy >= 0 && sy < SCHERMO_A)
                    muri[sy][sx] = 1;
            }
}

/* I muri come nell'originale: una linea sottile dentro le caselle di
 * muro, a 3 pixel dal bordo che da' sul corridoio; agli angoli interni un
 * raccordo. */
static void prepara_muri(void)
{
    if (muri_pronti)
        return;
    muri_pronti = 1;
    for (int ty = 0; ty < MA; ty++)
        for (int tx = 0; tx < ML; tx++) {
            if (!muro_orig(tx, ty))
                continue;
            int x = tx * 8, y = ty * 8;
            int su = !muro_orig(tx, ty - 1), giu = !muro_orig(tx, ty + 1);
            int sx = !muro_orig(tx - 1, ty), dx = !muro_orig(tx + 1, ty);
            if (su)
                segna(x + (sx ? 3 : 0), y + 3, x + (dx ? 5 : 8), y + 4);
            if (giu)
                segna(x + (sx ? 3 : 0), y + 4, x + (dx ? 5 : 8), y + 5);
            if (sx)
                segna(x + 3, y + (su ? 3 : 0), x + 4, y + (giu ? 5 : 8));
            if (dx)
                segna(x + 4, y + (su ? 3 : 0), x + 5, y + (giu ? 5 : 8));
            for (int ex = -1; ex <= 1; ex += 2)
                for (int ey = -1; ey <= 1; ey += 2) {
                    if (!muro_orig(tx + ex, ty) || !muro_orig(tx, ty + ey) ||
                        muro_orig(tx + ex, ty + ey))
                        continue;
                    int cx = x + (ex > 0 ? 4 : 3), cy = y + (ey > 0 ? 4 : 3);
                    if (ex > 0)
                        segna(cx, cy, x + 8, cy + 1);
                    else
                        segna(x, cy, cx + 1, cy + 1);
                    if (ey > 0)
                        segna(cx, cy, cx + 1, y + 8);
                    else
                        segna(cx, y, cx + 1, cy + 1);
                }
        }
}

/* --- inizio partita, livelli, vite ----------------------------------- */

static void posizioni(void)
{
    pac = (mobile_t){ 112, 188, SINISTRA, 0 };
    voluto = SINISTRA;
    pac_ferma = pac_passi = pac_fermo = 0;
    static const int x0[4] = { 112, 112, 96, 128 }, y0[4] = { 92, 116, 116, 116 };
    static const int dir0[4] = { SINISTRA, GIU, SU, SU };
    for (int i = 0; i < 4; i++) {
        fan[i].m = (mobile_t){ x0[i], y0[i], dir0[i], 0 };
        fan[i].stato = i == BLINKY ? FUORI : CASA;
        fan[i].blu = fan[i].inverti = 0;
        fan[i].casa_x = i == BLINKY ? 112 : x0[i];
    }
    modo_i = modo_timer = blu_timer = 0;
    frutto_timer = frutto_punti_timer = 0;
    senza_mangiare = 0;
}

static void nuovo_livello(void)
{
    for (int y = 0; y < MA; y++)
        memcpy(lab[y], LABIRINTO[y], ML);
    rimasti = PUNTINI;
    mangiati = 0;
    for (int i = 0; i < 4; i++)
        fan[i].puntini = 0;
    usa_globale = globale = elroy_sospeso = 0;
    dati_livello(livello);
    posizioni();
    stato = PRONTI;
    timer = 120;
}

static void nuova_partita(void)
{
    punti = 0;
    vite = 3;
    vita_extra = 0;
    livello = 1;
    pausa = 0;
    nuovo_livello();
    timer = 240;
}

static void aggiungi_punti(int n)
{
    punti += n;
    if (!vita_extra && punti >= 10000) {
        vita_extra = 1;
        vite++;
    }
    if (punti > record)
        record = punti;
}

/* --- i fantasmi ------------------------------------------------------- */

static int elroy(void)
{
    if (elroy_sospeso || !d.elroy1)
        return 0;
    return rimasti <= d.elroy2 ? 2 : rimasti <= d.elroy1 ? 1 : 0;
}

static void bersaglio(int i, int *bx, int *by)
{
    static const int angolo[4][2] = { { 25, -3 }, { 2, -3 }, { 27, 31 }, { 0, 31 } };
    const fantasma_t *f = &fan[i];
    if (f->stato == OCCHI) {
        *bx = 13;
        *by = 11;
        return;
    }
    int ptx = pac.x / 8, pty = pac.y / 8, pd = pac.dir;
    int caccia = modo_i % 2 == 1 || (i == BLINKY && elroy());
    if (!caccia) {
        *bx = angolo[i][0];
        *by = angolo[i][1];
        return;
    }
    switch (i) {
    case BLINKY:
        *bx = ptx;
        *by = pty;
        break;
    case PINKY:
        *bx = ptx + 4 * DX[pd] - (pd == SU ? 4 : 0);
        *by = pty + 4 * DY[pd];
        break;
    case INKY: {
        int ax = ptx + 2 * DX[pd] - (pd == SU ? 2 : 0), ay = pty + 2 * DY[pd];
        *bx = 2 * ax - fan[BLINKY].m.x / 8;
        *by = 2 * ay - fan[BLINKY].m.y / 8;
        break;
    }
    default: {
        int ex = f->m.x / 8 - ptx, ey = f->m.y / 8 - pty;
        if (ex * ex + ey * ey > 64) {
            *bx = ptx;
            *by = pty;
        } else {
            *bx = angolo[i][0];
            *by = angolo[i][1];
        }
    }
    }
}

static int puo_andare(const fantasma_t *f, int d0, int tx, int ty)
{
    if (d0 == OPPOSTO(f->m.dir) || !libera(tx + DX[d0], ty + DY[d0]))
        return 0;
    /* niente svolte in su sopra la casa e sopra la partenza di Pac-Man */
    if (d0 == SU && f->stato == FUORI && !f->blu && (ty == 11 || ty == 23) && (tx == 12 || tx == 15))
        return 0;
    return 1;
}

static int decidi(int i, int tx, int ty)
{
    const fantasma_t *f = &fan[i];
    if (f->blu && f->stato == FUORI) {
        int d0 = (int)(caso() % 4);
        for (int k = 0; k < 4; k++)
            if (puo_andare(f, (d0 + k) % 4, tx, ty))
                return (d0 + k) % 4;
        return OPPOSTO(f->m.dir);
    }
    int bx, by, meglio = -1;
    long minima = 0;
    bersaglio(i, &bx, &by);
    for (int k = 0; k < 4; k++) {
        if (!puo_andare(f, k, tx, ty))
            continue;
        long ex = tx + DX[k] - bx, ey = ty + DY[k] - by, dist = ex * ex + ey * ey;
        if (meglio < 0 || dist < minima) {
            meglio = k;
            minima = dist;
        }
    }
    return meglio < 0 ? OPPOSTO(f->m.dir) : meglio;
}

static void avvolgi(mobile_t *m)
{
    if (m->x < 0)
        m->x += ML * 8;
    else if (m->x >= ML * 8)
        m->x -= ML * 8;
}

static int verso(int da, int a)
{
    return da < a ? 1 : da > a ? -1 : 0;
}

static void muovi_fantasma(int i, int n)
{
    fantasma_t *f = &fan[i];
    mobile_t *m = &f->m;
    while (n-- > 0) {
        switch (f->stato) {
        case CASA:                      /* su e giu' in casa */
            if (m->y <= 112)
                m->dir = GIU;
            else if (m->y >= 120)
                m->dir = SU;
            m->y += DY[m->dir];
            break;
        case ESCE:                      /* al centro, poi su fino alla porta */
            if (m->x != 112) {
                m->x += verso(m->x, 112);
            } else if (m->y > 92) {
                m->y--;
                m->dir = SU;
            } else {
                f->stato = FUORI;
                m->dir = SINISTRA;
            }
            break;
        case ENTRA:                     /* gli occhi rientrano e il fantasma rinasce */
            if (m->y < 116 && m->x != 112) {
                m->x += verso(m->x, 112);
            } else if (m->y < 116) {
                m->y++;
                m->dir = GIU;
            } else if (m->x != f->casa_x) {
                m->x += verso(m->x, f->casa_x);
            } else {
                f->stato = ESCE;
                f->blu = 0;
            }
            break;
        default: {                      /* FUORI, OCCHI */
            if (f->inverti) {
                m->dir = OPPOSTO(m->dir);
                f->inverti = 0;
            }
            if ((m->x & 7) == 4 && (m->y & 7) == 4) {
                int tx = m->x / 8, ty = m->y / 8;
                if (f->stato == OCCHI && ty == 11 && (tx == 13 || tx == 14)) {
                    f->stato = ENTRA;
                    break;
                }
                m->dir = decidi(i, tx, ty);
            }
            m->x += DX[m->dir];
            m->y += DY[m->dir];
            avvolgi(m);
        }
        }
    }
}

static int velocita_fantasma(int i)
{
    const fantasma_t *f = &fan[i];
    if (f->stato == OCCHI || f->stato == ENTRA)
        return 200;
    if (f->stato == CASA || f->stato == ESCE)
        return 50;
    int tx = f->m.x / 8, ty = f->m.y / 8;
    if (ty == 14 && (tx <= 5 || tx >= 22))
        return d.tunnel;
    if (f->blu)
        return d.fan_blu;
    if (i == BLINKY && elroy())
        return elroy() == 2 ? d.elroy2_v : d.elroy1_v;
    return d.fan;
}

/* il fantasma che aspetta di uscire per primo: Pinky, Inky, Clyde */
static int preferito(void)
{
    for (int i = PINKY; i <= CLYDE; i++)
        if (fan[i].stato == CASA)
            return i;
    return -1;
}

static void libera_fantasmi(void)
{
    int p = preferito(), esce = 0;
    if (p < 0)
        return;
    if (usa_globale) {
        if ((p == PINKY && globale >= 7) || (p == INKY && globale >= 17))
            esce = 1;
        if (p == CLYDE && globale >= 32)
            usa_globale = 0;
    } else {
        int limite = p == PINKY ? 0 : p == INKY ? (livello == 1 ? 30 : 0)
                                                : (livello == 1 ? 60 : livello == 2 ? 50 : 0);
        esce = fan[p].puntini >= limite;
    }
    if (senza_mangiare >= (livello < 5 ? 240 : 180)) {
        esce = 1;
        senza_mangiare = 0;
    }
    if (esce)
        fan[p].stato = ESCE;
}

static void inverti_tutti(void)
{
    for (int i = 0; i < 4; i++)
        if (fan[i].stato == FUORI)
            fan[i].inverti = 1;
}

/* --- Pac-Man ---------------------------------------------------------- */

/* ciliegia, fragola, arancia (3-4), mela (5-6), melone (7-8), galaxian
 * (9-10), campana (11-12), chiave (dal 13) */
static int frutto_del_livello(int lv)
{
    return lv <= 1 ? 0 : lv == 2 ? 1 : lv <= 12 ? (lv + 1) / 2 : 7;
}

static int passi_da(mobile_t *m, int percento)
{
    m->acc += percento * 125;           /* 100% = 1,25 pixel per passo */
    int n = m->acc / 10000;
    m->acc %= 10000;
    return n;
}

static void mangia(void)
{
    int tx = pac.x / 8, ty = pac.y / 8;
    char c = casella(tx, ty);
    if (c == '.' || c == 'o') {
        lab[ty][tx] = ' ';
        rimasti--;
        mangiati++;
        senza_mangiare = 0;
        int p = preferito();
        if (usa_globale)
            globale++;
        else if (p >= 0)
            fan[p].puntini++;
        if (c == '.') {
            aggiungi_punti(10);
            pac_ferma = 1;
        } else {
            aggiungi_punti(50);
            pac_ferma = 3;
            catena = 0;
            if (d.blu_s) {
                blu_timer = d.blu_s * 60;
                for (int i = 0; i < 4; i++)
                    if (fan[i].stato != OCCHI && fan[i].stato != ENTRA)
                        fan[i].blu = 1;
            }
            inverti_tutti();
        }
        if (mangiati == 70 || mangiati == 170)
            frutto_timer = 560 + (int)(caso() % 40);
    }
    if (frutto_timer && ty == 17 && (tx == 13 || tx == 14)) {
        static const int valori[8] = { 100, 300, 500, 700, 1000, 2000, 3000, 5000 };
        frutto_valore = valori[frutto_del_livello(livello)];
        aggiungi_punti(frutto_valore);
        frutto_timer = 0;
        frutto_punti_timer = 120;
    }
}

static void muovi_pac(int n)
{
    pac_fermo = 0;
    while (n-- > 0) {
        if (voluto == OPPOSTO(pac.dir))
            pac.dir = voluto;
        if ((pac.x & 7) == 4 && (pac.y & 7) == 4) {
            int tx = pac.x / 8, ty = pac.y / 8;
            if (libera(tx + DX[voluto], ty + DY[voluto]))
                pac.dir = voluto;
            if (!libera(tx + DX[pac.dir], ty + DY[pac.dir])) {
                pac_fermo = 1;
                return;
            }
        }
        pac.x += DX[pac.dir];
        pac.y += DY[pac.dir];
        avvolgi(&pac);
        pac_passi++;
        mangia();
        if (pac_ferma)
            return;
    }
}

/* --- un passo di gioco ------------------------------------------------ */

static void collisioni(void)
{
    int ptx = pac.x / 8, pty = pac.y / 8;
    for (int i = 0; i < 4; i++) {
        fantasma_t *f = &fan[i];
        if (f->stato != FUORI || f->m.x / 8 != ptx || f->m.y / 8 != pty)
            continue;
        if (f->blu) {
            mangiato_valore = 200 << catena;
            if (catena < 3)
                catena++;
            aggiungi_punti(mangiato_valore);
            mangiato_i = i;
            f->stato = OCCHI;
            f->blu = 0;
            stato = MANGIATO;
            timer = 60;
        } else {
            stato = MORTE;
            timer = 150;
        }
        return;
    }
}

static void gioca(void)
{
    if (blu_timer > 0) {
        if (--blu_timer == 0)
            for (int i = 0; i < 4; i++)
                fan[i].blu = 0;
    } else {
        int durata = durata_modo(modo_i);
        if (durata >= 0 && ++modo_timer >= durata) {
            modo_i++;
            modo_timer = 0;
            inverti_tutti();
        }
    }
    if (pac_ferma > 0)
        pac_ferma--;
    else
        muovi_pac(passi_da(&pac, blu_timer ? d.pac_blu : d.pac));

    libera_fantasmi();
    for (int i = 0; i < 4; i++)
        muovi_fantasma(i, passi_da(&fan[i].m, velocita_fantasma(i)));
    if (elroy_sospeso && fan[CLYDE].stato != CASA)
        elroy_sospeso = 0;
    senza_mangiare++;
    if (frutto_timer > 0)
        frutto_timer--;
    if (frutto_punti_timer > 0)
        frutto_punti_timer--;
    collisioni();
    if (stato == GIOCO && rimasti == 0) {
        stato = LIVELLO_FATTO;
        timer = 180;
    }
}

static void leggi_direzione(const tasti_t *t)
{
    if (t->p_su) voluto = SU;
    else if (t->p_giu) voluto = GIU;
    else if (t->p_sinistra) voluto = SINISTRA;
    else if (t->p_destra) voluto = DESTRA;
    else if (t->su) voluto = SU;
    else if (t->giu) voluto = GIU;
    else if (t->sinistra) voluto = SINISTRA;
    else if (t->destra) voluto = DESTRA;
}

static void fine_partita(void)
{
    stato = FINE;
    timer = 240;
    if (punti >= record && punti > 0)
        record_salva("pacman", record);
}

static void passo(const tasti_t *t)
{
    tic++;
    if (t->pausa && stato != TITOLO && stato != FINE)
        pausa = !pausa;
    if (pausa)
        return;
    switch (stato) {
    case TITOLO:
        if (t->fuoco || t->invio)
            nuova_partita();
        break;
    case PRONTI:
        leggi_direzione(t);
        if (--timer == 0)
            stato = GIOCO;
        break;
    case GIOCO:
        leggi_direzione(t);
        gioca();
        break;
    case MANGIATO:
        leggi_direzione(t);
        if (--timer == 0)
            stato = GIOCO;
        break;
    case MORTE:
        if (--timer == 0) {
            if (--vite <= 0) {
                fine_partita();
            } else {
                posizioni();
                usa_globale = 1;
                globale = 0;
                elroy_sospeso = 1;
                stato = PRONTI;
                timer = 120;
            }
        }
        break;
    case LIVELLO_FATTO:
        if (--timer == 0) {
            livello++;
            nuovo_livello();
        }
        break;
    case FINE:
        if (--timer == 0 || (timer < 180 && (t->fuoco || t->invio)))
            stato = TITOLO;
        break;
    }
}

/* --- disegno ---------------------------------------------------------- */

/* tutto cio' che si muove si ritaglia sulla zona centrale (nel tunnel
 * non deve uscire sui lati); i lati allargano il ritaglio per le loro
 * icone */
static int ritaglio_x0 = CX, ritaglio_x1 = CX + CL_PX;

static void blocco(tela_t *t, int x, int y, int w, int h, uint16_t c)
{
    if (x < ritaglio_x0) { w -= ritaglio_x0 - x; x = ritaglio_x0; }
    if (x + w > ritaglio_x1) w = ritaglio_x1 - x;
    if (w > 0)
        tela_rett(t, x, y, w, h, c);
}

static void cerchio(tela_t *t, int cx, int cy, int r, uint16_t c)
{
    for (int y = -r; y <= r; y++) {
        int w = (int)sqrt((double)(r * r - y * y) + 0.5 * r);
        blocco(t, cx - w, cy + y, 2 * w + 1, 1, c);
    }
}

/* Pac-Man: un cerchio con la bocca aperta di "apertura" radianti (meta'
 * angolo) verso dir */
static void disegna_pac(tela_t *t, int sx, int sy, int dir, double apertura, int r)
{
    const uint16_t giallo = rgb(255, 255, 0);
    double ux = DX[dir], uy = DY[dir];
    for (int y = -r; y <= r; y++)
        for (int x = -r; x <= r; x++) {
            if (x * x + y * y > r * r + r / 2)
                continue;
            if (apertura > 0 && fabs(atan2(x * uy - y * ux, x * ux + y * uy)) < apertura)
                continue;
            blocco(t, sx + x, sy + y, 1, 1, giallo);
        }
}

static const char *const CORPO[2][14] = {
    { ".....####.....", "...########...", "..##########..", ".############.",
      ".############.", ".############.", "##############", "##############",
      "##############", "##############", "##############", "##############",
      "##.###..###.##", "#...##..##...#" },
    { ".....####.....", "...########...", "..##########..", ".############.",
      ".############.", ".############.", "##############", "##############",
      "##############", "##############", "##############", "##############",
      "###.##..##.###", ".#...#..#...#." },
};
static const char *const SCLERA[5] = { ".##.", "####", "####", "####", ".##." };

static const unsigned char tinte_fantasmi[4][3] = {
    { 255, 0, 0 }, { 255, 184, 255 }, { 0, 255, 255 }, { 255, 184, 82 },
};

static void disegna_fantasma(tela_t *t, int sx, int sy, int i, int dir, int blu, int lampo, int solo_occhi)
{
    int x0 = sx - 14, y0 = sy - 14;     /* 14x14 a scala 2, centrato */
    uint16_t corpo = blu ? (lampo ? rgb(222, 222, 255) : rgb(33, 33, 255))
                         : rgb(tinte_fantasmi[i][0], tinte_fantasmi[i][1], tinte_fantasmi[i][2]);
    if (!solo_occhi) {
        const char *const *c = CORPO[tic / 8 % 2];
        for (int y = 0; y < 14; y++)
            for (int x = 0; x < 14; x++)
                if (c[y][x] == '#')
                    blocco(t, x0 + 2 * x, y0 + 2 * y, 2, 2, corpo);
    }
    if (blu && !solo_occhi) {                   /* la faccia spaventata */
        uint16_t f = lampo ? rgb(255, 0, 0) : rgb(255, 184, 174);
        blocco(t, x0 + 8, y0 + 10, 4, 4, f);
        blocco(t, x0 + 16, y0 + 10, 4, 4, f);
        for (int x = 2; x < 12; x++)
            blocco(t, x0 + 2 * x, y0 + 2 * (x % 2 ? 9 : 10), 2, 2, f);
        return;
    }
    static const int pupilla[4][2] = { { 1, 0 }, { 0, 2 }, { 1, 3 }, { 2, 2 } };
    for (int e = 0; e < 2; e++) {
        int ex = (e ? 8 : 2) + DX[dir], ey = 3 + DY[dir];
        for (int y = 0; y < 5; y++)
            for (int x = 0; x < 4; x++)
                if (SCLERA[y][x] == '#')
                    blocco(t, x0 + 2 * (ex + x), y0 + 2 * (ey + y), 2, 2, rgb(255, 255, 255));
        blocco(t, x0 + 2 * (ex + pupilla[dir][0]), y0 + 2 * (ey + pupilla[dir][1]), 4, 4, rgb(33, 33, 255));
    }
}

/* la frutta, 12x12 a scala 2 con una lettera per colore */
static const char *const FRUTTA[8][12] = {
    { "........mm..", "......mm.m..", ".....m...m..", "....m....m..", ".rrm....m...", "rrrrr.rrr...",
      "rwrrrrrrrr..", "rrwrrrwrrr..", "rrrrr.rrwrr.", ".rrr..rrrrr.", ".......rrr..", "............" },
    { ".....gg.....", "...gggggg...", "..rrrggrrr..", ".rrwrrrrwrr.", ".rrrrrwrrrr.", ".rwrrrrrrwr.",
      "..rrrwrrrr..", "..rrrrrrwr..", "...rwrrrr...", "....rrrr....", ".....rr.....", "............" },
    { "......gg....", ".....g......", "...oooooo...", "..oooooooo..", ".oooooooooo.", ".owoooooooo.",
      ".oooooooooo.", ".oooooooooo.", "..oooooooo..", "...oooooo...", "............", "............" },
    { "......m.....", ".....m......", "..rrr.rrr...", ".rrrrrrrrr..", "rrwrrrrrrrr.", "rwrrrrrrrrr.",
      "rrrrrrrrrrr.", "rrrrrrrrrrr.", ".rrrrrrrrr..", "..rrr.rrr...", "............", "............" },
    { ".....m......", "....gggg....", "..gGgggGgg..", ".gggGgggGgg.", ".gGgggGgggg.", ".ggggGgggGg.",
      ".gGgggGgggg.", "..gggGgggg..", "...gggggg...", "............", "............", "............" },
    { ".....rr.....", "....yyyy....", "...yyyyyy...", "..uyyyyyyu..", ".uuuyyyyuuu.", "uuu.yyyy.uuu",
      "uu..yyyy..uu", "u....yy....u", ".....yy.....", "............", "............", "............" },
    { ".....yy.....", "....yyyy....", "...yyyyyy...", "..ywyyyyyy..", "..ywyyyyyy..", "..yyyyyyyy..",
      ".yyyyyyyyyy.", "yyyyyyyyyyyy", "cccccccccccc", ".....cc.....", "............", "............" },
    { "...cccccc...", "..cc....cc..", "..cccccccc..", ".....ww.....", ".....ww.....", ".....www....",
      ".....ww.....", ".....www....", ".....ww.....", "............", "............", "............" },
};

static uint16_t tinta(char c)
{
    switch (c) {
    case 'r': return rgb(255, 0, 0);
    case 'w': return rgb(255, 255, 255);
    case 'g': return rgb(0, 200, 60);
    case 'G': return rgb(0, 120, 40);
    case 'm': return rgb(180, 110, 40);
    case 'o': return rgb(255, 170, 40);
    case 'y': return rgb(255, 220, 0);
    case 'u': return rgb(40, 80, 255);
    case 'c': return rgb(0, 220, 255);
    }
    return 0;
}

static void disegna_frutto(tela_t *t, int k, int sx, int sy)
{
    for (int y = 0; y < 12; y++)
        for (int x = 0; x < 12; x++)
            if (FRUTTA[k][y][x] != '.')
                blocco(t, sx - 12 + 2 * x, sy - 12 + 2 * y, 2, 2, tinta(FRUTTA[k][y][x]));
}

static void testo_al_centro(tela_t *t, int y, int scala, uint16_t c, const char *s)
{
    tela_testo(t, CX + (CL_PX - testo_largo(s, scala)) / 2, y, scala, c, s);
}

static void disegna_labirinto(tela_t *t)
{
    int lampo = stato == LIVELLO_FATTO && timer < 120 && timer / 12 % 2 == 0;
    const uint16_t muro = lampo ? rgb(255, 255, 255) : rgb(33, 33, 255);
    for (int y = 0; y < SCHERMO_A; y++) {
        uint16_t *r = t->px + y * t->passo + CX;
        const uint8_t *m = muri[y];
        for (int x = 0; x < CL_PX; x++)
            r[x] = m[x] ? muro : 0;
    }
    /* la porta della casa */
    tela_rett(t, SX(104), SYP(101), 32, 4, rgb(255, 184, 255));
    const uint16_t puntino = rgb(255, 184, 151);
    int pillole = stato != GIOCO || tic / 10 % 2 == 0;
    for (int ty = 0; ty < MA; ty++)
        for (int tx = 0; tx < ML; tx++) {
            char c = lab[ty][tx];
            if (c == '.')
                tela_rett(t, SX(tx * 8 + 3), SYP(ty * 8 + 3), 4, 4, puntino);
            else if (c == 'o' && pillole)
                cerchio(t, SX(tx * 8 + 4), SYP(ty * 8 + 4), 8, puntino);
        }
}

static void disegna_campo(tela_t *t)
{
    char b[16];
    disegna_labirinto(t);
    if (frutto_timer)
        disegna_frutto(t, frutto_del_livello(livello), SX(112), SYP(140));
    if (frutto_punti_timer) {
        snprintf(b, sizeof(b), "%d", frutto_valore);
        tela_testo(t, SX(112) - testo_largo(b, 2) / 2, SYP(140) - 7, 2, rgb(255, 184, 255), b);
    }
    int fantasmi = stato != LIVELLO_FATTO && !(stato == MORTE && timer <= 90);
    int lampo = blu_timer > 0 && blu_timer < d.lampi * 24 && blu_timer / 12 % 2 == 0;
    for (int i = 0; fantasmi && i < 4; i++) {
        const fantasma_t *f = &fan[i];
        if (stato == MANGIATO && i == mangiato_i) {
            snprintf(b, sizeof(b), "%d", mangiato_valore);
            tela_testo(t, SX(f->m.x) - testo_largo(b, 2) / 2, SYP(f->m.y) - 7, 2, rgb(0, 255, 255), b);
            continue;
        }
        disegna_fantasma(t, SX(f->m.x), SYP(f->m.y), i, f->m.dir, f->blu, lampo,
                         f->stato == OCCHI || f->stato == ENTRA);
    }
    if (stato == MORTE && timer <= 90) {
        double a = M_PI * (90 - timer) / 75.0;
        if (a < M_PI)
            disegna_pac(t, SX(pac.x), SYP(pac.y), SU, a, 13);
    } else if (stato != MANGIATO) {
        static const double bocca[4] = { 0.85, 0.45, 0.0, 0.45 };
        double a = stato == PRONTI || stato == LIVELLO_FATTO ? 0.0
                 : pac_fermo ? 0.45 : bocca[pac_passi / 2 % 4];
        disegna_pac(t, SX(pac.x), SYP(pac.y), pac.dir, a, 13);
    }
    if (stato == PRONTI)
        testo_al_centro(t, SYP(140) - 7, 2, rgb(255, 255, 0), "PRONTI!");
    else if (stato == FINE)
        testo_al_centro(t, SYP(140) - 7, 2, rgb(255, 0, 0), "PARTITA FINITA");
    if (pausa) {
        tela_rett(t, CX + 144, 200, 160, 50, 0);
        testo_al_centro(t, 210, 4, rgb(255, 255, 255), "PAUSA");
    }
}

static void disegna_titolo(tela_t *t)
{
    static const char *const nomi[4] = { "BLINKY", "PINKY", "INKY", "CLYDE" };
    tela_rett(t, CX, 0, CL_PX, SCHERMO_A, 0);
    testo_al_centro(t, 34, 6, rgb(255, 255, 0), "PAC-MAN");
    for (int i = 0; i < 4; i++) {
        int y = 124 + i * 48;
        disegna_fantasma(t, CX + 110, y + 10, i, DESTRA, 0, 0, 0);
        tela_testo(t, CX + 150, y, 3, rgb(tinte_fantasmi[i][0], tinte_fantasmi[i][1], tinte_fantasmi[i][2]), nomi[i]);
    }
    const uint16_t puntino = rgb(255, 184, 151), bianco = rgb(255, 255, 255);
    tela_rett(t, CX + 148, 330, 4, 4, puntino);
    tela_testo(t, CX + 176, 325, 2, bianco, "10 PUNTI");
    cerchio(t, CX + 150, 360, 8, puntino);
    tela_testo(t, CX + 176, 354, 2, bianco, "50 PUNTI");
    if (tic / 30 % 2 == 0)
        testo_al_centro(t, 400, 2, bianco, "PREMI SPAZIO PER GIOCARE");
    char b[32];
    snprintf(b, sizeof(b), "ESC: TORNA %s", esc_porta_a()[0] == 'M' ? "AL MENU" : "AI GIOCHI");
    testo_al_centro(t, 436, 2, rgb(140, 170, 200), b);
}

static int lati_ultimi[5], lati_da_fare;

static void disegna_lati(tela_t *t)
{
    int ora[5] = { punti, record, livello, vite, stato == TITOLO };
    if (memcmp(ora, lati_ultimi, sizeof(ora))) {
        memcpy(lati_ultimi, ora, sizeof(ora));
        lati_da_fare = 2;
    }
    if (!lati_da_fare)
        return;
    lati_da_fare--;
    const uint16_t azzurro = rgb(80, 220, 255), bianco = rgb(255, 255, 255), grigio = rgb(140, 170, 200);
    char b[32];
    for (int lato = 0; lato < 2; lato++) {
        int x0 = lato ? CX + CL_PX : 0;
        tela_sfumatura(t, x0, 0, CX, SCHERMO_A, 4, 18, 48, 0, 0, 8);
        tela_rett(t, lato ? x0 : CX - 3, 0, 3, SCHERMO_A, rgb(0, 150, 220));
    }
    int gioca_ora = stato != TITOLO;
    ritaglio_x0 = 0;
    ritaglio_x1 = SCHERMO_L;
    tela_testo(t, 16, 24, 3, azzurro, "PUNTI");
    snprintf(b, sizeof(b), "%06d", gioca_ora ? punti : 0);
    tela_testo(t, 16, 54, 4, bianco, b);
    tela_testo(t, 16, 124, 3, azzurro, "RECORD");
    snprintf(b, sizeof(b), "%06d", record);
    tela_testo(t, 16, 154, 4, bianco, b);
    tela_testo(t, 16, 224, 3, azzurro, "LIVELLO");
    snprintf(b, sizeof(b), "%d", gioca_ora ? livello : 1);
    tela_testo(t, 16, 254, 4, bianco, b);
    tela_testo(t, 16, 324, 3, azzurro, "VITE");
    for (int i = 0; gioca_ora && i < vite - 1 && i < 5; i++)
        disegna_pac(t, 30 + i * 32, 376, SINISTRA, 0.6, 11);
    tela_testo(t, 16, 430, 2, grigio, "VITA IN PIU'");
    tela_testo(t, 16, 448, 2, grigio, "A 10000 PUNTI");

    int x = CX + CL_PX + 14;
    tela_testo(t, x, 24, 3, azzurro, "FRUTTA");
    if (gioca_ora)
        for (int k = 0, lv = livello > 7 ? livello - 6 : 1; lv <= livello; lv++, k++)
            disegna_frutto(t, frutto_del_livello(lv), x + 14 + (k % 4) * 36, 74 + (k / 4) * 36);
    tela_testo(t, x, 190, 3, azzurro, "TASTI");
    tela_testo(t, x, 226, 2, bianco, "FRECCE MUOVI");
    tela_testo(t, x, 250, 2, bianco, "P    PAUSA");
    snprintf(b, sizeof(b), "ESC  %s", esc_porta_a());
    tela_testo(t, x, 274, 2, bianco, b);
    ritaglio_x0 = CX;
    ritaglio_x1 = CX + CL_PX;
}

/* --- il gioco per giochi.c ------------------------------------------- */

static void entra(void)
{
    prepara_muri();
#ifdef HOMETERMINAL_PC
    seme = 4242;
#else
    seme = (unsigned int)time(NULL) | 1;
#endif
    record = record_leggi("pacman");
    stato = TITOLO;
    pausa = 0;
    memset(lati_ultimi, 0xff, sizeof(lati_ultimi));
    lati_da_fare = 2;
}

static void disegna(tela_t *t)
{
    if (stato == TITOLO)
        disegna_titolo(t);
    else
        disegna_campo(t);
    disegna_lati(t);
}

static void esci(void)
{
    if (punti >= record && punti > 0)
        record_salva("pacman", record);
}

static int leggi(void)
{
    return record_leggi("pacman");
}

static void icona(tela_t *t, int x, int y)
{
    const uint16_t giallo = rgb(255, 255, 0);
    for (int dy = -28; dy <= 28; dy++)
        for (int dx = -28; dx <= 28; dx++) {
            if (dx * dx + dy * dy > 28 * 28 || (dx > 0 && abs(dy) < dx * 3 / 4))
                continue;
            tela_rett(t, x + 32 + dx, y + 32 + dy, 1, 1, giallo);
        }
}

const gioco_t gioco_pacman = {
    "PAC-MAN", "pacman", "NAMCO 1980: MANGIA E SCAPPA",
    entra, passo, disegna, esci, leggi, icona, NULL,
};
