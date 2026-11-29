/* Keyboard input for the games (evdev). */

#ifndef TASTIERA_H
#define TASTIERA_H

typedef struct {
    int sinistra, destra, su, giu;
    int p_sinistra, p_destra, p_su, p_giu;
    int fuoco;
    int invio, pausa, esc;
    int tasto_z, tasto_x;
    int tasto_w, tasto_s;
} tasti_t;

void tastiera_apri(void);
void tastiera_leggi(tasti_t *t);
void tastiera_chiudi(void);

#endif
