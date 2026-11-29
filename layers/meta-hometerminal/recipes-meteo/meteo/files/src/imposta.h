/*
 * meteo-imposta - le impostazioni della dashboard meteo, in una
 * finestra della scrivania (modalita' PC): la citta' (cercata per nome),
 * i dati da mettere sulla schermata (caselle), il tema; accanto
 * l'anteprima della dashboard, disegnata con lo stesso codice del
 * meteo. Salva ~/.config/meteo.conf, che il meteo legge quando
 * parte.
 *
 * Qui la logica e il disegno, senza finestra ne' rete: la finestra
 * Wayland e la rete sono in imposta-main.cpp, la prova sul PC (rete
 * finta, schermo in memoria) in imposta-pc.cpp.
 */
#ifndef IMPOSTA_H
#define IMPOSTA_H

#include <QByteArray>
#include <QImage>
#include <QPainter>
#include <QRect>
#include <QString>
#include <QVector>
#include <ctime>
#include <functional>

#include "conf.h"
#include "meteo.h"

/* i tasti speciali per tasto(); i caratteri arrivano come testo */
enum {
    TASTO_NESSUNO,
    TASTO_SU,
    TASTO_GIU,
    TASTO_SINISTRA,
    TASTO_DESTRA,
    TASTO_INVIO,
    TASTO_ESC,
    TASTO_CANCELLA,         /* Backspace */
    TASTO_TAB,
    TASTO_TAB_INDIETRO,     /* Maiusc+Tab */
    TASTO_SPAZIO,
    TASTO_SALVA,            /* Ctrl+S */
};

/* cio' che si sceglie con Tab, in quest'ordine */
enum {
    E_CAMPO,                /* la casella del nome da cercare */
    E_CERCA,
    E_DATO,                 /* E_DATO + DATO_*: le caselle dei dati */
    E_TEMA_PREC = E_DATO + N_DATI,
    E_TEMA_SUCC,
    E_SALVA,
    E_CHIUDI,
    N_ELEMENTI
};

class Imposta {
public:
    /* file: dove salvare (conf_utente(); sul PC uno di prova) */
    explicit Imposta(const char *file);

    /* l'anteprima dalla cache del meteo, o se non c'e' (o e' di un
     * altro luogo) la chiede a scarica */
    void inizia();

    void disegna(QPainter &p, int w, int h);
    void tasto(int tasto, const QString &testo);

    /* verso la finestra */
    std::function<void()> ridisegna;
    std::function<void()> chiudi;
    /* verso la rete: cerca un luogo per nome; scarica le previsioni di
     * un punto (per l'anteprima). Le risposte tornano qui sotto. */
    std::function<void(const QString &nome)> cerca;
    std::function<void(double lat, double lon)> scarica;
    void luoghi(const QByteArray &json);
    void ricerca_fallita(const QString &perche);
    void previsioni(const QByteArray &prev, const QByteArray &aria);
    void previsioni_fallite();

    bool salva();
    bool modificata() const;
    /* per la prova sul PC */
    const conf_t &configurazione() const { return conf_; }
    const QString &stato() const { return stato_; }
    /* il fuoco su un elemento (come con Tab) e Spazio; sulla casella
     * del nome solo il fuoco */
    void premi(int e);

private:
    struct Luogo {
        QString nome, dove;
        double lat, lon;
    };
    enum { DATI_NESSUNO, DATI_CACHE, DATI_SCARICO, DATI_NUOVI, DATI_FALLITI };

    void disponi(int w, int h);
    void attiva(int e);
    void sposta(int verso);
    void avvia_ricerca();
    void scegli(int i);
    void cambia_tema(int verso);
    void esci();
    void aggiorna_cache();
    void messaggio(const QString &s, QRgb c);
    void anteprima(QPainter &p);
    void aggiorna()
    {
        if (ridisegna)
            ridisegna();
    }

    QByteArray file_;
    conf_t conf_, salvata_;
    int tema_ = 0;
    QString campo_, dove_, cercato_;
    int fuoco_ = E_CAMPO;
    QVector<Luogo> elenco_;
    bool tendina_ = false;
    int scelto_ = 0;
    bool avviso_ = false;               /* "non salvate": Esc di nuovo esce */

    meteo_t dati_ = {};
    int stato_dati_ = DATI_NESSUNO;
    QByteArray prev_, aria_;            /* le previsioni scaricate qui */

    QString stato_;
    QRgb colore_stato_;

    QImage anteprima_;
    bool anteprima_vecchia_ = true;

    QRect r_[N_ELEMENTI], r_anteprima_, r_luoghi_[6];
    int w_ = 0, h_ = 0;
};

#endif
