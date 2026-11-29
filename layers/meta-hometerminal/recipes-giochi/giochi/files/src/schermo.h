/* The display: DRM double buffer in RGB565. */

#ifndef SCHERMO_H
#define SCHERMO_H

#include <stdint.h>

#define SCHERMO_L 800
#define SCHERMO_A 480

typedef struct {
    uint16_t *px;
    int passo;
} tela_t;

int schermo_apri(void);

tela_t *schermo_retro(void);

void schermo_mostra(void);

void schermo_chiudi(void);

#endif
