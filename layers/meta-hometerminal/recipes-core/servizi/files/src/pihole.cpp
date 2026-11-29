/*
 * custom-pihole - Pi-hole dalla scrivania: acceso o spento, il blocco
 * della pubblicita' sospeso per qualche minuto o riattivato, le
 * statistiche di oggi, l'aggiornamento delle liste, il DNS a cui Pi-hole
 * chiede e la password del suo pannello web.
 *
 *   acceso, DNS, password   /etc/servizi/pihole.conf: lo script
 *                           applica (root) configura pihole-FTL e lo
 *                           accende o spegne; l'esito con inotify
 *   blocco, statistiche,    l'API di Pi-hole (http://127.0.0.1/api), con
 *   liste                   QtNetwork; con la password, prima /api/auth e
 *                           poi la sessione nell'intestazione X-FTL-SID
 *
 * Con la finestra aperta e Pi-hole acceso le statistiche si rileggono
 * ogni 10 secondi; a Pi-hole spento niente richieste.
 */
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QTimer>
#include <ctime>

#include "pannello.h"

#define T(s) QStringLiteral(s)

struct Dns {
    const char *nome, *server;
};
static const Dns DNS[] = {
    { "Cloudflare (1.1.1.1)", "1.1.1.1 1.0.0.1" },
    { "Quad9 (9.9.9.9)", "9.9.9.9 149.112.112.112" },
    { "Google (8.8.8.8)", "8.8.8.8 8.8.4.4" },
};
static const int N_DNS = sizeof(DNS) / sizeof(DNS[0]);

/* il router di casa, dalla configurazione di eth0 */
static QString router()
{
    QFile f(percorso("/etc/systemd/network/10-lan.network"));
    if (f.open(QIODevice::ReadOnly))
        for (const QString &r : QString::fromUtf8(f.readAll()).split(QLatin1Char('\n')))
            if (r.trimmed().startsWith(T("Gateway")))
                return r.section(QLatin1Char('='), 1).trimmed();
    return T("192.168.1.1");
}

static QString numero(qint64 n)
{
    QString s = QString::number(n);
    for (int i = s.size() - 3; i > 0; i -= 3)
        s.insert(i, QLatin1Char('.'));
    return s;
}

class Pihole : public Pannello {
public:
    Pihole() : Pannello(T("Pi-hole"))
    {
        const QByteArray b = qgetenv("HOMETERMINAL_PIHOLE_API");
        base_ = b.isEmpty() ? T("http://127.0.0.1") : QString::fromLatin1(b);
        carica();
        sorveglia(percorso("/run/servizi"));
        messaggio_esito(leggi_esito("pihole"));
        timer_.setInterval(10000);
        QObject::connect(&timer_, &QTimer::timeout, [this] { aggiorna(); });
        if (conf_.si("acceso")) {
            aggiorna();
            timer_.start();
        }
    }

