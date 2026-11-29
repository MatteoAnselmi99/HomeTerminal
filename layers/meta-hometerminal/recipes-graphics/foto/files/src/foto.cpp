/*
 * foto - le foto della stazione, in una finestra della scrivania (Weston,
 * modalita' PC): una alla volta, a tutto schermo, solo con la tastiera.
 *
 *   foto [-d cartella]                     predefinita /usr/share/foto
 *   foto -o file.png [-n numero] [-d cartella]
 *                                          prova sul PC: la foto numero n
 *                                          (da 1) disegnata in un PNG
 *
 * Tasti: destra, giu', Spazio, PagGiu' la successiva; sinistra, su,
 * PagSu la precedente (in giro); Inizio e Fine la prima e l'ultima; Esc
 * chiude (come le altre finestre grafiche della scrivania; Maiusc+Esc lo
 * fa Weston).
 *
 * Le foto le prepara sul PC files/crea-foto: gia' a misura del display
 * (800x480, con i pixel non quadrati del Raystar) e in RGB565 con il
 * retino. Qui si centrano su fondo nero senza ingrandirle; se la finestra
 * fosse piu' piccola si riducono, uguali nei due versi.
 *
 * Come le altre finestre: Qt6 con solo QtGui, una QRasterWindow client
 * Wayland (buffer in memoria condivisa, niente GL) disegnata con
 * QPainter; SIGINT e SIGTERM da un signalfd. In memoria solo la foto che
 * si guarda; a finestra ferma il programma dorme (nessun timer).
 */
#include <QDir>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QImage>
#include <QKeyEvent>
#include <QPainter>
#include <QRasterWindow>
#include <QSocketNotifier>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <sys/signalfd.h>
#include <unistd.h>

#define CARTELLA "/usr/share/foto"
#define FONT "/usr/share/fonts/truetype/Roboto-Regular.ttf"
#define LARGHEZZA 800
#define ALTEZZA 480

class Foto : public QRasterWindow {
public:
    explicit Foto(const QString &cartella)
        : dir_(cartella)
    {
        nomi_ = QDir(cartella).entryList({ QStringLiteral("*.png"), QStringLiteral("*.jpg"),
                                           QStringLiteral("*.jpeg") },
                                         QDir::Files, QDir::Name);
        if (QFontDatabase::addApplicationFont(QStringLiteral(FONT)) >= 0)
            font_ = QFont(QStringLiteral("Roboto"));
        font_.setPixelSize(15);
        carica(0);
    }

    int quante() const { return nomi_.size(); }

    void carica(int i)
    {
        if (nomi_.isEmpty())
            return;
        n_ = (i % nomi_.size() + nomi_.size()) % nomi_.size();
        img_ = QImage(dir_ + QLatin1Char('/') + nomi_[n_]);
        if (img_.isNull())
            fprintf(stderr, "foto: non riesco a leggere %s\n", nomi_[n_].toLocal8Bit().constData());
        else
            img_ = img_.convertToFormat(QImage::Format_RGB32);
    }

