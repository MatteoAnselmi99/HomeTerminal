/*
 * meteo - pezzi comuni dell'interfaccia, disegnati con QPainter:
 * pannelli di vetro in stile Frutiger Aero, testi, icone e i blocchi che
 * i temi compongono. Comune a meteo e menu.
 *
 * Coordinate e misure sono quelle della versione LVGL (fino al
 * 2026-10-24): ogni funzione disegna subito, nell'ordine in cui la si
 * chiama. Dentro un Pannello le coordinate sono relative al pannello.
 */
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
    const char *nome;           /* "cielo": fondo sfondo-cielo.png, vetro-cielo.png */
    QRgb testo;                 /* testo principale */
    QRgb testo2;                /* testo secondario */
    QRgb accento;               /* numeri in evidenza, linee */
    QRgb pioggia;               /* barre e percentuali di pioggia */
    QRgb tinta;                 /* colore del vetro */
    int tinta_opa;
    int lucido_opa;             /* riflesso in alto sui pannelli */
    QRgb bordo;
    int bordo_opa;
    int ombra_opa;
};

enum Allinea { SINISTRA, CENTRO, DESTRA };

/* raggio di un Pannello rotondo (una bolla) */
#define CERCHIO (-1)

/* Cartelle di immagini e font; i tre Roboto si caricano qui. */
void ui_inizia(const char *risorse, const char *font);

/* Font Roboto: peso 'L' light, 'R' regular, 'M' medium; px = em. */
const QFont &ui_font(char peso, int px);

/* Fondo a tutto schermo del tema. */
void ui_sfondo(QPainter &p, const Tema &t);

/* Alone e bordo colorati attorno a un pannello, e una luce bianca sul
 * vetro (luce_opa, 0 = niente): la voce scelta di un menu. */
struct Alone {
    QRgb colore;
    int alone_px, bordo_px, luce_opa;
};

/* Pannello di vetro: si vede attraverso il fondo sfocato, con una tinta,
 * un riflesso in alto e un bordo chiaro, e sotto un'ombra. Si disegna
 * alla costruzione; finche' l'oggetto vive le coordinate sono relative
 * al pannello e il disegno resta dentro. */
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

/* Testo in x, y (in alto a sinistra della riga); con w > 0 e' largo w,
 * va a capo e si allinea dentro w. */
void ui_testo(QPainter &p, const QString &s, const QFont &f, QRgb c, int x, int y,
              int w = 0, Allinea a = SINISTRA);
int ui_larghezza(const QFont &f, const QString &s);

/* Immagine delle risorse: "<risorse>/<nome>.png". */
void ui_immagine(QPainter &p, const QString &nome, int x, int y);

/* Icona del tempo (px: 128, 64, 40, 24). */
void ui_icona(QPainter &p, int codice, int giorno, int px, int x, int y);

/* Rettangolo pieno, con raggio (CERCHIO per un cerchio). */
void ui_rettangolo(QPainter &p, int x, int y, int w, int h, QRgb c, int opa, int raggio);

/* Formattazione: "—" se il valore manca; decimali con la virgola. */
QString ui_gradi(double v);                             /* "16°" */
QString ui_num(double v, int decimali, const char *unita);
QString ui_ora(time_t t);                               /* "07:32" */
QString ui_durata(double secondi);                      /* "11 h 06 min" */
QString ui_luna();                                      /* "Gibbosa crescente · 78%" */

/* Orologio: 'O' ora "23:41", 'D' "Domenica 11 ottobre", 'd' "Dom 11 ott". */
QString ui_orologio(char formato);

/* Riga di stato (aggiornamento, errori), testo dal programma. */
void ui_stato_imposta(const QString &s);
const QString &ui_stato();

/* L'ora di adesso per orologio, sole e luna; sul PC si puo' fingere. */
time_t ui_adesso();
void ui_finto_adesso(time_t t);

/* --- blocchi ------------------------------------------------------- */

/* Prossime n ore: linea della temperatura, barre della probabilita' di
 * pioggia, ore sotto; con icone sopra le ore scritte se icone_ogni. */
void ui_grafico_ore(QPainter &p, const Tema &t, const meteo_t *m, int x, int y, int w, int h,
                    int n, int icone_ogni);

/* Prossimi n giorni in colonne (giorno, icona, max, min, pioggia). */
void ui_giorni_colonne(QPainter &p, const Tema &t, const meteo_t *m, int x, int y, int w,
                       int h, int n, int icona_px);

/* Prossimi n giorni in righe, con la barra minima-massima. */
void ui_giorni_righe(QPainter &p, const Tema &t, const meteo_t *m, int x, int y, int w,
                     int h, int n);

/* Rosa dei venti con la freccia verso dove soffia il vento. */
void ui_bussola(QPainter &p, const Tema &t, const meteo_t *m, int cx, int cy, int r);

/* Arco del sole fra alba e tramonto, con la posizione di adesso. */
void ui_arco_sole(QPainter &p, const Tema &t, const meteo_t *m, int x, int y, int w, int h);

/* Indice europeo della qualita' dell'aria con la scala a colori,
 * inquinanti e (con pollini) i pollini piu' alti. */
void ui_aria(QPainter &p, const Tema &t, const meteo_t *m, int x, int y, int w, int h,
             bool pollini = true);

/* Una coppia nome/valore (con nota opzionale sotto). */
void ui_dato(QPainter &p, const Tema &t, int x, int y, int w, const QString &nome,
             const QString &valore, const QString &nota);

#endif
