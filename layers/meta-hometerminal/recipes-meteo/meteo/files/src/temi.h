/*
 * meteo - i temi della dashboard: ognuno ha i suoi colori, il suo
 * fondo e la sua disposizione dei pannelli, che si adatta ai dati scelti
 * nella configurazione.
 */
#ifndef TEMI_H
#define TEMI_H

#include "conf.h"
#include "disegno.h"
#include "meteo.h"

struct tema_t {
    const char *nome;
    const char *descrizione;
    const Tema *stile;
    /* tutto lo schermo, 800x480: citta' e dati scelti da c */
    void (*disegna)(QPainter &p, const Tema &t, const meteo_t *m, const conf_t *c);
};

extern const tema_t temi[];
extern const int n_temi;

/* Indice del tema con quel nome, -1 se non esiste. */
int tema_cerca(const char *nome);

#endif
