/*
 * giochi - la stazione giochi: la scelta del gioco e i giochi,
 * in un solo programma (vedi gioco.h).
 *
 *   giochi            la scelta del gioco
 *   giochi <id>       subito quel gioco (invaders, tetris, pacman, pong)
 *   <id>              lo stesso (collegamenti installati dal Makefile)
 *
 * Un solo programma, e non uno per gioco lanciato dalla scelta: la scheda
 * video si apre una volta sola, passare da un gioco all'altro non cambia
 * il "padrone" del display ne' il modo video (vedi la wiki, 17-trappole: i
 * passaggi fra programmi DRM sono il momento delicato).
 *
 * Tasti nella scelta: frecce su/giu' (o sinistra/destra) scelgono, Invio o
 * Spazio aprono il gioco, Esc torna al menu delle modalita' (uscita 10).
 * Dentro un gioco Esc torna alla scelta; se il gioco e' stato aperto da
 * solo, al menu delle modalita'.
 */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "gioco.h"
#include "grafica.h"
#include "vt.h"

#ifdef HOMETERMINAL_PC
void pc_configura(int argc, char **argv);
int pc_finito(void);
#endif

#define ESCI_AL_MENU 10
#define PASSI_AL_SECONDO 60

static const gioco_t *const giochi[] = { &gioco_invaders, &gioco_tetris, &gioco_pacman, &gioco_pong };
#define N_GIOCHI ((int)(sizeof(giochi) / sizeof(giochi[0])))

static const gioco_t *diretto;
static volatile sig_atomic_t fine;

const char *esc_porta_a(void)
{
    return diretto ? "MENU" : "GIOCHI";
}

static void segnale(int s)
{
    (void)s;
    fine = 1;
}

/* --- la scelta del gioco --------------------------------------------- */

static int scelto, scelta_da_fare;
static int record[N_GIOCHI];

static void scelta_entra(void)
{
    for (int i = 0; i < N_GIOCHI; i++)
        record[i] = giochi[i]->record();
    scelta_da_fare = 2;
}

/* il gioco da aprire, o -1 */
static int scelta_passo(const tasti_t *t)
{
    int prima = scelto;
    if (t->p_su || t->p_sinistra)
        scelto = (scelto + N_GIOCHI - 1) % N_GIOCHI;
    if (t->p_giu || t->p_destra)
        scelto = (scelto + 1) % N_GIOCHI;
    if (scelto != prima)
        scelta_da_fare = 2;
    return t->invio || t->fuoco ? scelto : -1;
}

/* Si ridisegna solo quando cambia la scelta (due volte: due buffer). */
static void scelta_disegna(tela_t *t)
{
    const uint16_t azzurro = rgb(80, 220, 255), bianco = rgb(255, 255, 255),
                   giallo = rgb(255, 220, 60), grigio = rgb(140, 170, 200);
    char b[32];
    if (!scelta_da_fare)
        return;
    scelta_da_fare--;
    tela_sfumatura(t, 0, 0, SCHERMO_L, SCHERMO_A, 4, 18, 48, 0, 0, 8);
    tela_testo(t, (SCHERMO_L - testo_largo("GIOCHI", 5)) / 2, 18, 5, azzurro, "GIOCHI");
    for (int i = 0; i < N_GIOCHI; i++) {
        int y = 78 + i * 88, sel = i == scelto;
        if (sel) {
            tela_rett(t, 96, y, 608, 80, rgb(0, 150, 220));
            tela_rett(t, 99, y + 3, 602, 74, rgb(0, 45, 95));
        } else {
            tela_rett(t, 96, y, 608, 1, rgb(20, 60, 110));
            tela_rett(t, 96, y + 79, 608, 1, rgb(20, 60, 110));
        }
        giochi[i]->icona(t, 112, y + 8);
        tela_testo(t, 196, y + 12, 4, sel ? giallo : bianco, giochi[i]->nome);
        tela_testo(t, 196, y + 50, 2, grigio, giochi[i]->riga);
        const char *etichetta = giochi[i]->nome_record ? giochi[i]->nome_record : "RECORD";
        tela_testo(t, 700 - testo_largo(etichetta, 2) - 16, y + 12, 2, azzurro, etichetta);
        snprintf(b, sizeof(b), "%d", record[i]);
        tela_testo(t, 700 - testo_largo(b, 3) - 16, y + 36, 3, bianco, b);
    }
    const char *aiuto = "SU/GIU SCEGLI   INVIO GIOCA   ESC MENU";
    tela_testo(t, (SCHERMO_L - testo_largo(aiuto, 2)) / 2, 446, 2, grigio, aiuto);
}

