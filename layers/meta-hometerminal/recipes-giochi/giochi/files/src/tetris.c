/*
 * tetris - Tetris per la stazione (un gioco di giochi.c, vedi
 * gioco.h), con le regole della versione NES (Nintendo, 1989):
 *   - campo 10x20, sette pezzi (T, J, Z, O, S, L, I) che nascono al centro
 *     in alto; rotazione "Nintendo": T, J, L girano attorno al blocco
 *     centrale, S, Z, I hanno due posizioni fisse, nessun "calcio" contro
 *     i muri (se non c'e' posto il pezzo non gira).
 *   - Estrazione: un numero da 0 a 7; se esce 7 o lo stesso pezzo di
 *     prima, se ne estrae un altro da 0 a 6, che vale comunque.
 *   - Gravita': fotogrammi per scendere di una riga secondo il livello
 *     (48, 43, 38, 33, 28, 23, 18, 13, 8, 6, poi 5, 4, 3, 2 e dal 29 uno).
 *     Nessun ritardo di blocco: appena non puo' scendere, il pezzo si
 *     ferma.
 *   - Spostamento laterale con il DAS della NES: un passo subito, poi
 *     tenendo premuto un passo dopo 16 fotogrammi e poi ogni 6; contro un
 *     muro il DAS resta carico.
 *   - Giu' tenuto: una riga ogni 2 fotogrammi, un punto per riga.
 *   - Righe: 40, 100, 300, 1200 punti per 1, 2, 3, 4 righe, per (livello
 *     + 1). Un livello ogni 10 righe, partendo da quello scelto (0-9): con
 *     partenza N il primo salto arriva a (N+1)*10 righe.
 *   - Dopo che un pezzo si ferma, 10-18 fotogrammi prima del prossimo
 *     (piu' in alto si e' fermato, piu' si aspetta); le righe piene
 *     spariscono dal centro verso i lati in 20 fotogrammi.
 *   - La partita finisce quando il pezzo nuovo non ha posto.
 *   - In pausa il campo si nasconde, come sulla NES.
 * In piu' rispetto alla NES: Spazio fa cadere il pezzo di colpo (2 punti
 * per riga), e i pezzi hanno i colori di oggi invece della tavolozza per
 * livello.
 *
 * Tasti: frecce sinistra/destra muovono, su o X girano in senso orario, Z
 * in senso antiorario, giu' scende veloce, Spazio fa cadere, P pausa; sul
 * titolo sinistra/destra scelgono il livello di partenza. Il record resta
 * in ~/.local/share/giochi/tetris.record.
 */
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "gioco.h"
#include "grafica.h"
#include "record.h"

#define L 10
#define A 20
#define CELLA 22
#define CX 176                          /* la zona centrale, come per gli invasori */
#define CL_PX 448
#define BX (CX + (CL_PX - L * CELLA) / 2)   /* 290 */
#define BY ((SCHERMO_A - A * CELLA) / 2)    /* 20 */

enum { T, J, Z, O, S, LL, I, N_PEZZI };
enum { TITOLO, CADE, CANCELLA, ATTESA, FINE };

/* posizioni dei quattro blocchi rispetto al centro, nelle quattro
 * rotazioni in senso orario (S, Z, I ne hanno due, O una) */
static signed char forme[N_PEZZI][4][4][2];

static const signed char nascita[N_PEZZI][4][2] = {
    [T] = { { -1, 0 }, { 0, 0 }, { 1, 0 }, { 0, 1 } },
    [J] = { { -1, 0 }, { 0, 0 }, { 1, 0 }, { 1, 1 } },
    [Z] = { { -1, 0 }, { 0, 0 }, { 0, 1 }, { 1, 1 } },
    [O] = { { -1, 0 }, { 0, 0 }, { -1, 1 }, { 0, 1 } },
    [S] = { { 0, 0 }, { 1, 0 }, { -1, 1 }, { 0, 1 } },
    [LL] = { { -1, 0 }, { 0, 0 }, { 1, 0 }, { -1, 1 } },
    [I] = { { -2, 0 }, { -1, 0 }, { 0, 0 }, { 1, 0 } },
};
static const signed char in_piedi[3][4][2] = {      /* Z, S, I verticali */
    { { 1, -1 }, { 1, 0 }, { 0, 0 }, { 0, 1 } },
    { { 0, -1 }, { 0, 0 }, { 1, 0 }, { 1, 1 } },
    { { 0, -2 }, { 0, -1 }, { 0, 0 }, { 0, 1 } },
};

