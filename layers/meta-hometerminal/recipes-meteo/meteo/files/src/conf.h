/* Weather settings: place, theme and the data shown on screen. */

#ifndef CONF_H
#define CONF_H

#include <cstddef>

#define CONF_FILE "/etc/meteo.conf"

enum {
    DATO_ORE,
    DATO_GIORNI,
    DATO_UMIDITA,
    DATO_VENTO,
    DATO_PRESSIONE,
    DATO_PIOGGIA,
    DATO_UV,
    DATO_VISIBILITA,
    DATO_SOLE,
    DATO_ARIA,
    DATO_POLLINI,
    N_DATI
};
#define DATI_TUTTI ((1u << N_DATI) - 1)
#define DATI_PREDEFINITI (DATI_TUTTI & ~(1u << DATO_PIOGGIA))

struct conf_t {
    char citta[64];
    double latitudine, longitudine;
    char tema[24];
    unsigned dati;
};

const char *conf_nome_dato(int d);
const char *conf_titolo_dato(int d);

inline bool conf_ha(const conf_t *c, int d)
{
    return c->dati & (1u << d);
}

void conf_predefinita(conf_t *c);

int conf_leggi(conf_t *c, const char *file);

void conf_carica(conf_t *c, const char *file);

const char *conf_utente();

int conf_scrivi(const conf_t *c, const char *file);

int conf_scrivi_file(const char *file, const void *dati, size_t n);

#endif
