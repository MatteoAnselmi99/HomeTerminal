/*
 * meteo - dati meteorologici: cosa si legge da Open-Meteo e le
 * funzioni per descriverlo. Comune a meteo e menu.
 */
#ifndef METEO_H
#define METEO_H

#include <QByteArray>
#include <ctime>

#define METEO_ORE    24     /* previsione oraria: le prossime 24 ore */
#define METEO_GIORNI 7      /* previsione giornaliera: 7 giorni */
#define METEO_POLLINI 6

/* Valore assente (la API puo' restituire null, o la qualita' dell'aria
 * puo' mancare del tutto). */
#define METEO_ND (-9999.0)

struct meteo_ora_t {
    int ora;                /* 0..23 */
    double temp;            /* gradi C */
    double prob;            /* probabilita' di precipitazione, % */
    double prec;            /* precipitazione, mm */
    int codice;             /* codice WMO del tempo */
    int giorno;             /* 1 di giorno, 0 di notte */
};

struct meteo_giorno_t {
    time_t data;            /* mezzanotte locale del giorno */
    int codice;
    double tmax, tmin;
    double perc_max, perc_min;
    double prec;            /* mm */
    double prec_ore;        /* ore con precipitazioni */
    double prob;            /* % massima */
    double vento_max, raffiche_max, vento_dir;
    double uv_max;
    double luce_s, sole_s;  /* durata del giorno e soleggiamento, secondi */
    time_t alba, tramonto;
};

struct meteo_t {
    int valido;             /* 1 se ci sono le previsioni */
    time_t ora_dati;        /* a che ora si riferiscono i dati attuali */

    /* adesso */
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

    /* qualita' dell'aria (Open-Meteo Air Quality, servizio separato) */
    int aria_valida;
    double aqi, pm10, pm25, ozono, no2, so2, co;
    double pollini[METEO_POLLINI];  /* granuli/m3, METEO_ND se assenti */
};

/* Riempie m dalle due risposte JSON (aria puo' essere vuota).
 * 0 se le previsioni sono valide, -1 altrimenti (m resta non valido). */
int meteo_leggi(meteo_t *m, const QByteArray &previsioni, const QByteArray &aria);

/* Le ultime risposte salvate da meteo (~/.cache/meteo):
 * il menu le usa per l'anteprima. Solo se sono di quel luogo (vedi
 * meteo_stesso_luogo), altrimenti -1. */
int meteo_leggi_cache(meteo_t *m, double latitudine, double longitudine);
QString meteo_cartella_cache();

/* Le previsioni sono di quel punto? Open-Meteo risponde con il punto
 * della sua griglia piu' vicino (qualche chilometro): basta un decimo di
 * grado. Dopo un cambio di citta' la cache e' dell'altra. */
bool meteo_stesso_luogo(const QByteArray &previsioni, double latitudine, double longitudine);

/* Descrizioni in italiano. */
const char *meteo_descrizione(int codice);
const char *meteo_icona(int codice, int giorno);   /* "sole", "pioggia"... */
const char *meteo_direzione(double gradi);          /* "NE", "SO"... */
const char *meteo_categoria_uv(double uv);
const char *meteo_categoria_aqi(double aqi);
int meteo_livello_aqi(double aqi);                  /* 0..5 */
const char *meteo_nome_polline(int i);
const char *meteo_giorno_settimana(time_t t, int breve);
const char *meteo_mese(time_t t);

/* Fase lunare calcolata (non viene dalla API). */
void meteo_luna(time_t t, double *illuminazione, const char **nome);

#endif
