/* Drawing primitives on the RGB565 frame shared by all games. */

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

void sprite_carica(sprite_t *s, const char *const *righe, int a);

typedef struct {
    uint8_t *p;
    int l, a;
} campo_t;

void campo_sprite(campo_t *c, const sprite_t *s, int x, int y);
void campo_rett(campo_t *c, int x, int y, int w, int h);
void campo_testo(campo_t *c, int x, int y, int scala, const char *t);
void campo_testo_centrato(campo_t *c, int y, int scala, const char *t);
int testo_largo(const char *t, int scala);

uint16_t rgb(int r, int g, int b);
void tela_rett(tela_t *t, int x, int y, int w, int h, uint16_t c);
void tela_sfumatura(tela_t *t, int x, int y, int w, int h, int r0, int g0, int b0,
                    int r1, int g1, int b1);
void tela_testo(tela_t *t, int x, int y, int scala, uint16_t c, const char *s);
void tela_sprite(tela_t *t, const sprite_t *s, int x, int y, int scala, uint16_t c);

#endif
