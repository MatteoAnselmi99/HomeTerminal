/*
 * giochi - lo schermo: due buffer RGB565 a 800x480 e lo scambio
 * sincronizzato con il display (DRM, page flip). Sul PC un buffer in
 * memoria (pc.c).
 */
#ifndef SCHERMO_H
#define SCHERMO_H

#include <stdint.h>

#define SCHERMO_L 800
#define SCHERMO_A 480

typedef struct {
    uint16_t *px;       /* primo pixel */
    int passo;          /* pixel per riga (>= SCHERMO_L) */
} tela_t;

/* 0 se il display e' pronto. */
int schermo_apri(void);

/* Il buffer su cui disegnare il prossimo fotogramma (quello non visibile). */
tela_t *schermo_retro(void);

/* Mostra il buffer disegnato e aspetta il refresh del display. */
void schermo_mostra(void);

/* Rimette il display com'era (la console). */
void schermo_chiudi(void);

#endif
