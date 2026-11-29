/* pannello: the shared base of the service windows. The windows have no
 * privileges: they only write /etc/servizi/*.conf, applica does the rest. */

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

enum { NORMALE, PRIMARIO, PERICOLO };

enum {
    T_NIENTE, T_SU, T_GIU, T_SINISTRA, T_DESTRA, T_INVIO, T_ESC, T_CANCELLA, T_TAB,
    T_TAB_INDIETRO, T_SPAZIO, T_SALVA,
};

const QFont &pfont(char peso, int px);

QString percorso(const char *assoluto);

QString indirizzo(const char *interfaccia);

QString byte_leggibili(double b);

class Conf {
public:
    explicit Conf(const char *nome);
    void ricarica();
    QString val(const char *chiave, const QString &predefinito = QString()) const;
    bool si(const char *chiave) const;
    void imposta(const char *chiave, const QString &valore);
    void imposta_si(const char *chiave, bool v) { imposta(chiave, v ? QStringLiteral("si") : QStringLiteral("no")); }
    QString salva();
    bool modificata() const { return righe_ != salvate_; }
    const QString &file() const { return file_; }

private:
    QString file_;
    QStringList righe_, salvate_;
};

struct Esito {
    QString esito;
    QString messaggio;
    qint64 quando = 0;
};
Esito leggi_esito(const char *nome);

class Pannello : public QRasterWindow {
public:
    explicit Pannello(const QString &titolo);

    virtual void disegna(QPainter &p, int w, int h) = 0;
    virtual bool tasto_libero(int tasto) { (void)tasto; return false; }
    void sorveglia(const QString &cartella);
    virtual void cambiato(const QString &file) { (void)file; }

    void pulsante(QPainter &p, const QString &id, const QRect &r, const QString &testo,
                  std::function<void()> fa, int stile = NORMALE, bool attivo = true);
    void casella(QPainter &p, const QString &id, const QRect &r, const QString &testo, bool valore,
                 std::function<void(bool)> cambia, bool attivo = true);
    void interruttore(QPainter &p, const QString &id, const QRect &r, const QString &testo,
                      bool valore, std::function<void(bool)> cambia);
    void campo(QPainter &p, const QString &id, const QRect &r, QString *testo,
               const QString &segnaposto, std::function<void()> invio = {}, int massimo = 64,
               const char *ammessi = nullptr, bool nascosto = false);
    void scheda(QPainter &p, const QString &id, const QRect &r, const QString &testo, bool scelta,
                std::function<void()> fa);
    void scelta(QPainter &p, const QString &id, const QRect &r, const QStringList &voci, int indice,
                std::function<void(int)> cambia);

    static void scrivi(QPainter &p, const QRect &r, const QString &s, const QFont &f, QRgb c,
                       int allinea = Qt::AlignLeft | Qt::AlignVCenter);
    static void testo_a_capo(QPainter &p, const QRect &r, const QString &s, const QFont &f, QRgb c);
    static void riquadro(QPainter &p, const QRectF &r, QRgb c, qreal raggio = 8, int opa = 255);
    static void bordo(QPainter &p, const QRect &r, QRgb c, qreal spessore = 1, qreal raggio = 8);
    void testata(QPainter &p, int w, const QString &titolo);
    void messaggio(const QString &s, QRgb c = C_GRIGIO);
    void messaggio_esito(const Esito &e);

    void aggiorna() { update(); }
    void chiudi();
    void chiedi_chiusura(bool modificata);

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
        std::function<void(int)> freccia;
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
    QVector<QPair<int, QString>> sorvegliate_;
};

int pannello_main(int argc, char **argv, const char *nome, std::function<Pannello *()> crea);

#endif