    void disegna(QPainter &p, int w, int h)
    {
        p.fillRect(0, 0, w, h, Qt::black);
        p.setFont(font_);
        if (nomi_.isEmpty()) {
            p.setPen(QColor(0x8f, 0xb0, 0xcc));
            p.drawText(QRect(0, 0, w, h), Qt::AlignCenter,
                       QStringLiteral("Nessuna foto in %1").arg(dir_));
            return;
        }
        if (!img_.isNull()) {
            const qreal s = qMin<qreal>(1.0, qMin(qreal(w) / img_.width(), qreal(h) / img_.height()));
            const int iw = qRound(img_.width() * s), ih = qRound(img_.height() * s);
            const QRect r((w - iw) / 2, (h - ih) / 2, iw, ih);
            if (s < 1.0) {
                p.setRenderHint(QPainter::SmoothPixmapTransform);
                p.drawImage(r, img_);
            } else {
                p.drawImage(r.topLeft(), img_);
            }
        }
        /* quale foto, in basso a destra, discreto */
        const QString t = QStringLiteral("%1 / %2").arg(n_ + 1).arg(nomi_.size());
        const QRect b(w - 84, h - 34, 72, 24);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 150));
        p.drawRoundedRect(b, 12, 12);
        p.setPen(QColor(0xdc, 0xe8, 0xf2));
        p.drawText(b, Qt::AlignCenter, t);
    }

    bool salva(const char *file)
    {
        QImage img(LARGHEZZA, ALTEZZA, QImage::Format_RGB32);
        {
            QPainter p(&img);
            disegna(p, LARGHEZZA, ALTEZZA);
        }
        return img.convertToFormat(QImage::Format_RGB16).save(QString::fromLocal8Bit(file));
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        disegna(p, width(), height());
    }

    void keyPressEvent(QKeyEvent *e) override
    {
        int prima = n_;
        switch (e->key()) {
        case Qt::Key_Right:
        case Qt::Key_Down:
        case Qt::Key_Space:
        case Qt::Key_PageDown: carica(n_ + 1); break;
        case Qt::Key_Left:
        case Qt::Key_Up:
        case Qt::Key_PageUp: carica(n_ - 1); break;
        case Qt::Key_Home: carica(0); break;
        case Qt::Key_End: carica(nomi_.size() - 1); break;
        case Qt::Key_Escape: QCoreApplication::quit(); return;
        default: return;
        }
        if (n_ != prima)
            update();
    }

private:
    QString dir_;
    QStringList nomi_;
    QImage img_;
    QFont font_;
    int n_ = 0;
};

int main(int argc, char **argv)
{
    const char *cartella = CARTELLA, *uscita = nullptr;
    int numero = 1, o;
    while ((o = getopt(argc, argv, "d:o:n:")) != -1) {
        switch (o) {
        case 'd': cartella = optarg; break;
        case 'o': uscita = optarg; break;
        case 'n': numero = atoi(optarg); break;
        default:
            fprintf(stderr, "uso: foto [-d cartella] [-o file.png [-n numero]]\n");
            return 2;
        }
    }

    if (uscita) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
    } else {
        if (!getenv("WAYLAND_DISPLAY") && !getenv("WAYLAND_SOCKET")) {
            fprintf(stderr, "foto: va aperto dalla scrivania (modalita' PC)\n");
            return 1;
        }
        qputenv("QT_QPA_PLATFORM", "wayland");
        qputenv("QT_WAYLAND_DISABLE_WINDOWDECORATION", "1");
    }

    /* SIGINT e SIGTERM dal signalfd, bloccati prima dei thread di Qt */
    sigset_t s;
    sigemptyset(&s);
    sigaddset(&s, SIGINT);
    sigaddset(&s, SIGTERM);
    sigprocmask(SIG_BLOCK, &s, nullptr);

    QGuiApplication app(argc, argv);
    Foto f(QString::fromLocal8Bit(cartella));

    if (uscita) {
        f.carica(numero - 1);
        if (!f.salva(uscita)) {
            fprintf(stderr, "foto: non riesco a scrivere %s\n", uscita);
            return 1;
        }
        return 0;
    }

    const int sfd = signalfd(-1, &s, SFD_CLOEXEC | SFD_NONBLOCK);
    if (sfd >= 0) {
        auto *n = new QSocketNotifier(sfd, QSocketNotifier::Read, &app);
        QObject::connect(n, &QSocketNotifier::activated, [sfd] {
            struct signalfd_siginfo si;
            if (read(sfd, &si, sizeof(si)) == (ssize_t)sizeof(si))
                QCoreApplication::quit();
        });
    }

    f.setTitle(QStringLiteral("Foto"));
    f.resize(LARGHEZZA, ALTEZZA);
    f.showFullScreen();
    return app.exec();
}
