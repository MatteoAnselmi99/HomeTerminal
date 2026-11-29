/*
 * monitor - il monitor della rete di casa, dalla scrivania:
 *
 *   Dispositivi    chi c'e' sulla rete (dall'archivio di monitord):
 *                  nome, produttore, indirizzo, MAC, quando e' stato
 *                  visto, i nuovi in evidenza
 *   Traffico       eth0 e WiFi della scheda: adesso (da /proc/net/dev,
 *                  ogni secondo finche' la scheda e' aperta), oggi, questo
 *                  mese e gli ultimi 30 giorni (dal database di vnStat)
 *   Impostazioni   monitor acceso o spento, interfaccia, ogni quanto
 *
 * Le impostazioni vanno in /etc/servizi/monitor.conf (lo script
 * applica accende, spegne o riavvia monitord); l'archivio e lo
 * stato del demone si guardano con inotify. "Scansiona adesso" e
 * "Segna come visti" sono richieste al demone (/run/monitor).
 */
#include <QFile>
#include <QFontMetrics>
#include <QTimer>
#include <algorithm>
#include <ctime>
#include <sqlite3.h>

#include "dispositivi.h"
#include "pannello.h"

#define T(s) QStringLiteral(s)

static const char *const INTERFACCE[] = { "eth0", "wlan0" };
static const int INTERVALLI[] = { 1, 5, 15, 60 };

struct Traffico {
    quint64 rx = 0, tx = 0;             /* contatori di adesso */
    double vrx = 0, vtx = 0;            /* byte al secondo */
    quint64 oggi_rx = 0, oggi_tx = 0, mese_rx = 0, mese_tx = 0;
    QVector<QPair<QString, quint64>> giorni;     /* data, rx + tx; dal piu' vecchio */
    bool storia = false;                /* vnStat conosce l'interfaccia */
};

class Monitor : public Pannello {
public:
    Monitor() : Pannello(T("Monitor di rete"))
    {
        carica();
        disp_ = leggi_dispositivi();
        stato_ = leggi_stato_monitor();
        sorveglia(percorso("/run/servizi"));
        sorveglia(percorso("/run/monitor"));
        sorveglia(percorso("/var/lib/monitor"));
        messaggio_esito(leggi_esito("monitor"));
        timer_.setInterval(1000);
        QObject::connect(&timer_, &QTimer::timeout, [this] {
            contatori();
            if (++giri_ % 60 == 0)
                storia();
            update();
        });
    }

    void disegna(QPainter &p, int w, int h) override
    {
        testata(p, w, T("Monitor di rete"));
        static const char *const nomi[] = { "Dispositivi", "Traffico", "Impostazioni" };
        for (int i = 0; i < 3; i++)
            scheda(p, T("scheda-%1").arg(i), QRect(16 + i * 150, 52, 140, 36), QString::fromUtf8(nomi[i]),
                   scheda_ == i, [this, i] { apri_scheda(i); });
        p.fillRect(16, 88, w - 32, 1, QColor::fromRgb(C_SPENTO));
        if (scheda_ == 0)
            dispositivi(p, w, h);
        else if (scheda_ == 1)
            traffico(p, w, h);
        else
            impostazioni(p, w, h);
        scrivi(p, QRect(16, h - 48, w - 300, 36),
               scheda_ == 0 ? T("Tab: passa · frecce: scorre · Esc: esci")
                            : T("Tab: passa · Spazio: scegli · Ctrl+S: salva · Esc: esci"),
               pfont('R', 13), C_GRIGIO);
        if (scheda_ == 2)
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
        if (scheda_ == 0 && (k == T_SU || k == T_GIU)) {
            scorri(k == T_GIU ? 1 : -1);
            return true;
        }
        return false;
    }

    void cambiato(const QString &file) override
    {
        if (file.endsWith(T("/monitor.stato")))
            messaggio_esito(leggi_esito("monitor"));
        else if (file.endsWith(T("/dispositivi")))
            disp_ = leggi_dispositivi();
        else if (file.endsWith(T("/stato")))
            stato_ = leggi_stato_monitor();
    }

private:
    /* --- dispositivi ---------------------------------------------- */

