/* Ping-pong (Pong, Atari 1972): one player against the computer, or two. */

#include <stdio.h>
#include <string.h>
#include <time.h>

#include "gioco.h"
#include "grafica.h"
#include "record.h"

#define SPONDA 8
#define R_L 12
#define R_A 64
#define R_X0 48
#define R_X1 (SCHERMO_L - 48 - R_L)
#define R_YMIN (SPONDA + 24)
#define R_YMAX (SCHERMO_A - SPONDA - R_A)
#define P 12
#define VEL_RACCHETTA 7
#define VEL_COMPUTER 5
#define PUNTI_VITTORIA 11
#define F 256

enum { TITOLO, SERVIZIO, GIOCO, FINE };

static int stato, timer, pausa, due_giocatori, scelta_modo;
static int punti[2], vinte;
static int ry[2];
static int bx, by, vx, vy;
static int colpi, verso_servizio, errore;
static unsigned long tic;
static unsigned int seme = 1;

static unsigned int caso(void)
{
    seme ^= seme << 13;
    seme ^= seme >> 17;
    seme ^= seme << 5;
    return seme;
}

static int velocita(void)
{
    return colpi < 4 ? 4 * F : colpi < 12 ? 11 * F / 2 : 7 * F;
}

static void servi(void)
{
    bx = (SCHERMO_L - P) / 2 * F;
    by = (SCHERMO_A - P) / 2 * F;
    colpi = 0;
    vx = verso_servizio * velocita();
    vy = ((int)(caso() % 5) - 2) * F / 2;
    errore = 0;
    stato = SERVIZIO;
    timer = 60;
}

static void nuova_partita(void)
{
    due_giocatori = scelta_modo;
    punti[0] = punti[1] = 0;
    ry[0] = ry[1] = (SCHERMO_A - R_A) / 2;
    verso_servizio = caso() % 2 ? 1 : -1;
    pausa = 0;
    servi();
}

static void muovi_racchetta(int i, int verso, int v)
{
    ry[i] += verso * v;
    if (ry[i] < R_YMIN)
        ry[i] = R_YMIN;
    if (ry[i] > R_YMAX)
        ry[i] = R_YMAX;
}

static void computer(void)
{
    int centro = ry[1] + R_A / 2;
    int bersaglio = vx > 0 ? by / F + P / 2 + errore : SCHERMO_A / 2;
    if (centro < bersaglio - 4)
        muovi_racchetta(1, 1, VEL_COMPUTER);
    else if (centro > bersaglio + 4)
        muovi_racchetta(1, -1, VEL_COMPUTER);
}

static void rimbalzo(int i)
{
    static const int inclinazione[8] = { -12, -8, -4, 0, 0, 4, 8, 12 };
    int y = by / F + P / 2 - ry[i];
    int parte = y < 0 ? 0 : y >= R_A ? 7 : y / 8;
    colpi++;
    int v = velocita();
    vx = i == 0 ? v : -v;
    vy = v * inclinazione[parte] / 10;
    bx = (i == 0 ? R_X0 + R_L : R_X1 - P) * F;
    if (i == 0)
        errore = (int)(caso() % 57) - 28;
}

static void muovi_palla(void)
{
    bx += vx;
    by += vy;
    if (by < SPONDA * F) {
        by = 2 * SPONDA * F - by;
        vy = -vy;
    } else if (by > (SCHERMO_A - SPONDA - P) * F) {
        by = 2 * (SCHERMO_A - SPONDA - P) * F - by;
        vy = -vy;
    }
    int x = bx / F, y = by / F;
    if (vx < 0 && x <= R_X0 + R_L && x + P >= R_X0 && y + P >= ry[0] && y <= ry[0] + R_A)
        rimbalzo(0);
    else if (vx > 0 && x + P >= R_X1 && x <= R_X1 + R_L && y + P >= ry[1] && y <= ry[1] + R_A)
        rimbalzo(1);

    int chi = x + P < 0 ? 1 : x > SCHERMO_L ? 0 : -1;
    if (chi < 0)
        return;
    punti[chi]++;
    verso_servizio = chi == 0 ? 1 : -1;
    if (punti[chi] >= PUNTI_VITTORIA) {
        stato = FINE;
        timer = 300;
        if (!due_giocatori && chi == 0) {
            vinte++;
            record_salva("pong", vinte);
        }
    } else {
        servi();
    }
}

static void passo(const tasti_t *t)
{
    tic++;
    if (t->pausa && stato != TITOLO && stato != FINE)
        pausa = !pausa;
    if (pausa)
        return;
    if (stato == TITOLO) {
        if (t->p_su || t->p_giu || t->p_sinistra || t->p_destra)
            scelta_modo = !scelta_modo;
        if (t->fuoco || t->invio)
            nuova_partita();
        return;
    }
    if (stato == FINE) {
        if (--timer == 0 || (timer < 240 && (t->fuoco || t->invio)))
            stato = TITOLO;
        return;
    }
    if (due_giocatori) {
        muovi_racchetta(0, t->tasto_s - t->tasto_w, VEL_RACCHETTA);
        muovi_racchetta(1, t->giu - t->su, VEL_RACCHETTA);
    } else {
        int v = (t->giu || t->tasto_s) - (t->su || t->tasto_w);
        muovi_racchetta(0, v, VEL_RACCHETTA);
        computer();
    }
    if (stato == SERVIZIO) {
        if (--timer == 0)
            stato = GIOCO;
        return;
    }
    muovi_palla();
}