    void disegna(QPainter &p, int w, int h) override
    {
        testata(p, w, T("Pi-hole"));
        const QString ip = indirizzo("eth0");
        interruttore(p, T("acceso"), QRect(16, 58, 330, 36), acceso_ ? T("Pi-hole acceso") : T("Pi-hole spento"),
                     acceso_, [this](bool v) {
                         acceso_ = v;
                         salva();
                     });
        scrivi(p, QRect(360, 58, w - 376, 36), T("Pannello web: http://%1/admin").arg(ip), pfont('R', 14),
               C_GRIGIO, Qt::AlignRight | Qt::AlignVCenter);

        /* il blocco */
        int y = 106;
        riquadro(p, QRect(16, y, w - 32, 58), C_PANNELLO, 8);
        QString stato;
        QRgb c = C_GRIGIO;
        if (!conf_.si("acceso")) {
            stato = T("Spento: la rete usa il suo DNS di sempre");
        } else if (!raggiungibile_) {
            stato = T("pihole-FTL non risponde (in avvio?)");
            c = C_ARANCIO;
        } else if (blocco_ == QLatin1String("enabled")) {
            stato = T("Blocco attivo");
            c = C_VERDE;
        } else if (blocco_ == QLatin1String("disabled")) {
            stato = fine_pausa_ > 0 ? T("Blocco sospeso, riprende %1").arg(ora(fine_pausa_)) : T("Blocco sospeso");
            c = C_ARANCIO;
        } else {
            stato = T("Blocco: %1").arg(blocco_);
            c = C_ROSSO;
        }
        const bool ok = conf_.si("acceso") && raggiungibile_;
        int x = w - 30 - (136 + 76 + 76 + 92 + 3 * 8);
        scrivi(p, QRect(30, y, x - 44, 58), stato, pfont('M', 16), c);
        pulsante(p, T("pausa5"), QRect(x, y + 11, 136, 36), T("Sospendi 5 min"), [this] { blocca(false, 300); },
                 NORMALE, ok);
        x += 136 + 8;
        pulsante(p, T("pausa30"), QRect(x, y + 11, 76, 36), T("30 min"), [this] { blocca(false, 1800); }, NORMALE, ok);
        x += 76 + 8;
        pulsante(p, T("pausa60"), QRect(x, y + 11, 76, 36), T("1 ora"), [this] { blocca(false, 3600); }, NORMALE, ok);
        x += 76 + 8;
        pulsante(p, T("riattiva"), QRect(x, y + 11, 92, 36), T("Riattiva"), [this] { blocca(true, 0); }, PRIMARIO,
                 ok && blocco_ != QLatin1String("enabled"));

        /* le statistiche */
        y += 70;
        const QString voci[4][2] = {
            { T("Richieste oggi"), raggiungibile_ ? numero(totale_) : T("—") },
            { T("Bloccate"), raggiungibile_ ? T("%1 (%2%)").arg(numero(bloccate_), percento()) : T("—") },
            { T("Domini nelle liste"), raggiungibile_ ? numero(domini_) : T("—") },
            { T("Dispositivi"), raggiungibile_ ? QString::number(dispositivi_) : T("—") },
        };
        const int cw = (w - 32 - 3 * 10) / 4;
        for (int i = 0; i < 4; i++) {
            const QRect r(16 + i * (cw + 10), y, cw, 62);
            riquadro(p, r, C_PANNELLO, 8);
            scrivi(p, QRect(r.x() + 12, r.y() + 8, r.width() - 24, 18), voci[i][0], pfont('R', 13), C_GRIGIO);
            scrivi(p, QRect(r.x() + 12, r.y() + 28, r.width() - 24, 26), voci[i][1], pfont('M', 18), C_BIANCO);
        }
        y += 72;
        scrivi(p, QRect(16, y, w - 200, 32),
               aggiornate_ > 0 ? T("Liste aggiornate %1 (ogni domenica da sole)").arg(ora(aggiornate_))
                               : T("Liste: ancora da scaricare"),
               pfont('R', 13), C_GRIGIO);
        pulsante(p, T("liste"), QRect(w - 186, y, 170, 32), lavoro_liste_ ? T("Aggiorno...") : T("Aggiorna le liste"),
                 [this] { aggiorna_liste(); }, NORMALE, ok && !lavoro_liste_);

        /* le impostazioni */
        y += 44;
        scrivi(p, QRect(16, y, 330, 20), T("DNS a cui chiede Pi-hole"), pfont('R', 14), C_GRIGIO);
        scrivi(p, QRect(370, y, w - 386, 20), T("Password del pannello web (vuota: senza)"), pfont('R', 14), C_GRIGIO);
        scelta(p, T("dns"), QRect(16, y + 22, 330, 36), voci_dns(), dns_, [this](int i) {
            const int n = voci_dns().size();
            dns_ = (i % n + n) % n;
        });
        campo(p, T("password"), QRect(370, y + 22, w - 386 - 44, 36), &password_, T("nessuna"), [this] { salva(); }, 64,
              nullptr, nascosta_);
        pulsante(p, T("mostra"), QRect(w - 56, y + 22, 40, 36), nascosta_ ? T("abc") : T("•••"),
                 [this] { nascosta_ = !nascosta_; });

        y += 68;
        testo_a_capo(p, QRect(16, y, w - 32, h - 56 - y),
                     T("Per usarlo in tutta la casa: nel router metti come DNS %1, oppure accendi il DHCP nel "
                       "Firewall. I dispositivi che hanno un DNS loro (o l'IPv6 del router) lo saltano.")
                         .arg(ip),
                     pfont('R', 13), C_GRIGIO);

        scrivi(p, QRect(16, h - 48, w - 280, 36), T("Tab: passa · Spazio: scegli · Ctrl+S: salva · Esc: esci"),
               pfont('R', 13), C_GRIGIO);
        pulsante(p, T("salva"), QRect(w - 246, h - 48, 110, 36), T("Salva"), [this] { salva(); },
                 modificata() ? PRIMARIO : NORMALE);
        pulsante(p, T("chiudi"), QRect(w - 126, h - 48, 110, 36), T("Chiudi"),
                 [this] { chiedi_chiusura(modificata()); });
    }

    bool tasto_libero(int k) override
    {
        if (k == T_SALVA) {
            salva();
            return true;
        }
        if (k == T_ESC) {
            chiedi_chiusura(modificata());
            return true;
        }
        return false;
    }

