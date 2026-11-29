/*
 * giochi - la tastiera, letta dagli eventi del kernel (evdev): ogni
 * tastiera collegata, anche inserita dopo. Sul PC un giocatore automatico
 * (pc.c).
 */
#ifndef TASTIERA_H
#define TASTIERA_H

typedef struct {
    int sinistra, destra, su, giu;          /* frecce tenute premute */
    int p_sinistra, p_destra, p_su, p_giu;  /* frecce premute in questo fotogramma */
    int fuoco;              /* spazio premuto in questo fotogramma */
    int invio, pausa, esc;  /* premuti in questo fotogramma */
    int tasto_z, tasto_x;   /* Z e X premuti in questo fotogramma */
    int tasto_w, tasto_s;   /* W e S tenuti premuti (secondo giocatore) */
} tasti_t;

void tastiera_apri(void);
/* Legge gli eventi arrivati; le frecce "tenute" restano finche' si
 * tengono, il resto vale solo per il fotogramma in cui arriva. */
void tastiera_leggi(tasti_t *t);
void tastiera_chiudi(void);

#endif