static void nero(tela_t *t)
{
    for (int y = 0; y < SCHERMO_A; y++)
        memset(t->px + y * t->passo, 0, SCHERMO_L * sizeof(uint16_t));
}

static void centrato(tela_t *t, int y, int scala, uint16_t c, const char *s)
{
    tela_testo(t, (SCHERMO_L - testo_largo(s, scala)) / 2, y, scala, c, s);
}

static void disegna_titolo(tela_t *t)
{
    const uint16_t bianco = rgb(255, 255, 255), grigio = rgb(150, 150, 150);
    centrato(t, 50, 8, bianco, "PING-PONG");
    static const char *const modi[2] = { "1 GIOCATORE", "2 GIOCATORI" };
    for (int i = 0; i < 2; i++) {
        int y = 170 + i * 50;
        int x = (SCHERMO_L - testo_largo(modi[i], 4)) / 2;
        tela_testo(t, x, y, 4, i == scelta_modo ? bianco : grigio, modi[i]);
        if (i == scelta_modo)
            tela_rett(t, x - 36, y + 8, 16, 16, bianco);
    }
    centrato(t, 296, 2, grigio, scelta_modo ? "W/S A SINISTRA, FRECCE A DESTRA"
                                            : "FRECCE O W/S, CONTRO IL COMPUTER");
    centrato(t, 322, 2, grigio, "VINCE CHI ARRIVA A 11");
    if (tic / 30 % 2 == 0)
        centrato(t, 380, 2, bianco, "PREMI SPAZIO PER GIOCARE");
    char b[40];
    snprintf(b, sizeof(b), "SU/GIU SCEGLI   P PAUSA   ESC %s", esc_porta_a());
    centrato(t, 430, 2, grigio, b);
}

static void disegna(tela_t *t)
{
    const uint16_t bianco = rgb(255, 255, 255);
    char b[32];
    nero(t);
    if (stato == TITOLO) {
        disegna_titolo(t);
        return;
    }
    tela_rett(t, 0, 0, SCHERMO_L, SPONDA, bianco);
    tela_rett(t, 0, SCHERMO_A - SPONDA, SCHERMO_L, SPONDA, bianco);
    for (int y = SPONDA + 8; y < SCHERMO_A - SPONDA; y += 32)
        tela_rett(t, SCHERMO_L / 2 - 2, y, 4, 16, bianco);
    for (int i = 0; i < 2; i++) {
        snprintf(b, sizeof(b), "%d", punti[i]);
        int x = i ? SCHERMO_L / 2 + 70 : SCHERMO_L / 2 - 70 - testo_largo(b, 9);
        tela_testo(t, x, 28, 9, bianco, b);
    }
    tela_rett(t, R_X0, ry[0], R_L, R_A, bianco);
    tela_rett(t, R_X1, ry[1], R_L, R_A, bianco);
    if (stato == GIOCO || (stato == SERVIZIO && timer / 8 % 2 == 0))
        tela_rett(t, bx / F, by / F, P, P, bianco);
    if (stato == FINE) {
        const char *chi = due_giocatori ? (punti[0] > punti[1] ? "VINCE SINISTRA" : "VINCE DESTRA")
                                        : (punti[0] > punti[1] ? "HAI VINTO!" : "VINCE IL COMPUTER");
        tela_rett(t, 160, 190, 480, 100, 0);
        centrato(t, 214, 4, bianco, chi);
        if (!due_giocatori) {
            snprintf(b, sizeof(b), "PARTITE VINTE: %d", vinte);
            centrato(t, 258, 2, rgb(150, 150, 150), b);
        }
    }
    if (pausa) {
        tela_rett(t, 300, 210, 200, 56, 0);
        centrato(t, 222, 4, bianco, "PAUSA");
    }
}

static void entra(void)
{
#ifdef HOMETERMINAL_PC
    seme = 777;
#else
    seme = (unsigned int)time(NULL) | 1;
#endif
    vinte = record_leggi("pong");
    stato = TITOLO;
    pausa = 0;
}

static void esci(void)
{
}

static int leggi(void)
{
    return record_leggi("pong");
}

static void icona(tela_t *t, int x, int y)
{
    const uint16_t bianco = rgb(255, 255, 255);
    tela_rett(t, x + 4, y + 8, 8, 32, bianco);
    tela_rett(t, x + 52, y + 24, 8, 32, bianco);
    tela_rett(t, x + 30, y + 20, 8, 8, bianco);
    for (int k = 0; k < 4; k++)
        tela_rett(t, x + 33, y + 34 + k * 8, 2, 4, bianco);
}

const gioco_t gioco_pong = {
    "PING-PONG", "pong", "ATARI 1972: IN DUE O DA SOLO",
    entra, passo, disegna, esci, leggi, icona, "VINTE",
};
