/*
 * meteo - configurazione comune a meteo, menu e impostazioni:
 * righe "chiave = valore", # commenti.
 *
 *   /etc/meteo.conf          quella della distro
 *   ~/.config/meteo.conf     quella dell'utente, scritta da
 *                                   meteo-imposta: vale sopra
 *                                   l'altra, chiave per chiave
 */
#ifndef CONF_H
#define CONF_H

#include <cstddef>

#define CONF_FILE "/etc/meteo.conf"

/* I dati che si possono mettere sulla schermata, oltre a citta', ora e
 * tempo di adesso (che ci sono sempre): un bit ciascuno in conf_t::dati,
 * nel file "dati = ore giorni ...". */
enum {
    DATO_ORE,           /* prossime ore: temperatura e pioggia */
    DATO_GIORNI,        /* prossimi giorni */
    DATO_UMIDITA,       /* umidita' e punto di rugiada */
    DATO_VENTO,         /* velocita', direzione, raffiche */
    DATO_PRESSIONE,
    DATO_PIOGGIA,       /* pioggia di oggi: millimetri e probabilita' */
    DATO_UV,
    DATO_VISIBILITA,    /* visibilita' e nuvole */
    DATO_SOLE,          /* alba, tramonto, luce, luna */
    DATO_ARIA,          /* qualita' dell'aria */
    DATO_POLLINI,
    N_DATI
};
#define DATI_TUTTI ((1u << N_DATI) - 1)
/* senza "dati" nel file: tutto tranne la pioggia di oggi, cioe' la
 * dashboard com'era prima che si potesse scegliere */
#define DATI_PREDEFINITI (DATI_TUTTI & ~(1u << DATO_PIOGGIA))

struct conf_t {
    char citta[64];
    double latitudine, longitudine;
    char tema[24];
    unsigned dati;
};

/* Il nome nel file ("visibilita") e quello per le persone
 * ("Visibilità e nuvole"). */
const char *conf_nome_dato(int d);
const char *conf_titolo_dato(int d);

inline bool conf_ha(const conf_t *c, int d)
{
    return c->dati & (1u << d);
}

/* Valori predefiniti: Roma, tema prato, DATI_PREDEFINITI. */
void conf_predefinita(conf_t *c);

/* Legge il file; le chiavi assenti restano come sono. 0 se il file
 * c'era, -1 altrimenti. I numeri sempre con il punto, qualunque sia la
 * lingua (Qt attiva quella del sistema, e in italiano atof("42.25")
 * darebbe 42). */
int conf_leggi(conf_t *c, const char *file);

/* La configurazione di meteo e menu: con file, solo quello (le prove sul
 * PC); senza, i valori predefiniti, /etc/meteo.conf e poi quella
 * dell'utente. */
void conf_carica(conf_t *c, const char *file);

/* ~/.config/meteo.conf ($XDG_CONFIG_HOME se c'e'). */
const char *conf_utente();

/* Scrive tutta la configurazione in file (di solito conf_utente()),
 * creando la cartella se manca. 0, o -errno. */
int conf_scrivi(const conf_t *c, const char *file);

/* Scrive n byte in file in modo che chi legge trovi il file vecchio o il
 * nuovo, mai mezzo: accanto, fsync, rename. 0, o -errno. */
int conf_scrivi_file(const char *file, const void *dati, size_t n);

#endif
