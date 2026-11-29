/*
 * reti - scegliere la rete WiFi da una finestra della scrivania
 * (Weston, modalita' PC): elenco delle reti, password, collegamento.
 * La logica e il disegno sono in app.cpp; qui la finestra Wayland (Qt6,
 * buffer in memoria condivisa, niente GL) e gli eventi.
 *
 * Tutto nel ciclo degli eventi di Qt, senza attese attive: Wayland
 * (tastiera, ridisegno), gli eventi di wpa_supplicant e le notifiche
 * netlink sugli indirizzi arrivano da tre socket; a finestra ferma il
 * programma dorme. Il cursore della casella non lampeggia apposta.
 *
 * Si lancia dalla scrivania: "reti" in un terminale. Serve il
 * gruppo netdev per parlare con wpa_supplicant (utente).
 */
#include <QGuiApplication>
#include <QKeyEvent>
#include <QRasterWindow>
#include <QSocketNotifier>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <sys/signalfd.h>
#include <unistd.h>

#include "app.h"

class Finestra : public QRasterWindow {
protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        app_disegna(p, width(), height());
    }

    void keyPressEvent(QKeyEvent *e) override
    {
        uint32_t k = 0;
        switch (e->key()) {
        case Qt::Key_Up: k = TASTO_SU; break;
        case Qt::Key_Down: k = TASTO_GIU; break;
        case Qt::Key_Left: k = TASTO_SINISTRA; break;
        case Qt::Key_Right: k = TASTO_DESTRA; break;
        case Qt::Key_Return:
        case Qt::Key_Enter: k = TASTO_INVIO; break;
        case Qt::Key_Escape: k = TASTO_ESC; break;
        case Qt::Key_Backspace: k = TASTO_CANCELLA; break;
        case Qt::Key_Tab:
        case Qt::Key_Backtab: k = TASTO_TAB; break;
        default:
            /* il carattere con la tastiera italiana di Weston */
            if (e->text().size() == 1 && e->text()[0].unicode() >= 32 && e->text()[0].unicode() < 127)
                k = e->text()[0].unicode();
        }
        if (k)
            app_tasto(k);
        if (app_fine)
            QCoreApplication::quit();
    }
};

static void sorveglia(int fd, void (*pronto)())
{
    if (fd < 0)
        return;
    auto *n = new QSocketNotifier(fd, QSocketNotifier::Read, QCoreApplication::instance());
    QObject::connect(n, &QSocketNotifier::activated, [pronto] {
        pronto();
        if (app_fine)
            QCoreApplication::quit();
    });
}

int main(int argc, char **argv)
{
    if (!getenv("WAYLAND_DISPLAY") && !getenv("WAYLAND_SOCKET")) {
        fprintf(stderr, "reti: va aperto dalla scrivania (modalita' PC); "
                        "dal terminale di testo o da SSH c'e' ~/wifi.\n");
        return 1;
    }
    qputenv("QT_QPA_PLATFORM", "wayland");
    /* niente barra del titolo disegnata da Qt: Weston non ne mette, e la
     * finestra e' massimizzata e si usa da tastiera */
    qputenv("QT_WAYLAND_DISABLE_WINDOWDECORATION", "1");

    /* SIGINT e SIGTERM dal signalfd, bloccati prima dei thread di Qt */
    sigset_t s;
    sigemptyset(&s);
    sigaddset(&s, SIGINT);
    sigaddset(&s, SIGTERM);
    sigprocmask(SIG_BLOCK, &s, nullptr);

    QGuiApplication app(argc, argv);
    int sfd = signalfd(-1, &s, SFD_CLOEXEC | SFD_NONBLOCK);
    if (sfd >= 0) {
        auto *n = new QSocketNotifier(sfd, QSocketNotifier::Read, &app);
        QObject::connect(n, &QSocketNotifier::activated, [sfd] {
            struct signalfd_siginfo si;
            if (read(sfd, &si, sizeof(si)) == (ssize_t)sizeof(si))
                QCoreApplication::quit();
        });
    }

    app_carica_font(nullptr);
    Finestra f;
    app_ridisegna = [&f] { f.update(); };
    app_inizia();
    sorveglia(app_fd_wpa(), app_eventi_wpa);
    sorveglia(app_fd_indirizzo(), app_indirizzo);

    f.setTitle(QStringLiteral("Reti WiFi"));
    f.resize(800, 448);
    f.showMaximized();
    app.exec();
    app_esci();
    return 0;
}
