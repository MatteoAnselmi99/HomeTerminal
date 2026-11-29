/* Weather data and its cache. */

#ifndef METEO_H
#define METEO_H

#include <QByteArray>
#include <ctime>

#define METEO_ORE    24
#define METEO_GIORNI 7
#define METEO_POLLINI 6

#define METEO_ND (-9999.0)

struct meteo_ora_t {
    int ora;
    double temp;
    double prob;
    double prec;
    int codice;
    int giorno;
};

struct meteo_giorno_t {
    time_t data;
    int codice;
    double tmax, tmin;
    double perc_max, perc_min;
    double prec;
    double prec_ore;
    double prob;
    double vento_max, raffiche_max, vento_dir;
    double uv_max;
    double luce_s, sole_s;
    time_t alba, tramonto;
};

struct meteo_t {
    int valido;
    time_t ora_dati;

    double temp, percepita, umidita, rugiada;
    double pressione, pressione_suolo;
    double vento, vento_dir, raffiche;
    double nuvole, visibilita, uv;
    double precipitazione, pioggia, rovesci, neve;
    int codice, giorno;

    meteo_ora_t ore[METEO_ORE];
    int n_ore;
    meteo_giorno_t giorni[METEO_GIORNI];
    int n_giorni;

    int aria_valida;
    double aqi, pm10, pm25, ozono, no2, so2, co;
    double pollini[METEO_POLLINI];
};

int meteo_leggi(meteo_t *m, const QByteArray &previsioni, const QByteArray &aria);

int meteo_leggi_cache(meteo_t *m, double latitudine, double longitudine);
QString meteo_cartella_cache();

bool meteo_stesso_luogo(const QByteArray &previsioni, double latitudine, double longitudine);

const char *meteo_descrizione(int codice);
const char *meteo_icona(int codice, int giorno);
const char *meteo_direzione(double gradi);
const char *meteo_categoria_uv(double uv);
const char *meteo_categoria_aqi(double aqi);
int meteo_livello_aqi(double aqi);
const char *meteo_nome_polline(int i);
const char *meteo_giorno_settimana(time_t t, int breve);
const char *meteo_mese(time_t t);

void meteo_luna(time_t t, double *illuminazione, const char **nome);

#endif
