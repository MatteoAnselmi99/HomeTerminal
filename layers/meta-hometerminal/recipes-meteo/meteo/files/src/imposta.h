/* meteo-imposta: logic and drawing of the settings window. */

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

enum {
    TASTO_NESSUNO,
    TASTO_SU,
    TASTO_GIU,
    TASTO_SINISTRA,
    TASTO_DESTRA,
    TASTO_INVIO,
    TASTO_ESC,
    TASTO_CANCELLA,
    TASTO_TAB,
    TASTO_TAB_INDIETRO,
    TASTO_SPAZIO,
    TASTO_SALVA,
};

enum {
    E_CAMPO,
    E_CERCA,
    E_DATO,
    E_TEMA_PREC = E_DATO + N_DATI,
    E_TEMA_SUCC,
    E_SALVA,
    E_CHIUDI,
    N_ELEMENTI
};

class Imposta {
public:
    explicit Imposta(const char *file);

    void inizia();

    void disegna(QPainter &p, int w, int h);
    void tasto(int tasto, const QString &testo);

    std::function<void()> ridisegna;
    std::function<void()> chiudi;
    std::function<void(const QString &nome)> cerca;
    std::function<void(double lat, double lon)> scarica;
    void luoghi(const QByteArray &json);
    void ricerca_fallita(const QString &perche);
    void previsioni(const QByteArray &prev, const QByteArray &aria);
    void previsioni_fallite();

    bool salva();
    bool modificata() const;
    const conf_t &configurazione() const { return conf_; }
    const QString &stato() const { return stato_; }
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
    bool avviso_ = false;

    meteo_t dati_ = {};
    int stato_dati_ = DATI_NESSUNO;
    QByteArray prev_, aria_;

    QString stato_;
    QRgb colore_stato_;

    QImage anteprima_;
    bool anteprima_vecchia_ = true;

    QRect r_[N_ELEMENTI], r_anteprima_, r_luoghi_[6];
    int w_ = 0, h_ = 0;
};

#endif
