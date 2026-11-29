/*
 * meteo - display, segnali e finestra (vedi schermo.h).
 */
#include <QCoreApplication>
#include <QImage>
#include <QSocketNotifier>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <sys/signalfd.h>
#include <unistd.h>

#include "disegno.h"
#include "schermo.h"

#define FRAMEBUFFER "/dev/fb0"

int schermo_prepara(bool pc)
{
    if (pc) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
    } else {
        /* senza permessi Qt non lo direbbe bene: si chiuderebbe con abort */
        if (access(FRAMEBUFFER, R_OK | W_OK) != 0) {
            perror(FRAMEBUFFER);
            return -1;
        }
        if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
            qputenv("QT_QPA_PLATFORM", "linuxfb:fb=" FRAMEBUFFER);
        qputenv("QT_QPA_FB_HIDECURSOR", "1");
        /* i segnali li gestisce schermo_segnali */
        qputenv("QT_QPA_NO_SIGNAL_HANDLER", "1");
        /* tastiera italiana (per frecce, Invio ed Esc non cambia niente) */
        if (qEnvironmentVariableIsEmpty("XKB_DEFAULT_LAYOUT"))
            qputenv("XKB_DEFAULT_LAYOUT", "it");
    }
    /* bloccati qui, prima che Qt crei i suoi thread (che li ereditano):
     * arrivano solo dal signalfd */
    sigset_t s;
    sigemptyset(&s);
    sigaddset(&s, SIGINT);
    sigaddset(&s, SIGTERM);
    sigprocmask(SIG_BLOCK, &s, nullptr);
    return 0;
}

void schermo_segnali()
{
    sigset_t s;
    sigemptyset(&s);
    sigaddset(&s, SIGINT);
    sigaddset(&s, SIGTERM);
    int fd = signalfd(-1, &s, SFD_CLOEXEC | SFD_NONBLOCK);
    if (fd < 0) {
        perror("signalfd");
        return;
    }
    auto *n = new QSocketNotifier(fd, QSocketNotifier::Read, QCoreApplication::instance());
    QObject::connect(n, &QSocketNotifier::activated, [fd] {
        struct signalfd_siginfo si;
        if (read(fd, &si, sizeof(si)) == (ssize_t)sizeof(si))
            QCoreApplication::exit(0);
    });
}

void Schermo::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    disegna(p);
}

bool Schermo::salva(const char *file)
{
    QImage img(UI_L, UI_A, QImage::Format_RGB32);
    {
        QPainter p(&img);
        disegna(p);
    }
    /* come sul display: 16 bit */
    return img.convertToFormat(QImage::Format_RGB16).save(QString::fromLocal8Bit(file));
}
