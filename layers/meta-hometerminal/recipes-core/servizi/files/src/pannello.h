/*
 * pannello - cio' che hanno in comune le finestre di servizi
 * (File server, Monitor, Pi-hole, Firewall) nella scrivania Weston: Qt6
 * con solo QtGui, una QRasterWindow disegnata con QPainter, solo
 * tastiera (la scrivania non ha il mouse), la configurazione in
 * /etc/servizi e l'esito che scrive lo script applica.
 *
 * I pezzi interattivi (pulsanti, caselle, campi...) si disegnano e si
 * registrano nello stesso momento, dentro disegna(): l'ordine in cui si
 * chiamano e' l'ordine di Tab. Un tasto trova il pezzo col fuoco
 * nell'ultimo disegno e chiama la sua funzione; poi si ridisegna.
 * Niente stato doppio: il valore di una casella e' quello dell'app.
 *
 * Prova sul PC (nessuna finestra, nessun sistema): con HOMETERMINAL_PROVA un
 * copione di tasti, uno screenshot per riga "foto" (prova()).
 */
#ifndef PANNELLO_H
#define PANNELLO_H

#include <QFont>
#include <QPainter>
#include <QPair>
#include <QRasterWindow>
#include <QString>
#include <QStringList>
#include <QVector>
#include <functional>

/* i colori della scrivania, come reti e meteo-imposta */
enum : QRgb {
    C_SFONDO = 0x0b2238,
    C_PANNELLO = 0x12324f,
    C_PANNELLO_SOPRA = 0x1b4466,
    C_SCELTA = 0x0096dc,
    C_SCELTA_SOPRA = 0x22aaee,
    C_BIANCO = 0xffffff,
    C_GRIGIO = 0x8fb0cc,
    C_SPENTO = 0x35546f,
    C_SEGNAPOSTO = 0x6a8aa8,
    C_VERDE = 0x5ce08c,
    C_ARANCIO = 0xffb454,
    C_ROSSO = 0xff7070,
};

/* stile di un pulsante */
enum { NORMALE, PRIMARIO, PERICOLO };

/* i tasti per tasto_libero() e per il copione */
enum {
    T_NIENTE, T_SU, T_GIU, T_SINISTRA, T_DESTRA, T_INVIO, T_ESC, T_CANCELLA, T_TAB,
    T_TAB_INDIETRO, T_SPAZIO, T_SALVA,
};

/* Roboto: 'R' regular, 'M' medium; px = em */
const QFont &pfont(char peso, int px);

/* un file o una cartella di sistema; per le prove si spostano tutti con
 * HOMETERMINAL_RADICE (come lo script applica) */
QString percorso(const char *assoluto);

/* l'indirizzo IPv4 di un'interfaccia ("" se non c'e'), da getifaddrs */
QString indirizzo(const char *interfaccia);

/* "1,4 GB" */
QString byte_leggibili(double b);

/* --- configurazione: /etc/servizi/<nome>.conf --------------- */

class Conf {
public:
    explicit Conf(const char *nome);
    void ricarica();
    QString val(const char *chiave, const QString &predefinito = QString()) const;
    bool si(const char *chiave) const;
    void imposta(const char *chiave, const QString &valore);
    void imposta_si(const char *chiave, bool v) { imposta(chiave, v ? QStringLiteral("si") : QStringLiteral("no")); }
    /* scrive il file (accanto, fsync, rename, modo 0664 per il gruppo
     * servizi): lo script applica parte da solo. "" se va, se no perche' */
    QString salva();
    bool modificata() const { return righe_ != salvate_; }
    const QString &file() const { return file_; }

private:
    QString file_;
    QStringList righe_, salvate_;
};

/* --- l'esito dello script applica: /run/servizi/<nome>.stato -- */

struct Esito {
    QString esito;          /* ok, lavoro, errore; "" se non c'e' ancora */
    QString messaggio;
    qint64 quando = 0;
};
Esito leggi_esito(const char *nome);

/* --- la finestra ---------------------------------------------------- */

class Pannello : public QRasterWindow {
public:
    explicit Pannello(const QString &titolo);

    /* da scrivere: tutta la finestra w x h, registrando i pezzi */
    virtual void disegna(QPainter &p, int w, int h) = 0;
    /* un tasto che nessun pezzo usa (Esc, Ctrl+S, frecce fuori dai
     * campi...): true se l'app l'ha usato */
    virtual bool tasto_libero(int tasto) { (void)tasto; return false; }
    /* una cartella di /run da sorvegliare: cambiato e' chiamato quando un
     * file dentro cambia (lo stato di applica, lo stato del monitor) */
    void sorveglia(const QString &cartella);
    virtual void cambiato(const QString &file) { (void)file; }

