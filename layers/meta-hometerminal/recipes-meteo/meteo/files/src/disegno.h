/* Drawing helpers shared by the three programs. */

#ifndef DISEGNO_H
#define DISEGNO_H

#include <QFont>
#include <QPainter>
#include <QRgb>
#include <QString>
#include <ctime>

#include "meteo.h"

#define UI_L 800
#define UI_A 480

struct Tema {
    const char *nome;
    QRgb testo;
    QRgb testo2;
    QRgb accento;
    QRgb pioggia;
    QRgb tinta;
    int tinta_opa;
    int lucido_opa;
    QRgb bordo;
    int bordo_opa;
    int ombra_opa;
};

enum Allinea { SINISTRA, CENTRO, DESTRA };

#define CERCHIO (-1)

void ui_inizia(const char *risorse, const char *font);

const QFont &ui_font(char peso, int px);

void ui_sfondo(QPainter &p, const Tema &t);

struct Alone {
    QRgb colore;
    int alone_px, bordo_px, luce_opa;
};

class Pannello {
public:
    Pannello(QPainter &p, const Tema &t, int x, int y, int w, int h, int raggio,
             const Alone *alone = nullptr);
    ~Pannello();
    Pannello(const Pannello &) = delete;
    Pannello &operator=(const Pannello &) = delete;

private:
    QPainter &p_;
};

void ui_testo(QPainter &p, const QString &s, const QFont &f, QRgb c, int x, int y,
              int w = 0, Allinea a = SINISTRA);
int ui_larghezza(const QFont &f, const QString &s);

void ui_immagine(QPainter &p, const QString &nome, int x, int y);

void ui_icona(QPainter &p, int codice, int giorno, int px, int x, int y);

void ui_rettangolo(QPainter &p, int x, int y, int w, int h, QRgb c, int opa, int raggio);

QString ui_gradi(double v);
QString ui_num(double v, int decimali, const char *unita);
QString ui_ora(time_t t);
QString ui_durata(double secondi);
QString ui_luna();

QString ui_orologio(char formato);

void ui_stato_imposta(const QString &s);
const QString &ui_stato();

time_t ui_adesso();
void ui_finto_adesso(time_t t);

void ui_grafico_ore(QPainter &p, const Tema &t, const meteo_t *m, int x, int y, int w, int h,
                    int n, int icone_ogni);

void ui_giorni_colonne(QPainter &p, const Tema &t, const meteo_t *m, int x, int y, int w,
                       int h, int n, int icona_px);

void ui_giorni_righe(QPainter &p, const Tema &t, const meteo_t *m, int x, int y, int w,
                     int h, int n);

void ui_bussola(QPainter &p, const Tema &t, const meteo_t *m, int cx, int cy, int r);

void ui_arco_sole(QPainter &p, const Tema &t, const meteo_t *m, int x, int y, int w, int h);

void ui_aria(QPainter &p, const Tema &t, const meteo_t *m, int x, int y, int w, int h,
             bool pollini = true);

void ui_dato(QPainter &p, const Tema &t, int x, int y, int w, const QString &nome,
             const QString &valore, const QString &nota);

#endif
