/*
 * pannello - la finestra comune di servizi (vedi pannello.h).
 */
#include <QCoreApplication>
#include <QEventLoop>
#include <QFile>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QImage>
#include <QKeyEvent>
#include <QPainterPath>
#include <QSocketNotifier>
#include <QTimer>
#include <arpa/inet.h>
#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <ifaddrs.h>
#include <map>
#include <netinet/in.h>
#include <sys/inotify.h>
#include <sys/signalfd.h>
#include <sys/stat.h>
#include <unistd.h>

#include "pannello.h"

#define T(s) QStringLiteral(s)

static QString famiglia = T("Roboto");
static bool in_prova;

const QFont &pfont(char peso, int px)
{
    static std::map<int, QFont> font;       /* riferimenti stabili */
    const int chiave = peso * 1000 + px;
    auto i = font.find(chiave);
    if (i != font.end())
        return i->second;
    QFont f(famiglia);
    f.setPixelSize(px);
    f.setWeight(peso == 'M' ? QFont::Medium : QFont::Normal);
    return font.emplace(chiave, f).first->second;
}

QString percorso(const char *assoluto)
{
    return QString::fromLocal8Bit(qgetenv("HOMETERMINAL_RADICE")) + QString::fromLocal8Bit(assoluto);
}

QString indirizzo(const char *interfaccia)
{
    const QByteArray finto = qgetenv("HOMETERMINAL_PROVA_IP");
    if (!finto.isEmpty())
        return QString::fromLatin1(finto);
    struct ifaddrs *tutte;
    char b[INET_ADDRSTRLEN] = "";
    if (getifaddrs(&tutte) == 0) {
        for (struct ifaddrs *i = tutte; i; i = i->ifa_next)
            if (i->ifa_addr && i->ifa_addr->sa_family == AF_INET && !strcmp(i->ifa_name, interfaccia)) {
                inet_ntop(AF_INET, &((struct sockaddr_in *)i->ifa_addr)->sin_addr, b, sizeof(b));
                break;
            }
        freeifaddrs(tutte);
    }
    return QString::fromLatin1(b);
}

QString byte_leggibili(double b)
{
    static const char *const unita[] = { "B", "kB", "MB", "GB", "TB" };
    int u = 0;
    while (b >= 1000 && u < 4) {
        b /= 1000;
        u++;
    }
    QString s = QString::number(b, 'f', u == 0 || b >= 100 ? 0 : 1);
    s.replace(QLatin1Char('.'), QLatin1Char(','));
    return s + QLatin1Char(' ') + QLatin1String(unita[u]);
}

/* --- configurazione -------------------------------------------------- */

static QString pulisci(const QString &s)
{
    return s.trimmed();
}

/* "chiave = valore" -> chiave (vuota per commenti e righe strane) */
static QString chiave_di(const QString &riga, QString *valore)
{
    const QString r = riga.trimmed();
    if (r.isEmpty() || r.startsWith(QLatin1Char('#')))
        return QString();
    const int u = r.indexOf(QLatin1Char('='));
    if (u <= 0)
        return QString();
    if (valore)
        *valore = pulisci(r.mid(u + 1));
    return pulisci(r.left(u));
}

Conf::Conf(const char *nome)
    : file_(percorso("/etc/servizi/") + QLatin1String(nome) + T(".conf"))
{
    ricarica();
}

void Conf::ricarica()
{
    righe_.clear();
    QFile f(file_);
    if (f.open(QIODevice::ReadOnly)) {
        righe_ = QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'));
        while (!righe_.isEmpty() && righe_.last().isEmpty())
            righe_.removeLast();
    }
    salvate_ = righe_;
}

QString Conf::val(const char *chiave, const QString &predefinito) const
{
    QString v;
    for (int i = righe_.size() - 1; i >= 0; i--)
        if (chiave_di(righe_[i], &v) == QLatin1String(chiave))
            return v.isEmpty() ? predefinito : v;
    return predefinito;
}

bool Conf::si(const char *chiave) const
{
    const QString v = val(chiave);
    return v == QLatin1String("si") || v == QLatin1String("sì") || v == QLatin1String("yes") ||
           v == QLatin1String("1");
}