static const unsigned char colori[N_PEZZI][3] = {
    [T] = { 180, 80, 255 }, [J] = { 50, 100, 255 }, [Z] = { 255, 60, 60 },
    [O] = { 255, 215, 40 }, [S] = { 60, 220, 90 }, [LL] = { 255, 150, 30 },
    [I] = { 40, 220, 255 },
};

static uint8_t griglia[A][L];           /* 0 vuota, altrimenti pezzo + 1 */
static int stato, pausa, timer, attesa;
static int pezzo, rot, px, py, prossimo;
static int punti, record, righe, livello, partenza;
static int gravita, das, giu_conta;
static int piene[4], n_piene;
static unsigned long tic;
static unsigned int seme = 1;

static void prepara_forme(void)
{
    for (int p = 0; p < N_PEZZI; p++)
        for (int r = 0; r < 4; r++)
            for (int b = 0; b < 4; b++) {
                int x = nascita[p][b][0], y = nascita[p][b][1];
                if (p == T || p == J || p == LL) {
                    for (int k = 0; k < r; k++) {   /* orario: (x,y) -> (-y,x) */
                        int t = x;
                        x = -y;
                        y = t;
                    }
                } else if ((p == Z || p == S || p == I) && r % 2) {
                    int k = p == Z ? 0 : p == S ? 1 : 2;
                    x = in_piedi[k][b][0];
                    y = in_piedi[k][b][1];
                }
                forme[p][r][b][0] = (signed char)x;
                forme[p][r][b][1] = (signed char)y;
            }
}

static unsigned int caso(void)
{
    seme ^= seme << 13;
    seme ^= seme >> 17;
    seme ^= seme << 5;
    return seme;
}

static int estrai(int prima)
{
    int p = (int)(caso() % 8);
    if (p == 7 || p == prima)
        p = (int)(caso() % 7);
    return p;
}

static int gravita_livello(int lv)
{
    static const int tab[10] = { 48, 43, 38, 33, 28, 23, 18, 13, 8, 6 };
    if (lv < 10) return tab[lv];
    if (lv < 13) return 5;
    if (lv < 16) return 4;
    if (lv < 19) return 3;
    if (lv < 29) return 2;
    return 1;
}

static int c_e_posto(int p, int r, int x, int y)
{
    for (int b = 0; b < 4; b++) {
        int cx = x + forme[p][r][b][0], cy = y + forme[p][r][b][1];
        if (cx < 0 || cx >= L || cy >= A)
            return 0;
        if (cy >= 0 && griglia[cy][cx])
            return 0;
    }
    return 1;
}

static void aggiungi_punti(int n)
{
    punti += n;
    if (punti > 999999)
        punti = 999999;
    if (punti > record)
        record = punti;
}

static void fine_partita(void)
{
    stato = FINE;
    timer = 240;
    if (punti >= record && punti > 0)
        record_salva("tetris", record);
}

static void nuovo_pezzo(void)
{
    pezzo = prossimo;
    prossimo = estrai(pezzo);
    rot = 0;
    px = 5;
    py = 0;
    gravita = 0;
    if (c_e_posto(pezzo, rot, px, py))
        stato = CADE;
    else
        fine_partita();
}

static void nuova_partita(void)
{
    memset(griglia, 0, sizeof(griglia));
    punti = righe = 0;
    livello = partenza;
    das = giu_conta = 0;
    pausa = 0;
    prossimo = estrai(7);
    nuovo_pezzo();
}

/* attesa prima del prossimo pezzo: 10 fotogrammi se il pezzo si e' fermato
 * nelle due righe in basso, 2 in piu' ogni 4 righe piu' su, al massimo 18 */
static int attesa_da(int riga_bassa)
{
    int a = 10 + 2 * ((A - 1 - riga_bassa + 2) / 4);
    return a > 18 ? 18 : a;
}