    void dispositivi(QPainter &p, int w, int h)
    {
        int nuovi = 0;
        for (const Dispositivo &d : disp_)
            nuovi += d.nuovo;
        QString riga;
        QRgb c = C_GRIGIO;
        if (!acceso_salvato()) {
            riga = T("Il monitor è spento: si accende da Impostazioni");
            c = C_ARANCIO;
        } else if (!stato_.errore.isEmpty()) {
            riga = T("Errore nella scansione: ") + stato_.errore;
            c = C_ROSSO;
        } else if (!stato_.scansione) {
            riga = T("Prima scansione in corso...");
        } else {
            riga = T("%1 presenti su %2 visti · ultima scansione %3 · %4 %5")
                       .arg(stato_.presenti)
                       .arg(disp_.size())
                       .arg(quando(stato_.scansione), stato_.interfaccia, stato_.rete);
        }
        scrivi(p, QRect(16, 98, w - 340, 30), riga, pfont('R', 14), c);
        pulsante(p, T("visti"), QRect(w - 316, 96, 150, 32), T("Segna come visti"), [this] {
            const QString e = richiesta_monitor("visti");
            messaggio(e.isEmpty() ? T("Segnati come visti") : T("Richiesta non riuscita: ") + e,
                      e.isEmpty() ? C_GRIGIO : C_ROSSO);
        }, NORMALE, nuovi > 0 && acceso_salvato());
        pulsante(p, T("scansiona"), QRect(w - 156, 96, 140, 32), T("Scansiona adesso"), [this] {
            const QString e = richiesta_monitor("scansiona");
            messaggio(e.isEmpty() ? T("Scansione chiesta: qualche secondo...") : T("Richiesta non riuscita: ") + e,
                      e.isEmpty() ? C_GRIGIO : C_ROSSO);
        }, NORMALE, acceso_salvato());

        /* la tabella */
        const int x_nome = 40, x_ip = 330, x_mac = 470, x_visto = 640, y0 = 138, passo = 28;
        const QFont &fi = pfont('R', 13);
        scrivi(p, QRect(x_nome, y0, 280, 22), T("Dispositivo"), fi, C_GRIGIO);
        scrivi(p, QRect(x_ip, y0, 130, 22), T("Indirizzo"), fi, C_GRIGIO);
        scrivi(p, QRect(x_mac, y0, 160, 22), T("MAC"), fi, C_GRIGIO);
        scrivi(p, QRect(x_visto, y0, w - x_visto - 16, 22), T("Visto"), fi, C_GRIGIO);
        righe_ = std::max(1, (h - 60 - (y0 + 26)) / passo);
        primo_ = std::max(0, std::min(primo_, (int)disp_.size() - righe_));
        const QString mio = indirizzo(stato_.interfaccia.isEmpty() ? "eth0" : stato_.interfaccia.toLatin1().constData());
        for (int i = 0; i < righe_ && primo_ + i < disp_.size(); i++) {
            const Dispositivo &d = disp_[primo_ + i];
            const int y = y0 + 26 + i * passo;
            if (i % 2 == 0)
                riquadro(p, QRect(16, y, w - 32, passo), C_PANNELLO, 4, 150);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor::fromRgb(d.presente ? C_VERDE : C_SPENTO));
            p.drawEllipse(QPointF(27, y + passo / 2.0), 5, 5);
            const QString prod = produttore(d.mac);
            const bool ha_nome = !d.nome.isEmpty() && d.nome != QLatin1String("-");
            QString nome = ha_nome ? d.nome : prod.isEmpty() ? T("sconosciuto") : prod;
            if (d.ip == mio)
                nome += T(" (questa scheda)");
            const QFont &fn = pfont('M', 14);
            int larg = x_ip - x_nome - 10 - (d.nuovo ? 52 : 0);
            const int ln = std::min(QFontMetrics(fn).horizontalAdvance(nome), larg);
            scrivi(p, QRect(x_nome, y, ln + 2, passo), nome, fn, ha_nome || !prod.isEmpty() ? C_BIANCO : C_GRIGIO);
            if (ha_nome && !prod.isEmpty() && ln + 20 < larg)
                scrivi(p, QRect(x_nome + ln + 10, y, larg - ln - 10, passo), prod, fi, C_GRIGIO);
            if (d.nuovo) {
                const QRect b(x_ip - 58, y + 5, 46, passo - 10);
                riquadro(p, b, C_ARANCIO, 8);
                scrivi(p, b, T("nuovo"), pfont('M', 12), C_SFONDO, Qt::AlignCenter);
            }
            scrivi(p, QRect(x_ip, y, 130, passo), d.ip, pfont('R', 14), C_BIANCO);
            scrivi(p, QRect(x_mac, y, 160, passo), d.mac, pfont('R', 14), C_GRIGIO);
            scrivi(p, QRect(x_visto, y, w - x_visto - 16, passo), d.presente ? T("adesso") : quando(d.ultimo), fi,
                   d.presente ? C_VERDE : C_GRIGIO);
        }
        if (disp_.size() > righe_)
            scrivi(p, QRect(16, h - 72, w - 32, 22),
                   T("%1-%2 di %3").arg(primo_ + 1).arg(std::min((int)disp_.size(), primo_ + righe_)).arg(disp_.size()),
                   fi, C_GRIGIO, Qt::AlignRight | Qt::AlignVCenter);
    }

    void scorri(int righe)
    {
        primo_ = std::max(0, std::min(primo_ + righe, (int)disp_.size() - righe_));
        update();
    }

    /* --- traffico --------------------------------------------------- */

    void contatori()
    {
        QFile f(percorso("/proc/net/dev"));
        if (!f.open(QIODevice::ReadOnly))
            return;
        const qint64 ora = QDateTime_ms();
        for (const QByteArray &r : f.readAll().split('\n')) {
            const int u = r.indexOf(':');
            if (u < 0)
                continue;
            const QByteArray nome = r.left(u).trimmed();
            for (int i = 0; i < 2; i++) {
                if (nome != INTERFACCE[i])
                    continue;
                const QList<QByteArray> c = r.mid(u + 1).simplified().split(' ');
                if (c.size() < 9)
                    continue;
                const quint64 rx = c[0].toULongLong(), tx = c[8].toULongLong();
                Traffico &t = traffico_[i];
                if (ultimo_ms_ && ora > ultimo_ms_ && t.rx && rx >= t.rx && tx >= t.tx) {
                    const double s = (ora - ultimo_ms_) / 1000.0;
                    t.vrx = (rx - t.rx) / s;
                    t.vtx = (tx - t.tx) / s;
                }
                t.rx = rx;
                t.tx = tx;
            }
        }
        ultimo_ms_ = ora;
    }

    static qint64 QDateTime_ms()
    {
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        return (qint64)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
    }

    /* vnStat: oggi, questo mese, gli ultimi 30 giorni */
    void storia()
    {
        sqlite3 *db = nullptr;
        const QByteArray f = percorso("/var/lib/vnstat/vnstat.db").toLocal8Bit();
        if (sqlite3_open_v2(f.constData(), &db, SQLITE_OPEN_READONLY, nullptr) != SQLITE_OK) {
            sqlite3_close(db);
            return;
        }
        sqlite3_busy_timeout(db, 500);
        for (int i = 0; i < 2; i++) {
            Traffico &t = traffico_[i];
            t.giorni.clear();
            t.storia = false;
            t.oggi_rx = t.oggi_tx = t.mese_rx = t.mese_tx = 0;
            sqlite3_stmt *q;
            if (sqlite3_prepare_v2(db,
                                   "SELECT d.date, d.rx, d.tx FROM day d JOIN interface i ON d.interface = i.id "
                                   "WHERE i.name = ?1 ORDER BY d.date DESC LIMIT 30",
                                   -1, &q, nullptr) == SQLITE_OK) {
                sqlite3_bind_text(q, 1, INTERFACCE[i], -1, SQLITE_STATIC);
                while (sqlite3_step(q) == SQLITE_ROW) {
                    t.storia = true;
                    const QString data = QString::fromUtf8((const char *)sqlite3_column_text(q, 0));
                    t.giorni.prepend({ data, (quint64)sqlite3_column_int64(q, 1) + (quint64)sqlite3_column_int64(q, 2) });
                    if (data == oggi()) {
                        t.oggi_rx = (quint64)sqlite3_column_int64(q, 1);
                        t.oggi_tx = (quint64)sqlite3_column_int64(q, 2);
                    }
                }
                sqlite3_finalize(q);
            }
            if (sqlite3_prepare_v2(db,
                                   "SELECT m.rx, m.tx FROM month m JOIN interface i ON m.interface = i.id "
                                   "WHERE i.name = ?1 AND m.date = ?2",
                                   -1, &q, nullptr) == SQLITE_OK) {
                sqlite3_bind_text(q, 1, INTERFACCE[i], -1, SQLITE_STATIC);
                const QByteArray mese = oggi().left(8).toLatin1() + "01";
                sqlite3_bind_text(q, 2, mese.constData(), -1, SQLITE_TRANSIENT);
                if (sqlite3_step(q) == SQLITE_ROW) {
                    t.mese_rx = (quint64)sqlite3_column_int64(q, 0);
                    t.mese_tx = (quint64)sqlite3_column_int64(q, 1);
                }
                sqlite3_finalize(q);
            }
        }
        sqlite3_close(db);
    }

    static QString oggi()
    {
        const QByteArray finto = qgetenv("HOMETERMINAL_PROVA_OGGI");
        if (!finto.isEmpty())
            return QString::fromLatin1(finto);
        char b[16];
        const time_t t = time(nullptr);
        struct tm tm;
        localtime_r(&t, &tm);
        strftime(b, sizeof(b), "%Y-%m-%d", &tm);
        return QString::fromLatin1(b);
    }

    void traffico(QPainter &p, int w, int h)
    {
        static const char *const titoli[] = { "Cavo (eth0)", "WiFi (wlan0)" };
        const int larg = (w - 48) / 2;
        for (int i = 0; i < 2; i++) {
            const Traffico &t = traffico_[i];
            const QRect r(16 + i * (larg + 16), 100, larg, h - 160);
            riquadro(p, r, C_PANNELLO, 8);
            const int x = r.x() + 16, lw = r.width() - 32;
            scrivi(p, QRect(x, r.y() + 10, lw, 24), QString::fromUtf8(titoli[i]), pfont('M', 17), C_BIANCO);
            scrivi(p, QRect(x, r.y() + 40, lw, 20), T("Adesso"), pfont('R', 13), C_GRIGIO);
            scrivi(p, QRect(x, r.y() + 58, lw, 26),
                   T("↓ %1/s   ↑ %2/s").arg(byte_leggibili(t.vrx), byte_leggibili(t.vtx)), pfont('M', 19),
                   C_BIANCO);
            scrivi(p, QRect(x, r.y() + 92, lw / 2, 20), T("Oggi"), pfont('R', 13), C_GRIGIO);
            scrivi(p, QRect(x + lw / 2, r.y() + 92, lw / 2, 20), T("Questo mese"), pfont('R', 13), C_GRIGIO);
            const QString nd = T("—");
            scrivi(p, QRect(x, r.y() + 110, lw / 2, 22),
                   t.storia ? T("↓ %1 ↑ %2").arg(byte_leggibili((double)t.oggi_rx), byte_leggibili((double)t.oggi_tx)) : nd,
                   pfont('M', 14), C_BIANCO);
            scrivi(p, QRect(x + lw / 2, r.y() + 110, lw / 2, 22),
                   t.storia ? T("↓ %1 ↑ %2").arg(byte_leggibili((double)t.mese_rx), byte_leggibili((double)t.mese_tx)) : nd,
                   pfont('M', 14), C_BIANCO);
            /* gli ultimi 30 giorni */
            const QRect g(x, r.y() + 146, lw, r.bottom() - 30 - (r.y() + 146));
            scrivi(p, QRect(x, g.bottom() + 6, lw, 18),
                   t.storia ? T("ultimi %1 giorni (vnStat)").arg(t.giorni.size()) : T("vnStat non ha ancora dati"),
                   pfont('R', 12), C_GRIGIO, Qt::AlignCenter);
            quint64 massimo = 1;
            for (const auto &d : t.giorni)
                massimo = std::max(massimo, d.second);
            if (t.giorni.isEmpty())
                continue;
            const double colonna = (double)g.width() / 30;
            for (int k = 0; k < t.giorni.size(); k++) {
                const int a = std::max(2, (int)((double)t.giorni[k].second / massimo * g.height()));
                const int bx = g.x() + (int)((30 - t.giorni.size() + k) * colonna);
                riquadro(p, QRectF(bx + 1, g.bottom() - a, colonna - 2, a),
                         k == t.giorni.size() - 1 ? C_SCELTA_SOPRA : C_SCELTA, 2);
            }
        }
    }

    /* --- impostazioni ----------------------------------------------- */

    void impostazioni(QPainter &p, int w, int h)
    {
        (void)h;
        interruttore(p, T("acceso"), QRect(16, 104, w / 2, 36), acceso_ ? T("Monitor acceso") : T("Monitor spento"),
                     acceso_, [this](bool v) {
                         acceso_ = v;
                         salva();
                     });
        scrivi(p, QRect(16, 160, 300, 20), T("Rete da guardare"), pfont('R', 14), C_GRIGIO);
        scelta(p, T("interfaccia"), QRect(16, 182, 260, 36), { T("Cavo (eth0)"), T("WiFi (wlan0)") }, ifc_,
               [this](int i) { ifc_ = (i % 2 + 2) % 2; });
        scrivi(p, QRect(300, 160, 300, 20), T("Una scansione ogni"), pfont('R', 14), C_GRIGIO);
        scelta(p, T("intervallo"), QRect(300, 182, 200, 36), { T("minuto"), T("5 minuti"), T("15 minuti"), T("ora") },
               intervallo_, [this](int i) { intervallo_ = (i % 4 + 4) % 4; });
        testo_a_capo(p, QRect(16, 236, w - 32, 140),
                     T("Il monitor (monitord) chiede a ogni indirizzo della rete chi c'è (ARP) e tiene "
                       "l'elenco dei dispositivi: chi risponde è presente, chi non s'era mai visto è segnato come "
                       "nuovo (e scritto nel journal). Il primo giro fa da punto di partenza. I nomi vengono dal "
                       "router (DNS inverso), i produttori dalla scheda di rete. Il traffico lo conta vnStat, "
                       "sempre acceso. La rete del cavo e del WiFi di solito è la stessa: ne basta una."),
                     pfont('R', 13), C_GRIGIO);
    }

    void apri_scheda(int i)
    {
        scheda_ = i;
        if (i == 1) {
            contatori();
            storia();
            timer_.start();
        } else {
            timer_.stop();
        }
        if (i == 0) {
            disp_ = leggi_dispositivi();
            stato_ = leggi_stato_monitor();
        }
    }

    bool acceso_salvato() const { return conf_.si("acceso"); }

    void carica()
    {
        acceso_ = conf_.si("acceso");
        ifc_ = conf_.val("interfaccia", T("eth0")) == QLatin1String("wlan0") ? 1 : 0;
        const int m = conf_.val("intervallo", T("5")).toInt();
        intervallo_ = 1;
        for (int i = 0; i < 4; i++)
            if (INTERVALLI[i] == m)
                intervallo_ = i;
    }

    bool modificata() const
    {
        return acceso_ != conf_.si("acceso") ||
               QLatin1String(INTERFACCE[ifc_]) != conf_.val("interfaccia", T("eth0")) ||
               QString::number(INTERVALLI[intervallo_]) != conf_.val("intervallo", T("5"));
    }

    void salva()
    {
        conf_.imposta_si("acceso", acceso_);
        conf_.imposta("interfaccia", QLatin1String(INTERFACCE[ifc_]));
        conf_.imposta("intervallo", QString::number(INTERVALLI[intervallo_]));
        const QString e = conf_.salva();
        if (!e.isEmpty())
            messaggio(T("Non riesco a salvare %1: %2").arg(conf_.file(), e), C_ROSSO);
        else
            messaggio(T("Salvato, applico..."), C_GRIGIO);
    }

    Conf conf_{ "monitor" };
    bool acceso_ = false;
    int ifc_ = 0, intervallo_ = 1;
    int scheda_ = 0, primo_ = 0, righe_ = 8, giri_ = 0;
    QVector<Dispositivo> disp_;
    StatoMonitor stato_;
    Traffico traffico_[2];
    qint64 ultimo_ms_ = 0;
    QTimer timer_;
};

int main(int argc, char **argv)
{
    return pannello_main(argc, argv, "monitor", [] { return new Monitor; });
}