void Conf::imposta(const char *chiave, const QString &valore)
{
    const QString riga = QLatin1String(chiave) + T(" = ") + valore;
    for (int i = righe_.size() - 1; i >= 0; i--)
        if (chiave_di(righe_[i], nullptr) == QLatin1String(chiave)) {
            righe_[i] = riga;
            return;
        }
    righe_.append(riga);
}

QString Conf::salva()
{
    const QByteArray nome = file_.toLocal8Bit(), tmp = nome + ".nuovo";
    const QByteArray dati = (righe_.join(QLatin1Char('\n')) + QLatin1Char('\n')).toUtf8();
    int fd = open(tmp.constData(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0664);
    if (fd < 0)
        return QString::fromLocal8Bit(strerror(errno));
    /* 0664 anche con la umask: il gruppo servizi deve poter riscrivere */
    fchmod(fd, 0664);
    const char *p = dati.constData();
    size_t n = (size_t)dati.size();
    int e = 0;
    while (n > 0) {
        ssize_t w = write(fd, p, n);
        if (w < 0 && errno == EINTR)
            continue;
        if (w <= 0) {
            e = w < 0 ? errno : EIO;
            break;
        }
        p += w;
        n -= (size_t)w;
    }
    if (!e && fsync(fd) != 0)
        e = errno;
    if (close(fd) != 0 && !e)
        e = errno;
    if (!e && rename(tmp.constData(), nome.constData()) != 0)
        e = errno;
    if (e) {
        unlink(tmp.constData());
        return QString::fromLocal8Bit(strerror(e));
    }
    salvate_ = righe_;
    return QString();
}

Esito leggi_esito(const char *nome)
{
    Esito e;
    QFile f(percorso("/run/servizi/") + QLatin1String(nome) + T(".stato"));
    if (!f.open(QIODevice::ReadOnly))
        return e;
    for (const QString &r : QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'))) {
        if (r.startsWith(T("esito=")))
            e.esito = r.mid(6);
        else if (r.startsWith(T("messaggio=")))
            e.messaggio = r.mid(10);
        else if (r.startsWith(T("quando=")))
            e.quando = r.mid(7).toLongLong();
    }
    return e;
}

/* --- disegno -------------------------------------------------------- */

static QColor colore(QRgb c, int opa = 255)
{
    QColor q = QColor::fromRgb(c);
    q.setAlpha(opa);
    return q;
}

static const int SINISTRA_V = Qt::AlignLeft | Qt::AlignVCenter;

void Pannello::scrivi(QPainter &p, const QRect &r, const QString &s, const QFont &f, QRgb c, int allinea)
{
    p.setFont(f);
    p.setPen(colore(c));
    p.drawText(r, allinea, QFontMetrics(f).elidedText(s, Qt::ElideRight, r.width()));
}

void Pannello::testo_a_capo(QPainter &p, const QRect &r, const QString &s, const QFont &f, QRgb c)
{
    p.setFont(f);
    p.setPen(colore(c));
    p.drawText(r, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, s);
}

void Pannello::riquadro(QPainter &p, const QRectF &r, QRgb c, qreal raggio, int opa)
{
    p.setPen(Qt::NoPen);
    p.setBrush(colore(c, opa));
    p.drawRoundedRect(r, raggio, raggio);
}

void Pannello::bordo(QPainter &p, const QRect &r, QRgb c, qreal spessore, qreal raggio)
{
    const qreal m = spessore / 2;
    p.setPen(QPen(colore(c), spessore));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(QRectF(r).adjusted(m, m, -m, -m), raggio, raggio);
}

Pannello::Pannello(const QString &titolo) : titolo_(titolo)
{
    setTitle(titolo);
}

void Pannello::testata(QPainter &p, int w, const QString &titolo)
{
    scrivi(p, QRect(12, 8, 300, 36), titolo, pfont('M', 24), C_BIANCO);
    scrivi(p, QRect(312, 8, w - 324, 36), messaggio_, pfont('R', 15), colore_messaggio_,
           Qt::AlignRight | Qt::AlignVCenter);
}

void Pannello::messaggio(const QString &s, QRgb c)
{
    messaggio_ = s;
    colore_messaggio_ = c;
    update();
}

void Pannello::messaggio_esito(const Esito &e)
{
    if (e.esito.isEmpty())
        return;
    messaggio(e.messaggio, e.esito == QLatin1String("ok")       ? C_VERDE
                           : e.esito == QLatin1String("lavoro") ? C_GRIGIO
                                                                : C_ROSSO);
}

void Pannello::pulsante(QPainter &p, const QString &id, const QRect &r, const QString &testo,
                        std::function<void()> fa, int stile, bool attivo)
{
    const bool s = attivo && fuoco_ == id;   /* col fuoco: piu' chiaro */
    QRgb fondo = C_PANNELLO, carattere = C_BIANCO;
    if (!attivo) {
        carattere = C_SEGNAPOSTO;
    } else if (stile == PRIMARIO) {
        fondo = s ? C_SCELTA_SOPRA : C_SCELTA;
    } else if (stile == PERICOLO) {
        fondo = s ? 0xb04040 : 0x8a3030;
    } else if (s) {
        fondo = C_PANNELLO_SOPRA;
    }
    riquadro(p, r, fondo, 6);
    if (stile == NORMALE || !attivo)
        bordo(p, r, C_SPENTO, 1, 6);
    scrivi(p, r, testo, pfont('M', 15), carattere, Qt::AlignCenter);
    if (attivo)
        pezzi_.append({ id, r, P_PULSANTE, std::move(fa), {}, nullptr, 0, nullptr, {} });
}

void Pannello::casella(QPainter &p, const QString &id, const QRect &r, const QString &testo, bool valore,
                       std::function<void(bool)> cambia, bool attivo)
{
    const QRect box(r.x() + 2, r.y() + (r.height() - 20) / 2, 20, 20);
    if (valore) {
        riquadro(p, box, attivo ? (fuoco_ == id ? C_SCELTA_SOPRA : C_SCELTA) : C_SPENTO, 4);
        QPainterPath v;
        v.moveTo(box.x() + 5, box.y() + 10.5);
        v.lineTo(box.x() + 8.5, box.y() + 14);
        v.lineTo(box.x() + 15, box.y() + 6.5);
        p.setPen(QPen(colore(C_BIANCO), 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPath(v);
    } else {
        riquadro(p, box, C_PANNELLO, 4);
        bordo(p, box, attivo && fuoco_ == id ? C_BIANCO : C_GRIGIO, 1.5, 4);
    }
    scrivi(p, QRect(box.right() + 10, r.y(), r.right() - box.right() - 10, r.height()), testo,
           pfont('R', 15), !attivo ? C_SEGNAPOSTO : valore ? C_BIANCO : C_GRIGIO);
    if (attivo)
        pezzi_.append({ id, r, P_CASELLA, [cambia, valore] { cambia(!valore); }, {}, nullptr, 0, nullptr, {} });
}

void Pannello::interruttore(QPainter &p, const QString &id, const QRect &r, const QString &testo, bool valore,
                            std::function<void(bool)> cambia)
{
    const QRectF pista(r.x() + 1, r.y() + (r.height() - 26) / 2.0, 48, 26);
    riquadro(p, pista, valore ? (fuoco_ == id ? C_SCELTA_SOPRA : C_SCELTA) : C_SPENTO, 13);
    const qreal cx = valore ? pista.right() - 13 : pista.left() + 13;
    p.setPen(Qt::NoPen);
    p.setBrush(colore(C_BIANCO));
    p.drawEllipse(QPointF(cx, pista.center().y()), 10, 10);
    scrivi(p, QRect(r.x() + 62, r.y(), r.width() - 62, r.height()), testo, pfont('M', 17),
           valore ? C_BIANCO : C_GRIGIO);
    pezzi_.append({ id, r, P_CASELLA, [cambia, valore] { cambia(!valore); }, {}, nullptr, 0, nullptr, {} });
}

void Pannello::campo(QPainter &p, const QString &id, const QRect &r, QString *testo,
                     const QString &segnaposto, std::function<void()> invio, int massimo,
                     const char *ammessi, bool nascosto)
{
    const bool f = fuoco_ == id;
    riquadro(p, r, C_PANNELLO, 6);
    bordo(p, r, f ? C_SCELTA : C_SPENTO, f ? 2 : 1, 6);
    const QFont &ft = pfont('R', 16);
    const QFontMetrics fm(ft);
    const QRect dentro = r.adjusted(10, 0, -10, 0);
    const QString mostra = nascosto ? QString(testo->size(), QChar(0x2022)) : *testo;
    const QString s = fm.elidedText(mostra, Qt::ElideLeft, dentro.width() - 4);
    if (testo->isEmpty())
        scrivi(p, dentro, segnaposto, ft, C_SEGNAPOSTO);
    else
        scrivi(p, dentro, s, ft, C_BIANCO);
    if (f)
        p.fillRect(dentro.x() + (testo->isEmpty() ? 0 : fm.horizontalAdvance(s)) + 1, r.y() + 8, 2,
                   r.height() - 16, colore(C_SCELTA));
    pezzi_.append({ id, r, P_CAMPO, {}, {}, testo, massimo, ammessi, std::move(invio) });
}

void Pannello::scheda(QPainter &p, const QString &id, const QRect &r, const QString &testo, bool scelta,
                      std::function<void()> fa)
{
    if (scelta) {
        riquadro(p, r, C_PANNELLO, 6);
        p.fillRect(r.x() + 6, r.bottom() - 2, r.width() - 12, 3, colore(C_SCELTA));
    } else if (fuoco_ == id) {
        riquadro(p, r, C_PANNELLO, 6, 120);
    }
    scrivi(p, r, testo, pfont('M', 16), scelta ? C_BIANCO : C_GRIGIO, Qt::AlignCenter);
    pezzi_.append({ id, r, P_PULSANTE, std::move(fa), {}, nullptr, 0, nullptr, {} });
}

void Pannello::scelta(QPainter &p, const QString &id, const QRect &r, const QStringList &voci, int indice,
                      std::function<void(int)> cambia)
{
    riquadro(p, r, fuoco_ == id ? C_PANNELLO_SOPRA : C_PANNELLO, 6);
    bordo(p, r, C_SPENTO, 1, 6);
    for (int v : { -1, 1 }) {
        const qreal cx = v < 0 ? r.x() + 16 : r.right() - 15, cy = r.center().y() + 0.5;
        QPainterPath f;
        f.moveTo(cx + 4 * v, cy);
        f.lineTo(cx - 3 * v, cy - 6);
        f.lineTo(cx - 3 * v, cy + 6);
        f.closeSubpath();
        p.setPen(Qt::NoPen);
        p.setBrush(colore(C_BIANCO));
        p.drawPath(f);
    }
    const int n = voci.size();
    scrivi(p, r.adjusted(30, 0, -30, 0), n ? voci[(indice % n + n) % n] : QString(), pfont('M', 15),
           C_BIANCO, Qt::AlignCenter);
    pezzi_.append({ id, r, P_SCELTA, [cambia, indice] { cambia(indice + 1); },
                    [cambia, indice](int v) { cambia(indice + v); }, nullptr, 0, nullptr, {} });
}

/* --- eventi --------------------------------------------------------- */

void Pannello::disegna_tutto(QPainter &p, int w, int h)
{
    pezzi_.clear();
    p.fillRect(0, 0, w, h, colore(C_SFONDO));
    p.setRenderHint(QPainter::Antialiasing);
    disegna(p, w, h);
    /* dove si e' con la tastiera (i campi hanno il loro bordo) */
    if (const Pezzo *f = trova(fuoco_))
        if (f->tipo != P_CAMPO)
            bordo(p, f->r.adjusted(-3, -3, 3, 3), C_SCELTA, 2, 8);
}

void Pannello::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    disegna_tutto(p, width(), height());
}

const Pannello::Pezzo *Pannello::trova(const QString &id) const
{
    if (id.isEmpty())
        return nullptr;
    for (const Pezzo &z : pezzi_)
        if (z.id == id)
            return &z;
    return nullptr;
}

void Pannello::sposta_fuoco(int verso)
{
    if (pezzi_.isEmpty())
        return;
    int i = -1;
    for (int k = 0; k < pezzi_.size(); k++)
        if (pezzi_[k].id == fuoco_)
            i = k;
    i = i < 0 ? (verso > 0 ? 0 : pezzi_.size() - 1) : (i + verso + pezzi_.size()) % pezzi_.size();
    fuoco_ = pezzi_[i].id;
    update();
}

void Pannello::tasto(int k, const QString &testo)
{
    if (k != T_ESC)
        avviso_chiusura_ = false;
    if (k == T_TAB || k == T_TAB_INDIETRO) {
        sposta_fuoco(k == T_TAB ? 1 : -1);
        return;
    }
    const Pezzo *f = trova(fuoco_);
    if (f && f->tipo == P_CAMPO) {
        QString *t = f->testo;
        if (k == T_INVIO) {
            auto invio = f->invio;
            if (invio)
                invio();
            update();
            return;
        }
        if (k == T_CANCELLA) {
            t->chop(1);
            update();
            return;
        }
        if (!testo.isEmpty() && testo.at(0).isPrint() && k != T_INVIO) {
            for (const QChar c : testo)
                if (t->size() < f->massimo &&
                    (!f->ammessi || (c.unicode() < 128 && strchr(f->ammessi, (char)c.unicode()))))
                    t->append(c);
            update();
            return;
        }
        if (k == T_SU || k == T_GIU) {
            sposta_fuoco(k == T_GIU ? 1 : -1);
            return;
        }
    } else if (f && f->tipo == P_SCELTA && (k == T_SINISTRA || k == T_DESTRA)) {
        auto freccia = f->freccia;
        freccia(k == T_DESTRA ? 1 : -1);
        update();
        return;
    } else if (f && (k == T_SPAZIO || k == T_INVIO)) {
        auto fa = f->fa;
        if (fa)
            fa();
        update();
        return;
    }
    if (tasto_libero(k)) {
        update();
        return;
    }
    if (k == T_SU || k == T_SINISTRA)
        sposta_fuoco(-1);
    else if (k == T_GIU || k == T_DESTRA)
        sposta_fuoco(1);
}

void Pannello::keyPressEvent(QKeyEvent *e)
{
    int k = T_NIENTE;
    const bool ctrl = e->modifiers() & Qt::ControlModifier;
    switch (e->key()) {
    case Qt::Key_Up: k = T_SU; break;
    case Qt::Key_Down: k = T_GIU; break;
    case Qt::Key_Left: k = T_SINISTRA; break;
    case Qt::Key_Right: k = T_DESTRA; break;
    case Qt::Key_Return:
    case Qt::Key_Enter: k = T_INVIO; break;
    case Qt::Key_Escape: k = T_ESC; break;
    case Qt::Key_Backspace: k = T_CANCELLA; break;
    case Qt::Key_Tab: k = T_TAB; break;
    case Qt::Key_Backtab: k = T_TAB_INDIETRO; break;
    case Qt::Key_Space: k = T_SPAZIO; break;
    case Qt::Key_S:
        if (ctrl)
            k = T_SALVA;
        break;
    }
    tasto(k, ctrl ? QString() : e->text());
}

/* il copione: il fuoco sul pezzo (come con Tab) e il tasto che lo usa */
void Pannello::premi(const QString &id)
{
    const Pezzo *z = trova(id);
    if (!z)
        return;
    const int tipo = z->tipo;
    fuoco_ = id;
    if (tipo == P_SCELTA)
        tasto(T_DESTRA, QString());
    else if (tipo != P_CAMPO)
        tasto(T_SPAZIO, QStringLiteral(" "));
    update();
}

void Pannello::sorveglia(const QString &cartella)
{
    if (in_prova)
        return;
    if (inotify_ < 0) {
        inotify_ = inotify_init1(IN_NONBLOCK | IN_CLOEXEC);
        if (inotify_ < 0)
            return;
        auto *n = new QSocketNotifier(inotify_, QSocketNotifier::Read, this);
        QObject::connect(n, &QSocketNotifier::activated, this, [this] {
            alignas(struct inotify_event) char b[4096];
            ssize_t len;
            while ((len = read(inotify_, b, sizeof(b))) > 0) {
                for (char *q = b; q < b + len;) {
                    auto *ev = (struct inotify_event *)q;
                    for (const auto &c : sorvegliate_)
                        if (c.first == ev->wd && ev->len)
                            cambiato(c.second + QLatin1Char('/') + QString::fromLocal8Bit(ev->name));
                    q += sizeof(struct inotify_event) + ev->len;
                }
            }
            update();
        });
    }
    /* la cartella puo' non esserci ancora: niente di male */
    const int wd = inotify_add_watch(inotify_, cartella.toLocal8Bit().constData(),
                                     IN_CLOSE_WRITE | IN_MOVED_TO | IN_DELETE);
    if (wd >= 0)
        sorvegliate_.append({ wd, cartella });
}

void Pannello::chiudi()
{
    if (in_prova)
        printf("(la finestra si chiude)\n");
    else
        QCoreApplication::quit();
}

void Pannello::chiedi_chiusura(bool modificata)
{
    if (modificata && !avviso_chiusura_) {
        avviso_chiusura_ = true;
        messaggio(T("Modifiche non salvate: Esc o Chiudi di nuovo per uscire senza salvare"), C_ARANCIO);
        return;
    }
    chiudi();
}

/* --- prova sul PC --------------------------------------------------- */

void Pannello::foto(const QString &file)
{
    QImage img(800, 448, QImage::Format_RGB32);
    {
        QPainter p(&img);
        disegna_tutto(p, 800, 448);
    }
    img.convertToFormat(QImage::Format_RGB16).save(file);
    printf("%s\n", file.toLocal8Bit().constData());
}

static void attendi(int ms)
{
    QEventLoop l;
    QTimer::singleShot(ms, &l, &QEventLoop::quit);
    l.exec();
}

int Pannello::prova(const QString &copione, const QString &cartella)
{
    QFile f(copione);
    if (!f.open(QIODevice::ReadOnly)) {
        fprintf(stderr, "non trovo il copione %s\n", copione.toLocal8Bit().constData());
        return 1;
    }
    static const struct {
        const char *nome;
        int tasto;
        const char *testo;
    } tasti[] = {
        { "Invio", T_INVIO, "\r" }, { "Esc", T_ESC, "\x1b" }, { "Tab", T_TAB, "\t" },
        { "TabIndietro", T_TAB_INDIETRO, "" }, { "Spazio", T_SPAZIO, " " },
        { "Cancella", T_CANCELLA, "\b" }, { "Su", T_SU, "" }, { "Giu", T_GIU, "" },
        { "Sinistra", T_SINISTRA, "" }, { "Destra", T_DESTRA, "" }, { "CtrlS", T_SALVA, "" },
    };
    int errori = 0, n_foto = 0;
    const QString base = QString::fromLocal8Bit(qgetenv("HOMETERMINAL_PROVA_NOME"));
    for (const QString &riga : QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'))) {
        const QString r = riga.trimmed();
        if (r.isEmpty() || r.startsWith(QLatin1Char('#')))
            continue;
        /* i pezzi di adesso */
        {
            QImage img(800, 448, QImage::Format_RGB32);
            QPainter p(&img);
            disegna_tutto(p, 800, 448);
        }
        const QString cmd = r.section(QLatin1Char(' '), 0, 0), resto = r.section(QLatin1Char(' '), 1);
        if (cmd == QLatin1String("premi")) {
            if (!trova(resto)) {
                printf("NO   premi: il pezzo \"%s\" non c'e'\n", resto.toLocal8Bit().constData());
                errori++;
                continue;
            }
            premi(resto);
        } else if (cmd == QLatin1String("scrivi")) {
            for (const QChar c : resto)
                tasto(c == QLatin1Char(' ') ? T_SPAZIO : T_NIENTE, QString(c));
        } else if (cmd == QLatin1String("tasto")) {
            bool trovato = false;
            for (const auto &t : tasti)
                if (resto == QLatin1String(t.nome)) {
                    tasto(t.tasto, QString::fromLatin1(t.testo));
                    trovato = true;
                }
            if (!trovato) {
                printf("NO   tasto sconosciuto: %s\n", resto.toLocal8Bit().constData());
                errori++;
            }
        } else if (cmd == QLatin1String("foto")) {
            foto(QStringLiteral("%1/%2-%3-%4.png").arg(cartella, base).arg(++n_foto, 2, 10, QLatin1Char('0')).arg(resto));
        } else if (cmd == QLatin1String("attendi")) {
            attendi(resto.toInt());
        } else if (cmd == QLatin1String("contiene") || cmd == QLatin1String("manca")) {
            const QString file = resto.section(QLatin1Char(' '), 0, 0), testo = resto.section(QLatin1Char(' '), 1);
            QFile g(percorso(file.toLocal8Bit().constData()));
            const bool c = g.open(QIODevice::ReadOnly) && QString::fromUtf8(g.readAll()).contains(testo);
            const bool ok = cmd == QLatin1String("contiene") ? c : !c;
            printf("%s %s %s \"%s\"\n", ok ? "OK  " : "NO  ", cmd.toLocal8Bit().constData(),
                   file.toLocal8Bit().constData(), testo.toLocal8Bit().constData());
            if (!ok)
                errori++;
        } else if (cmd == QLatin1String("esito")) {
            /* finge lo script applica: scrive l'esito e lo fa sapere */
            const QString nome = resto.section(QLatin1Char(' '), 0, 0);
            QFile g(percorso("/run/servizi/") + nome + T(".stato"));
            if (g.open(QIODevice::WriteOnly))
                g.write(QStringLiteral("esito=%1\nmessaggio=%2\nquando=%3\n")
                            .arg(resto.section(QLatin1Char(' '), 1, 1), resto.section(QLatin1Char(' '), 2))
                            .arg(time(nullptr))
                            .toUtf8());
            g.close();
            cambiato(g.fileName());
        } else if (cmd == QLatin1String("eco")) {
            printf("--   %s\n", resto.toLocal8Bit().constData());
        } else {
            printf("NO   riga sconosciuta: %s\n", r.toLocal8Bit().constData());
            errori++;
        }
    }
    printf(errori ? "%d controlli NON riusciti\n" : "tutti i controlli OK\n", errori);
    return errori;
}

/* --- inizio --------------------------------------------------------- */

int pannello_main(int argc, char **argv, const char *nome, std::function<Pannello *()> crea)
{
    const QByteArray copione = qgetenv("HOMETERMINAL_PROVA");
    in_prova = !copione.isEmpty();
    if (in_prova) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
        qputenv("HOMETERMINAL_PROVA_NOME", nome);
    } else {
        if (!getenv("WAYLAND_DISPLAY") && !getenv("WAYLAND_SOCKET")) {
            fprintf(stderr, "%s: va aperto dalla scrivania (modalita' PC)\n", nome);
            return 1;
        }
        qputenv("QT_QPA_PLATFORM", "wayland");
        /* niente barra del titolo disegnata da Qt: la finestra e'
         * massimizzata e ha il suo pulsante Chiudi */
        qputenv("QT_WAYLAND_DISABLE_WINDOWDECORATION", "1");
    }

    /* SIGINT e SIGTERM dal signalfd, bloccati prima dei thread di Qt */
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

    const QByteArray cartella = qgetenv("HOMETERMINAL_FONT");
    const QString f = QString::fromLocal8Bit(cartella.isEmpty() ? QByteArray("/usr/share/fonts/truetype") : cartella);
    for (const char *peso : { "Regular", "Medium" }) {
        const int id = QFontDatabase::addApplicationFont(f + T("/Roboto-") + QLatin1String(peso) + T(".ttf"));
        if (id < 0)
            fprintf(stderr, "%s: font Roboto-%s non trovato in %s\n", nome, peso, f.toLocal8Bit().constData());
        else if (!QFontDatabase::applicationFontFamilies(id).isEmpty())
            famiglia = QFontDatabase::applicationFontFamilies(id).first();
    }

    Pannello *w = crea();
    if (in_prova) {
        const QByteArray foto = qgetenv("HOMETERMINAL_PROVA_FOTO");
        const int e = w->prova(QString::fromLocal8Bit(copione), QString::fromLocal8Bit(foto.isEmpty() ? QByteArray(".") : foto));
        delete w;
        return e;
    }
    w->resize(800, 448);
    w->showMaximized();
    const int e = app.exec();
    delete w;
    return e;
}
