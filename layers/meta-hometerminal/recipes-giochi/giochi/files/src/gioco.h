/* The interface every game implements: name, start, step, draw, keys. */

#ifndef GIOCO_H
#define GIOCO_H

#include "schermo.h"
#include "tastiera.h"

typedef struct {
    const char *nome;
    const char *id;
    const char *riga;
    void (*entra)(void);
    void (*passo)(const tasti_t *t);
    void (*disegna)(tela_t *t);
    void (*esci)(void);
    int (*record)(void);
    void (*icona)(tela_t *t, int x, int y);
    const char *nome_record;
} gioco_t;

extern const gioco_t gioco_invaders, gioco_tetris, gioco_pacman, gioco_pong;

const char *esc_porta_a(void);

#endif