    /* i pezzi: id stabile (Tab, copione), rettangolo, cosa fare */
    void pulsante(QPainter &p, const QString &id, const QRect &r, const QString &testo,
                  std::function<void()> fa, int stile = NORMALE, bool attivo = true);
    void casella(QPainter &p, const QString &id, const QRect &r, const QString &testo, bool valore,
                 std::function<void(bool)> cambia, bool attivo = true);
    void interruttore(QPainter &p, const QString &id, const QRect &r, const QString &testo,
                      bool valore, std::function<void(bool)> cambia);
    /* testo: una variabile dell'app (vive quanto la finestra); ammessi:
     * i soli caratteri accettati (nullptr = tutti gli stampabili);
     * nascosto: pallini al posto delle lettere (password) */
    void campo(QPainter &p, const QString &id, const QRect &r, QString *testo,
               const QString &segnaposto, std::function<void()> invio = {}, int massimo = 64,
               const char *ammessi = nullptr, bool nascosto = false);
    void scheda(QPainter &p, const QString &id, const QRect &r, const QString &testo, bool scelta,
                std::function<void()> fa);
    /* "<  voce  >": frecce a sinistra e destra */
    void scelta(QPainter &p, const QString &id, const QRect &r, const QStringList &voci, int indice,
                std::function<void(int)> cambia);

    /* disegno senza interazione */
    static void scrivi(QPainter &p, const QRect &r, const QString &s, const QFont &f, QRgb c,
                       int allinea = Qt::AlignLeft | Qt::AlignVCenter);
    static void testo_a_capo(QPainter &p, const QRect &r, const QString &s, const QFont &f, QRgb c);
    static void riquadro(QPainter &p, const QRectF &r, QRgb c, qreal raggio = 8, int opa = 255);
    static void bordo(QPainter &p, const QRect &r, QRgb c, qreal spessore = 1, qreal raggio = 8);
    /* il titolo in alto a sinistra, il messaggio a destra */
    void testata(QPainter &p, int w, const QString &titolo);
    void messaggio(const QString &s, QRgb c = C_GRIGIO);
    /* il messaggio dall'esito di applica */
    void messaggio_esito(const Esito &e);

    void aggiorna() { update(); }
    void chiudi();
    /* per Esc e "Chiudi": con modifiche non salvate prima avvisa */
    void chiedi_chiusura(bool modificata);

    /* --- la prova sul PC: il copione (righe "premi id": il fuoco sul pezzo
     * e Spazio, Destra su una scelta, niente su un campo; "scrivi testo",
     * "tasto Invio|Esc|Tab|Spazio|Cancella|Su|Giu|Sinistra|Destra|CtrlS",
     * "foto nome", "attendi ms", "contiene file testo", "manca file testo",
     * "esito nome ok|lavoro|errore messaggio"); exit con il numero di righe
     * "contiene"/"manca" fallite */
    int prova(const QString &copione, const QString &cartella);

protected:
    void paintEvent(QPaintEvent *) override;
    void keyPressEvent(QKeyEvent *e) override;

private:
    enum { P_PULSANTE, P_CASELLA, P_CAMPO, P_SCELTA };
    struct Pezzo {
        QString id;
        QRect r;
        int tipo;
        std::function<void()> fa;
        std::function<void(int)> freccia;   /* scelta: -1 / +1 */
        QString *testo = nullptr;
        int massimo = 0;
        const char *ammessi = nullptr;
        std::function<void()> invio;
    };
    void disegna_tutto(QPainter &p, int w, int h);
    void tasto(int k, const QString &testo);
    void premi(const QString &id);
    const Pezzo *trova(const QString &id) const;
    void sposta_fuoco(int verso);
    void foto(const QString &file);

    QString titolo_;
    QVector<Pezzo> pezzi_;
    QString fuoco_;
    QString messaggio_;
    QRgb colore_messaggio_ = C_GRIGIO;
    bool avviso_chiusura_ = false;
    int inotify_ = -1;
    QVector<QPair<int, QString>> sorvegliate_;     /* descrittore di inotify, cartella */
};

/* L'inizio di ogni programma: piattaforma (Wayland, o "offscreen" per
 * la prova), segnali, font; poi crea la finestra e la mostra, o esegue
 * il copione di HOMETERMINAL_PROVA (salvando le foto in HOMETERMINAL_PROVA_FOTO). */
int pannello_main(int argc, char **argv, const char *nome, std::function<Pannello *()> crea);

#endif
