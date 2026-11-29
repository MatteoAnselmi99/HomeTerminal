/*
 * giochi - grafica in pixel art: sprite definiti come righe di
 * '#' e '.', un font 5x7, e il disegno sia su un "campo" logico (un byte
 * per pixel, acceso/spento) sia direttamente sullo schermo RGB565.
 */
#ifndef GRAFICA_H
#define GRAFICA_H

#include <stdint.h>

#include "schermo.h"

#define SPRITE_MAX_L 24
#define SPRITE_MAX_A 16

typedef struct {
    int l, a;
    uint8_t p[SPRITE_MAX_A][SPRITE_MAX_L];
} sprite_t;

/* righe: a stringhe di '#' (acceso) e altro (spento), tutte lunghe uguali */
void sprite_carica(sprite_t *s, const char *const *righe, int a);

/* Campo logico l x a, un byte per pixel (0 spento). Tutto e' ritagliato
 * ai bordi. */
typedef struct {
    uint8_t *p;
    int l, a;
} campo_t;

void campo_sprite(campo_t *c, const sprite_t *s, int x, int y);
void campo_rett(campo_t *c, int x, int y, int w, int h);
/* testo 5x7, scala intera; ogni carattere occupa 6*scala pixel */
void campo_testo(campo_t *c, int x, int y, int scala, const char *t);
void campo_testo_centrato(campo_t *c, int y, int scala, const char *t);
int testo_largo(const char *t, int scala);

uint16_t rgb(int r, int g, int b);
void tela_rett(tela_t *t, int x, int y, int w, int h, uint16_t c);
/* sfumatura verticale fra due colori */
void tela_sfumatura(tela_t *t, int x, int y, int w, int h, int r0, int g0, int b0,
                    int r1, int g1, int b1);
void tela_testo(tela_t *t, int x, int y, int scala, uint16_t c, const char *s);
void tela_sprite(tela_t *t, const sprite_t *s, int x, int y, int scala, uint16_t c);

#endif