static void blocca(void)
{
    int basso = 0;
    for (int b = 0; b < 4; b++) {
        int x = px + forme[pezzo][rot][b][0], y = py + forme[pezzo][rot][b][1];
        if (y < 0) {                    /* fermo fuori dal campo */
            fine_partita();
            return;
        }
        griglia[y][x] = (uint8_t)(pezzo + 1);
        if (y > basso)
            basso = y;
    }
    attesa = attesa_da(basso);
    n_piene = 0;
    for (int y = 0; y < A; y++) {
        int k = 0;
        while (k < L && griglia[y][k])
            k++;
        if (k == L)
            piene[n_piene++] = y;
    }
    if (n_piene) {
        stato = CANCELLA;
        timer = 20;
    } else {
        stato = ATTESA;
        timer = attesa;
    }
}

static void togli_righe(void)
{
    static const int tab[5] = { 0, 40, 100, 300, 1200 };
    for (int i = 0; i < n_piene; i++) {
        int y = piene[i];               /* in ordine dall'alto: sotto non cambia */
        memmove(griglia[1], griglia[0], (size_t)y * L);
        memset(griglia[0], 0, L);
    }
    aggiungi_punti(tab[n_piene] * (livello + 1));
    righe += n_piene;
    if (righe > 999)
        righe = 999;
    if (righe / 10 > livello)
        livello = righe / 10;
    n_piene = 0;
}

static void muovi(const tasti_t *t)
{
    /* rotazione */
    int r = t->p_su || t->tasto_x ? 1 : t->tasto_z ? 3 : 0;
    if (r && c_e_posto(pezzo, (rot + r) % 4, px, py))
        rot = (rot + r) % 4;

    /* destra e sinistra con il DAS */
    int verso = 0;
    if (t->p_sinistra) {
        verso = -1;
        das = 0;
    } else if (t->p_destra) {
        verso = 1;
        das = 0;
    } else if (t->sinistra != t->destra && ++das >= 16) {
        verso = t->sinistra ? -1 : 1;
        das = 10;
    }
    if (verso) {
        if (c_e_posto(pezzo, rot, px + verso, py))
            px += verso;
        else
            das = 16;
    }

    /* caduta di colpo */
    if (t->fuoco) {
        while (c_e_posto(pezzo, rot, px, py + 1)) {
            py++;
            aggiungi_punti(2);
        }
        blocca();
        return;
    }

    /* giu' tenuto e gravita' */
    int scende = 0, spinto = 0;
    if (t->giu) {
        if (++giu_conta >= 2) {
            giu_conta = 0;
            scende = spinto = 1;
        }
    } else {
        giu_conta = 0;
    }
    if (++gravita >= gravita_livello(livello))
        scende = 1;
    if (scende) {
        gravita = 0;
        if (c_e_posto(pezzo, rot, px, py + 1)) {
            py++;
            if (spinto)
                aggiungi_punti(1);
        } else {
            blocca();
        }
    }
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
        if (t->p_sinistra && partenza > 0)
            partenza--;
        if (t->p_destra && partenza < 9)
            partenza++;
        if (t->fuoco || t->invio)
            nuova_partita();
        break;
    case CADE:
        muovi(t);
        break;
    case CANCELLA:
        if (--timer == 0) {
            togli_righe();
            stato = ATTESA;
            timer = attesa;
        }
        break;
    case ATTESA:
        if (t->sinistra != t->destra && das < 16)
            das++;                      /* il DAS si carica anche qui */
        if (--timer <= 0)
            nuovo_pezzo();
        break;
    case FINE:
        if (--timer == 0 || (timer < 180 && (t->fuoco || t->invio)))
            stato = TITOLO;
        break;
    }
}

/* --- disegno ---------------------------------------------------------- */

/* un blocco di n pixel, con la luce in alto a sinistra */
static void cella(tela_t *t, int x, int y, int p, int n)
{
    int r = colori[p][0], g = colori[p][1], b = colori[p][2], s = n / 7;
    tela_rett(t, x + 1, y + 1, n - 2, n - 2, rgb(r, g, b));
    tela_rett(t, x + 1, y + 1, n - 2, s, rgb(r + (255 - r) / 2, g + (255 - g) / 2, b + (255 - b) / 2));
    tela_rett(t, x + 1, y + 1, s, n - 2, rgb(r + (255 - r) / 3, g + (255 - g) / 3, b + (255 - b) / 3));
    tela_rett(t, x + 1, y + n - 1 - s, n - 2, s, rgb(r / 2, g / 2, b / 2));
    tela_rett(t, x + n - 1 - s, y + 1, s, n - 2, rgb(r * 2 / 3, g * 2 / 3, b * 2 / 3));
}