/* --- il ritmo e i tasti ---------------------------------------------- */

#ifndef HOMETERMINAL_PC
static double adesso(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}
#endif

/* I tasti letti in un fotogramma si sommano a quelli non ancora usati:
 * con il display a 66 Hz e il gioco a 60 passi, un fotogramma ogni tanto
 * non ha nessun passo, e una pressione non deve perdersi. */
static void accumula(tasti_t *in_attesa, const tasti_t *letti)
{
    in_attesa->sinistra = letti->sinistra;
    in_attesa->destra = letti->destra;
    in_attesa->su = letti->su;
    in_attesa->giu = letti->giu;
    in_attesa->tasto_w = letti->tasto_w;
    in_attesa->tasto_s = letti->tasto_s;
    in_attesa->p_sinistra += letti->p_sinistra;
    in_attesa->p_destra += letti->p_destra;
    in_attesa->p_su += letti->p_su;
    in_attesa->p_giu += letti->p_giu;
    in_attesa->fuoco += letti->fuoco;
    in_attesa->invio += letti->invio;
    in_attesa->pausa += letti->pausa;
    in_attesa->esc += letti->esc;
    in_attesa->tasto_z += letti->tasto_z;
    in_attesa->tasto_x += letti->tasto_x;
}

static void usati(tasti_t *t)
{
    t->p_sinistra = t->p_destra = t->p_su = t->p_giu = 0;
    t->fuoco = t->invio = t->pausa = t->esc = t->tasto_z = t->tasto_x = 0;
}

static void uso(void)
{
    fprintf(stderr, "uso: giochi [");
    for (int i = 0; i < N_GIOCHI; i++)
        fprintf(stderr, "%s%s", i ? "|" : "", giochi[i]->id);
    fprintf(stderr, "]\n");
}

int main(int argc, char **argv)
{
    const char *nome = strrchr(argv[0], '/'), *arg;
    nome = nome ? nome + 1 : argv[0];
#ifdef HOMETERMINAL_PC
    pc_configura(argc, argv);
    arg = optind < argc ? argv[optind] : NULL;
#else
    arg = argc > 1 ? argv[1] : NULL;
#endif
    for (int i = 0; i < N_GIOCHI; i++) {
        if (!strcmp(nome, giochi[i]->id))
            diretto = giochi[i];
        if (arg && !strcmp(arg, giochi[i]->id))
            diretto = giochi[i];
    }
    if (arg && !diretto) {
        uso();
        return 2;
    }

    struct sigaction sa = { .sa_handler = segnale };
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    vt_grafica();
    tastiera_apri();
    if (schermo_apri()) {
        tastiera_chiudi();
        vt_ripristina();
        return 1;
    }

    const gioco_t *g = diretto;
    if (g)
        g->entra();
    else
        scelta_entra();
    int codice = 0;
    tasti_t letti, in_attesa;
    memset(&in_attesa, 0, sizeof(in_attesa));
#ifndef HOMETERMINAL_PC
    double prima = adesso(), resto = 0;
#endif

    while (!fine) {
        tastiera_leggi(&letti);
        accumula(&in_attesa, &letti);
#ifdef HOMETERMINAL_PC
        int passi = 1;
#else
        double ora = adesso();
        resto += ora - prima;
        prima = ora;
        int passi = (int)(resto * PASSI_AL_SECONDO);
        resto -= (double)passi / PASSI_AL_SECONDO;
        if (passi > 4) {            /* dopo un'attesa lunga non si rincorre */
            passi = 4;
            resto = 0;
        }
#endif
        for (int i = 0; i < passi && !fine; i++) {
            if (in_attesa.esc) {
                if (g && !diretto) {
                    g->esci();
                    g = NULL;
                    scelta_entra();
                } else {
                    codice = ESCI_AL_MENU;
                    fine = 1;
                }
            } else if (g) {
                g->passo(&in_attesa);
            } else {
                int n = scelta_passo(&in_attesa);
                if (n >= 0) {
                    g = giochi[n];
                    g->entra();
                }
            }
            usati(&in_attesa);
        }
        if (fine)
            break;
        tela_t *tela = schermo_retro();
        if (g)
            g->disegna(tela);
        else
            scelta_disegna(tela);
        schermo_mostra();
#ifdef HOMETERMINAL_PC
        if (pc_finito())
            break;
#endif
    }
    if (g)
        g->esci();
    schermo_chiudi();
    tastiera_chiudi();
    vt_ripristina();
    return codice;
}