    void cambiato(const QString &file) override
    {
        if (!file.endsWith(T("/pihole.stato")))
            return;
        const Esito e = leggi_esito("pihole");
        messaggio_esito(e);
        /* acceso: FTL e' partito (o riparte con la password nuova) */
        conf_.ricarica();
        sid_.clear();
        if (conf_.si("acceso")) {
            aggiorna();
            timer_.start();
        } else {
            timer_.stop();
            raggiungibile_ = false;
        }
    }

private:
    QStringList voci_dns() const
    {
        QStringList v;
        for (const Dns &d : DNS)
            v << QString::fromUtf8(d.nome);
        v << T("Router di casa (%1)").arg(router());
        if (!altro_.isEmpty())
            v << T("Altro: ") + altro_;
        return v;
    }

    QString server_dns() const
    {
        if (dns_ < N_DNS)
            return QString::fromLatin1(DNS[dns_].server);
        if (dns_ == N_DNS)
            return router();
        return altro_;
    }

    QString percento() const
    {
        QString s = QString::number(percento_, 'f', 1);
        s.replace(QLatin1Char('.'), QLatin1Char(','));
        return s;
    }

    static QString ora(qint64 t)
    {
        char b[32];
        const time_t tt = (time_t)t, adesso = time(nullptr);
        struct tm a, o;
        localtime_r(&tt, &a);
        localtime_r(&adesso, &o);
        if (a.tm_yday == o.tm_yday && a.tm_year == o.tm_year)
            strftime(b, sizeof(b), "alle %H:%M", &a);
        else
            strftime(b, sizeof(b), "il %d/%m alle %H:%M", &a);
        return QString::fromLatin1(b);
    }

    void carica()
    {
        acceso_ = conf_.si("acceso");
        password_ = conf_.val("password");
        const QString up = conf_.val("upstream", T("1.1.1.1 1.0.0.1")).simplified();
        dns_ = -1;
        for (int i = 0; i < N_DNS; i++)
            if (up == QLatin1String(DNS[i].server))
                dns_ = i;
        if (dns_ < 0 && up == router())
            dns_ = N_DNS;
        if (dns_ < 0) {
            altro_ = up;
            dns_ = N_DNS + 1;
        }
    }

    bool modificata() const
    {
        return acceso_ != conf_.si("acceso") || password_ != conf_.val("password") ||
               server_dns() != conf_.val("upstream", T("1.1.1.1 1.0.0.1")).simplified();
    }

    void salva()
    {
        if (password_.contains(QLatin1Char('"')) || password_.contains(QLatin1Char('\\'))) {
            messaggio(T("La password non può contenere \" o \\"), C_ARANCIO);
            return;
        }
        conf_.imposta_si("acceso", acceso_);
        conf_.imposta("upstream", server_dns());
        conf_.imposta("password", password_);
        const QString e = conf_.salva();
        if (!e.isEmpty())
            messaggio(T("Non riesco a salvare %1: %2").arg(conf_.file(), e), C_ROSSO);
        else
            messaggio(acceso_ ? T("Salvato, applico (la prima volta scarico le liste: minuti)...") : T("Salvato, applico..."),
                      C_GRIGIO);
    }

    /* --- l'API ----------------------------------------------------- */

    QNetworkRequest richiesta(const QString &percorso_api) const
    {
        QNetworkRequest r(QUrl(base_ + percorso_api));
        r.setHeader(QNetworkRequest::ContentTypeHeader, QByteArrayLiteral("application/json"));
        r.setTransferTimeout(8000);
        if (!sid_.isEmpty())
            r.setRawHeader("X-FTL-SID", sid_.toLatin1());
        return r;
    }

    /* metodo GET o POST; con 401 e una password: login e di nuovo */
    void chiama(bool post, const QString &percorso_api, const QByteArray &corpo,
                std::function<void(int, const QJsonObject &)> fatto, bool di_nuovo = true)
    {
        QNetworkReply *r = post ? nam_.post(richiesta(percorso_api), corpo) : nam_.get(richiesta(percorso_api));
        QObject::connect(r, &QNetworkReply::finished, [this, r, post, percorso_api, corpo, fatto, di_nuovo] {
            r->deleteLater();
            const int http = r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const QJsonObject o = QJsonDocument::fromJson(r->readAll()).object();
            if (http == 401 && di_nuovo && !conf_.val("password").isEmpty()) {
                const QByteArray login =
                    QJsonDocument(QJsonObject{ { T("password"), conf_.val("password") } }).toJson(QJsonDocument::Compact);
                QNetworkReply *a = nam_.post(richiesta(T("/api/auth")), login);
                QObject::connect(a, &QNetworkReply::finished, [this, a, post, percorso_api, corpo, fatto] {
                    a->deleteLater();
                    sid_ = QJsonDocument::fromJson(a->readAll()).object().value(T("session")).toObject().value(T("sid")).toString();
                    chiama(post, percorso_api, corpo, fatto, false);
                });
                return;
            }
            /* http 0: Pi-hole non risponde */
            fatto(http, o);
        });
    }