static void pezzo_a(tela_t *t, int p, int r, int x, int y, int n)
{
    for (int b = 0; b < 4; b++)
        cella(t, x + forme[p][r][b][0] * n, y + forme[p][r][b][1] * n, p, n);
}

static void centrato(tela_t *t, int y, int scala, uint16_t c, const char *s)
{
    tela_testo(t, CX + (CL_PX - testo_largo(s, scala)) / 2, y, scala, c, s);
}

static void disegna_titolo(tela_t *t)
{
    static const unsigned char tinte[6] = { Z, LL, O, S, I, T };
    const char *nome = "TETRIS";
    int x = CX + (CL_PX - testo_largo(nome, 7)) / 2;
    for (int i = 0; i < 6; i++) {
        char c[2] = { nome[i], 0 };
        const unsigned char *k = colori[tinte[i]];
        tela_testo(t, x + i * 42, 60, 7, rgb(k[0], k[1], k[2]), c);
    }
    const uint16_t bianco = rgb(255, 255, 255), grigio = rgb(140, 170, 200);
    char b[32];
    centrato(t, 200, 2, grigio, "LIVELLO DI PARTENZA");
    snprintf(b, sizeof(b), "<  %d  >", partenza);
    centrato(t, 232, 5, bianco, b);
    if (tic / 30 % 2 == 0)
        centrato(t, 330, 2, bianco, "PREMI SPAZIO PER GIOCARE");
    snprintf(b, sizeof(b), "ESC: TORNA %s", esc_porta_a()[0] == 'M' ? "AL MENU" : "AI GIOCHI");
    centrato(t, 380, 2, grigio, b);
    for (int p = 0; p < N_PEZZI; p++)       /* i sette pezzi in fila */
        pezzo_a(t, p, 0, CX + 34 + p * 62, 430, 14);
}

static void disegna_campo(tela_t *t)
{
    tela_rett(t, BX - 4, BY - 4, L * CELLA + 8, A * CELLA + 8, rgb(0, 150, 220));
    tela_rett(t, BX, BY, L * CELLA, A * CELLA, rgb(4, 8, 24));
    for (int k = 1; k < L; k++)
        tela_rett(t, BX + k * CELLA, BY, 1, A * CELLA, rgb(14, 24, 52));
    for (int k = 1; k < A; k++)
        tela_rett(t, BX, BY + k * CELLA, L * CELLA, 1, rgb(14, 24, 52));
    if (pausa) {
        tela_testo(t, BX + (L * CELLA - testo_largo("PAUSA", 4)) / 2, BY + 200, 4,
                   rgb(255, 255, 255), "PAUSA");
        return;
    }
    int largo = stato == CANCELLA ? (20 - timer) / 4 + 1 : 0;   /* dal centro ai lati */
    for (int y = 0; y < A; y++) {
        int piena = 0;
        for (int i = 0; i < n_piene; i++)
            piena |= piene[i] == y;
        for (int x = 0; x < L; x++) {
            if (!griglia[y][x])
                continue;
            if (piena && x >= L / 2 - largo && x < L / 2 + largo)
                continue;
            cella(t, BX + x * CELLA, BY + y * CELLA, griglia[y][x] - 1, CELLA);
        }
    }
    if (stato == CADE)
        for (int b = 0; b < 4; b++) {
            int y = py + forme[pezzo][rot][b][1];
            if (y >= 0)
                cella(t, BX + (px + forme[pezzo][rot][b][0]) * CELLA, BY + y * CELLA, pezzo, CELLA);
        }
    if (stato == FINE) {
        tela_rett(t, BX + 10, BY + 160, L * CELLA - 20, 100, rgb(0, 0, 0));
        tela_rett(t, BX + 10, BY + 160, L * CELLA - 20, 2, rgb(0, 150, 220));
        tela_rett(t, BX + 10, BY + 258, L * CELLA - 20, 2, rgb(0, 150, 220));
        tela_testo(t, BX + (L * CELLA - testo_largo("PARTITA", 4)) / 2, BY + 178, 4,
                   rgb(255, 255, 255), "PARTITA");
        tela_testo(t, BX + (L * CELLA - testo_largo("FINITA", 4)) / 2, BY + 216, 4,
                   rgb(255, 255, 255), "FINITA");
    }
}

