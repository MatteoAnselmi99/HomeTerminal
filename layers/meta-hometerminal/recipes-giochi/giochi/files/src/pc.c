/*
 * giochi - prova sul PC: al posto del display un buffer in memoria,
 * al posto della tastiera un giocatore automatico. Serve per gli
 * screenshot e per far girare i giochi per migliaia di fotogrammi
 * (anche con -fsanitize) senza la scheda.
 *
 *   giochi-pc [-n fotogrammi] [-s f1,f2,...] [-o prefisso]
 *                    [-i attesa] [-x f1,f2,...] [-f periodo] [gioco]
 *
 * -s: i fotogrammi da salvare come <prefisso>-<f>.ppm; -i: per quanti
 * fotogrammi il giocatore automatico non tocca niente (schermata del
 * titolo); -x: i fotogrammi in cui preme Esc; -f: ogni quanti fotogrammi
 * preme Spazio (7). Senza gioco parte dalla scelta.
 */
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "schermo.h"
#include "tastiera.h"

static uint16_t buffer[SCHERMO_L * SCHERMO_A];
static tela_t tela = { buffer, SCHERMO_L };
static unsigned long fotogramma, fine_a = 3000;
static unsigned long scatti[32];
static int n_scatti;
static const char *prefisso = "giochi";
static unsigned long attesa, periodo_fuoco = 7;
static unsigned long esc[32];
static int n_esc;

void pc_configura(int argc, char **argv)
{
    int o;
    while ((o = getopt(argc, argv, "n:s:o:i:x:f:")) != -1) {
        if (o == 'i')
            attesa = strtoul(optarg, NULL, 10);
        else if (o == 'f')
            periodo_fuoco = strtoul(optarg, NULL, 10);
        else if (o == 'x')
            for (char *p = strtok(optarg, ","); p && n_esc < 32; p = strtok(NULL, ","))
                esc[n_esc++] = strtoul(p, NULL, 10);
        else if (o == 'n')
            fine_a = strtoul(optarg, NULL, 10);
        else if (o == 'o')
            prefisso = optarg;
        else if (o == 's')
            for (char *p = strtok(optarg, ","); p && n_scatti < 32; p = strtok(NULL, ","))
                scatti[n_scatti++] = strtoul(p, NULL, 10);
    }
}

int pc_finito(void)
{
    return fotogramma >= fine_a;
}

int schermo_apri(void)
{
    return 0;
}

tela_t *schermo_retro(void)
{
    return &tela;
}

static void salva(unsigned long f)
{
    char nome[256];
    snprintf(nome, sizeof(nome), "%s-%lu.ppm", prefisso, f);
    FILE *out = fopen(nome, "wb");
    if (!out)
        return;
    fprintf(out, "P6\n%d %d\n255\n", SCHERMO_L, SCHERMO_A);
    for (int i = 0; i < SCHERMO_L * SCHERMO_A; i++) {
        uint16_t c = buffer[i];
        unsigned char rgb[3] = { (unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2),
                                 (unsigned char)((c & 31) << 3) };
        fwrite(rgb, 1, 3, out);
    }
    fclose(out);
}

void schermo_mostra(void)
{
    fotogramma++;
    for (int i = 0; i < n_scatti; i++)
        if (scatti[i] == fotogramma)
            salva(fotogramma);
}

void schermo_chiudi(void)
{
}

/* Il giocatore automatico: Invio per iniziare, poi tiene una freccia a
 * caso (o nessuna) per un tratto, preme Spazio e X a intervalli fissi;
 * ogni tanto la pausa, ed Esc nei fotogrammi chiesti. */
void tastiera_apri(void)
{
    srand(7);
}

void tastiera_leggi(tasti_t *t)
{
    static int verso = -1, durata;  /* -1 nessuna freccia, poi su, sinistra, giu', destra */
    memset(t, 0, sizeof(*t));
    for (int i = 0; i < n_esc; i++)
        if (esc[i] == fotogramma)
            t->esc = 1;
    if (fotogramma < attesa)
        return;
    if (fotogramma % 40 == 20)
        t->invio = 1;               /* inizia (e salta la fine partita) */
    if (durata-- <= 0) {
        verso = rand() % 5 - 1;
        durata = 20 + rand() % 90;
        t->p_su = verso == 0;
        t->p_sinistra = verso == 1;
        t->p_giu = verso == 2;
        t->p_destra = verso == 3;
    }
    t->su = verso == 0;
    t->sinistra = verso == 1;
    t->giu = verso == 2;
    t->destra = verso == 3;
    t->tasto_w = t->su;
    t->tasto_s = t->giu;
    t->fuoco = periodo_fuoco && fotogramma % periodo_fuoco == 0;
    t->tasto_x = fotogramma % 11 == 0;
    if (fotogramma == 2500 || fotogramma == 2560)
        t->pausa = 1;
}

void tastiera_chiudi(void)
{
}
