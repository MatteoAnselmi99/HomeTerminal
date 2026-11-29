/* meteo-imposta: the weather settings window of the desktop (Wayland). */

#include <QGuiApplication>
#include <QKeyEvent>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QRasterWindow>
#include <QSocketNotifier>
#include <QUrlQuery>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <sys/signalfd.h>
#include <unistd.h>

#include "disegno.h"
#include "imposta.h"
#include "rete.h"

class Finestra : public QRasterWindow {
public:
    explicit Finestra(Imposta &i) : imp_(i) {}

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        imp_.disegna(p, width(), height());
    }

    void keyPressEvent(QKeyEvent *e) override
    {
        int k = TASTO_NESSUNO;
        const bool ctrl = e->modifiers() & Qt::ControlModifier;
        switch (e->key()) {
        case Qt::Key_Up: k = TASTO_SU; break;
        case Qt::Key_Down: k = TASTO_GIU; break;
        case Qt::Key_Left: k = TASTO_SINISTRA; break;
        case Qt::Key_Right: k = TASTO_DESTRA; break;
        case Qt::Key_Return:
        case Qt::Key_Enter: k = TASTO_INVIO; break;
        case Qt::Key_Escape: k = TASTO_ESC; break;
        case Qt::Key_Backspace: k = TASTO_CANCELLA; break;
        case Qt::Key_Tab: k = TASTO_TAB; break;
        case Qt::Key_Backtab: k = TASTO_TAB_INDIETRO; break;
        case Qt::Key_Space: k = TASTO_SPAZIO; break;
        case Qt::Key_S:
            if (ctrl)
                k = TASTO_SALVA;
            break;
        }
        imp_.tasto(k, ctrl ? QString() : e->text());
    }

private:
    Imposta &imp_;
};

int main(int argc, char **argv)
{
    const char *file = nullptr;
    int o;
    while ((o = getopt(argc, argv, "c:")) != -1) {
        if (o != 'c') {
            fprintf(stderr, "uso: meteo-imposta [-c file]\n");
            return 2;
        }
        file = optarg;
    }
    if (!getenv("WAYLAND_DISPLAY") && !getenv("WAYLAND_SOCKET")) {
        fprintf(stderr, "meteo-imposta: va aperto dalla scrivania (modalita' PC); "
                        "da terminale si puo' scrivere %s a mano.\n", conf_utente());
        return 1;
    }
    qputenv("QT_QPA_PLATFORM", "wayland");
    qputenv("QT_WAYLAND_DISABLE_WINDOWDECORATION", "1");

    sigset_t s;
    sigemptyset(&s);
    sigaddset(&s, SIGINT);
    sigaddset(&s, SIGTERM);
    sigprocmask(SIG_BLOCK, &s, nullptr);

    QGuiApplication app(argc, argv);
    const int sfd = signalfd(-1, &s, SFD_CLOEXEC | SFD_NONBLOCK);
    if (sfd >= 0) {
        auto *n = new QSocketNotifier(sfd, QSocketNotifier::Read, &app);
        QObject::connect(n, &QSocketNotifier::activated, [sfd] {
            struct signalfd_siginfo si;
            if (read(sfd, &si, sizeof(si)) == (ssize_t)sizeof(si))
                QCoreApplication::quit();
        });
    }

    ui_inizia(nullptr, nullptr);
    Imposta imp(file ? file : conf_utente());
    Finestra f(imp);
    imp.ridisegna = [&f] { f.update(); };
    imp.chiudi = [] { QCoreApplication::quit(); };

    QNetworkAccessManager nam;
    QNetworkReply *ricerca = nullptr;
    imp.cerca = [&](const QString &nome) {
        if (ricerca) {
            QNetworkReply *vecchia = ricerca;
            ricerca = nullptr;
            vecchia->abort();
        }
        QUrl u(QStringLiteral("https://geocoding-api.open-meteo.com/v1/search"));
        QUrlQuery q;
        q.addQueryItem(QStringLiteral("name"), nome);
        q.addQueryItem(QStringLiteral("count"), QStringLiteral("6"));
        q.addQueryItem(QStringLiteral("language"), QStringLiteral("it"));
        q.addQueryItem(QStringLiteral("format"), QStringLiteral("json"));
        u.setQuery(q);
        QNetworkRequest req(u);
        req.setHeader(QNetworkRequest::UserAgentHeader, QByteArrayLiteral("meteo/1.0"));
        req.setTransferTimeout(20000);
        QNetworkReply *r = nam.get(req);
        ricerca = r;
        QObject::connect(r, &QNetworkReply::finished, [&imp, &ricerca, r] {
            r->deleteLater();
            if (ricerca != r)
                return;
            ricerca = nullptr;
            const int http = r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (r->error() != QNetworkReply::NoError || http != 200) {
                fprintf(stderr, "meteo-imposta: ricerca: %s (HTTP %d)\n",
                        r->errorString().toLocal8Bit().constData(), http);
                imp.ricerca_fallita(r->error() == QNetworkReply::HostNotFoundError ? QStringLiteral("nome del server")
                                    : r->error() == QNetworkReply::TimeoutError ||
                                            r->error() == QNetworkReply::OperationCanceledError
                                        ? QStringLiteral("nessuna risposta")
                                        : QStringLiteral("HTTP %1").arg(http));
                return;
            }
            imp.luoghi(r->readAll());
        });
    };

    std::unique_ptr<Rete> rete;
    imp.scarica = [&](double lat, double lon) {
        rete.reset(new Rete(lat, lon, QString(), true));
        rete->nuovi = [&imp](const QByteArray &prev, const QByteArray &aria) { imp.previsioni(prev, aria); };
        rete->cambiato = [&imp, &rete] {
            if (rete->errore)
                imp.previsioni_fallite();
        };
        rete->avvia();
    };
    imp.inizia();

    f.setTitle(QStringLiteral("Meteo"));
    f.resize(800, 448);
    f.showMaximized();
    return app.exec();
}