static int lati_ultimi[6], lati_da_fare;

static void disegna_lati(tela_t *t)
{
    int ora[6] = { punti, record, righe, livello, stato == TITOLO ? -1 : prossimo, stato == TITOLO };
    if (memcmp(ora, lati_ultimi, sizeof(ora))) {
        memcpy(lati_ultimi, ora, sizeof(ora));
        lati_da_fare = 2;
    }
    if (!lati_da_fare)
        return;
    lati_da_fare--;
    const uint16_t azzurro = rgb(80, 220, 255), bianco = rgb(255, 255, 255);
    char b[32];
    for (int lato = 0; lato < 2; lato++) {
        int x0 = lato ? CX + CL_PX : 0;
        tela_sfumatura(t, x0, 0, CX, SCHERMO_A, 4, 18, 48, 0, 0, 8);
        tela_rett(t, lato ? x0 : CX - 3, 0, 3, SCHERMO_A, rgb(0, 150, 220));
    }
    tela_testo(t, 16, 24, 3, azzurro, "PUNTI");
    snprintf(b, sizeof(b), "%06d", punti);
    tela_testo(t, 16, 54, 4, bianco, b);
    tela_testo(t, 16, 124, 3, azzurro, "RECORD");
    snprintf(b, sizeof(b), "%06d", record);
    tela_testo(t, 16, 154, 4, bianco, b);
    tela_testo(t, 16, 224, 3, azzurro, "RIGHE");
    snprintf(b, sizeof(b), "%03d", stato == TITOLO ? 0 : righe);
    tela_testo(t, 16, 254, 4, bianco, b);
    tela_testo(t, 16, 324, 3, azzurro, "LIVELLO");
    snprintf(b, sizeof(b), "%02d", stato == TITOLO ? partenza : livello);
    tela_testo(t, 16, 354, 4, bianco, b);

    int x = CX + CL_PX + 14;
    tela_testo(t, x, 24, 3, azzurro, "PROSSIMO");
    if (stato != TITOLO)
        pezzo_a(t, prossimo, 0, x + 52, 80, CELLA);
    static const char *const aiuto[] = {
        "< >  MUOVI", "SU/X ORARIO", "Z ANTIORARIO", "GIU  SCENDI",
        "SPAZIO CADE", "P    PAUSA",
    };
    tela_testo(t, x, 190, 3, azzurro, "TASTI");
    for (int i = 0; i < 6; i++)
        tela_testo(t, x, 226 + i * 24, 2, bianco, aiuto[i]);
    snprintf(b, sizeof(b), "ESC  %s", esc_porta_a());
    tela_testo(t, x, 226 + 6 * 24, 2, bianco, b);
}

/* --- il gioco per giochi.c ------------------------------------------- */

static void entra(void)
{
    prepara_forme();
#ifdef HOMETERMINAL_PC
    seme = 12345;
#else
    seme = (unsigned int)time(NULL) | 1;
#endif
    record = record_leggi("tetris");
    stato = TITOLO;
    pausa = 0;
    memset(lati_ultimi, 0xff, sizeof(lati_ultimi));
    lati_da_fare = 2;
}

static void disegna(tela_t *t)
{
    tela_sfumatura(t, CX, 0, CL_PX, SCHERMO_A, 10, 16, 44, 0, 0, 10);
    if (stato == TITOLO)
        disegna_titolo(t);
    else
        disegna_campo(t);
    disegna_lati(t);
}

static void esci(void)
{
    if (punti >= record && punti > 0)
        record_salva("tetris", record);
}

static int leggi(void)
{
    return record_leggi("tetris");
}

static void icona(tela_t *t, int x, int y)
{
    prepara_forme();
    pezzo_a(t, T, 0, x + 22, y + 12, 20);
}

const gioco_t gioco_tetris = {
    "TETRIS", "tetris", "NINTENDO 1989: COMPLETA LE RIGHE",
    entra, passo, disegna, esci, leggi, icona, NULL,
};
