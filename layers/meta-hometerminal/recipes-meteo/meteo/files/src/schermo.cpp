/* The window on linuxfb (/dev/fb0). Qt's own signal handler exits with 1:
 * it is disabled and SIGTERM comes through a signalfd, so stop exits with 0. */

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
        if (access(FRAMEBUFFER, R_OK | W_OK) != 0) {
            perror(FRAMEBUFFER);
            return -1;
        }
        if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
            qputenv("QT_QPA_PLATFORM", "linuxfb:fb=" FRAMEBUFFER);
        qputenv("QT_QPA_FB_HIDECURSOR", "1");
        qputenv("QT_QPA_NO_SIGNAL_HANDLER", "1");
        if (qEnvironmentVariableIsEmpty("XKB_DEFAULT_LAYOUT"))
            qputenv("XKB_DEFAULT_LAYOUT", "it");
    }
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
    return img.convertToFormat(QImage::Format_RGB16).save(QString::fromLocal8Bit(file));
}
