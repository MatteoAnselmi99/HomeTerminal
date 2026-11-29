/* Themes of the weather dashboard. */

#ifndef TEMI_H
#define TEMI_H

#include "conf.h"
#include "disegno.h"
#include "meteo.h"

struct tema_t {
    const char *nome;
    const char *descrizione;
    const Tema *stile;
    void (*disegna)(QPainter &p, const Tema &t, const meteo_t *m, const conf_t *c);
};

extern const tema_t temi[];
extern const int n_temi;

int tema_cerca(const char *nome);

#endif