    void aggiorna()
    {
        chiama(false, T("/api/dns/blocking"), {}, [this](int http, const QJsonObject &o) {
            raggiungibile_ = http == 200;
            if (raggiungibile_) {
                blocco_ = o.value(T("blocking")).toString();
                const QJsonValue t = o.value(T("timer"));
                fine_pausa_ = t.isDouble() ? (qint64)time(nullptr) + (qint64)t.toDouble() : 0;
            }
            update();
        });
        chiama(false, T("/api/stats/summary"), {}, [this](int http, const QJsonObject &o) {
            if (http != 200)
                return;
            const QJsonObject q = o.value(T("queries")).toObject(), c = o.value(T("clients")).toObject(),
                              g = o.value(T("gravity")).toObject();
            totale_ = (qint64)q.value(T("total")).toDouble();
            bloccate_ = (qint64)q.value(T("blocked")).toDouble();
            percento_ = q.value(T("percent_blocked")).toDouble();
            domini_ = (qint64)g.value(T("domains_being_blocked")).toDouble();
            aggiornate_ = (qint64)g.value(T("last_update")).toDouble();
            dispositivi_ = c.value(T("active")).toInt();
            update();
        });
    }

    void blocca(bool attivo, int secondi)
    {
        QJsonObject b{ { T("blocking"), attivo } };
        b.insert(T("timer"), secondi > 0 ? QJsonValue(secondi) : QJsonValue(QJsonValue::Null));
        chiama(true, T("/api/dns/blocking"), QJsonDocument(b).toJson(QJsonDocument::Compact),
               [this, attivo, secondi](int http, const QJsonObject &o) {
                   if (http != 200) {
                       messaggio(T("Pi-hole non ha accettato (HTTP %1)").arg(http), C_ROSSO);
                       return;
                   }
                   blocco_ = o.value(T("blocking")).toString();
                   fine_pausa_ = secondi > 0 ? (qint64)time(nullptr) + secondi : 0;
                   messaggio(attivo ? T("Blocco riattivato") : T("Blocco sospeso per %1 minuti").arg(secondi / 60),
                             C_VERDE);
               });
    }

    /* la risposta arriva a pezzi mentre gravity lavora: si mostra l'ultima riga */
    void aggiorna_liste()
    {
        lavoro_liste_ = true;
        messaggio(T("Aggiorno le liste (un paio di minuti)..."), C_GRIGIO);
        QNetworkRequest req = richiesta(T("/api/action/gravity"));
        req.setTransferTimeout(600000);
        QNetworkReply *r = nam_.post(req, QByteArray());
        QObject::connect(r, &QNetworkReply::readyRead, [this, r] {
            const QStringList righe = QString::fromUtf8(r->readAll()).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
            if (!righe.isEmpty()) {
                QString u = righe.last().section(QLatin1Char('\r'), -1);
                static const QRegularExpression colori(T("\x1b\\[[0-9;]*[A-Za-z]"));
                u.remove(colori);
                if (!u.trimmed().isEmpty())
                    messaggio(u.trimmed(), C_GRIGIO);
            }
        });
        QObject::connect(r, &QNetworkReply::finished, [this, r] {
            r->deleteLater();
            lavoro_liste_ = false;
            const int http = r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            messaggio(http == 200 ? T("Liste aggiornate") : T("Aggiornamento delle liste non riuscito (HTTP %1)").arg(http),
                      http == 200 ? C_VERDE : C_ROSSO);
            aggiorna();
        });
    }

    Conf conf_{ "pihole" };
    bool acceso_ = false, nascosta_ = true;
    QString password_, altro_, base_, sid_, blocco_;
    int dns_ = 0, dispositivi_ = 0;
    qint64 totale_ = 0, bloccate_ = 0, domini_ = 0, aggiornate_ = 0, fine_pausa_ = 0;
    double percento_ = 0;
    bool raggiungibile_ = false, lavoro_liste_ = false;
    QNetworkAccessManager nam_;
    QTimer timer_;
};

int main(int argc, char **argv)
{
    return pannello_main(argc, argv, "custom-pihole", [] { return new Pihole; });
}
