/*
 * dispositivi - archivio del monitor e produttori (vedi dispositivi.h).
 */
#include <QFile>
#include <algorithm>
#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

#include "dispositivi.h"
#include "pannello.h"

#define T(s) QStringLiteral(s)

static quint32 ip_numero(const QString &ip)
{
    struct in_addr a;
    return inet_pton(AF_INET, ip.toLatin1().constData(), &a) == 1 ? ntohl(a.s_addr) : 0;
}

QVector<Dispositivo> leggi_dispositivi()
{
    QVector<Dispositivo> v;
    QFile f(percorso("/var/lib/monitor/dispositivi"));
    if (!f.open(QIODevice::ReadOnly))
        return v;
    for (const QString &r : QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'))) {
        if (r.isEmpty() || r.startsWith(QLatin1Char('#')))
            continue;
        const QStringList c = r.split(QLatin1Char('\t'));
        if (c.size() < 6)
            continue;
        Dispositivo d;
        d.mac = c[0];
        d.ip = c[1];
        d.primo = c[2].toLongLong();
        d.ultimo = c[3].toLongLong();
        d.presente = c[4] == QLatin1String("1");
        d.nuovo = c[5] == QLatin1String("1");
        d.nome = c.size() > 6 ? c[6] : QString();
        v.append(d);
    }
    std::sort(v.begin(), v.end(),
              [](const Dispositivo &a, const Dispositivo &b) { return ip_numero(a.ip) < ip_numero(b.ip); });
    return v;
}

StatoMonitor leggi_stato_monitor()
{
    StatoMonitor s;
    QFile f(percorso("/run/monitor/stato"));
    if (!f.open(QIODevice::ReadOnly))
        return s;
    for (const QString &r : QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'))) {
        const QString k = r.section(QLatin1Char('='), 0, 0), v = r.section(QLatin1Char('='), 1);
        if (k == QLatin1String("scansione"))
            s.scansione = v.toLongLong();
        else if (k == QLatin1String("presenti"))
            s.presenti = v.toInt();
        else if (k == QLatin1String("totale"))
            s.totale = v.toInt();
        else if (k == QLatin1String("intervallo"))
            s.intervallo = v.toInt();
        else if (k == QLatin1String("durata_ms"))
            s.durata_ms = v.toLong();
        else if (k == QLatin1String("interfaccia"))
            s.interfaccia = v;
        else if (k == QLatin1String("rete"))
            s.rete = v;
        else if (k == QLatin1String("errore"))
            s.errore = v;
    }
    return s;
}

QString richiesta_monitor(const char *cosa)
{
    const QByteArray f = percorso("/run/monitor/richiesta").toLocal8Bit();
    const int fd = open(f.constData(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0664);
    if (fd < 0)
        return QString::fromLocal8Bit(strerror(errno));
    const ssize_t n = (ssize_t)strlen(cosa);
    const bool ok = write(fd, cosa, (size_t)n) == n;
    close(fd);
    return ok ? QString() : T("scrittura non riuscita");
}

/* --- produttori ------------------------------------------------------ */

/* Il file di nmap ha righe "AABBCC Nome" (prefissi di 24 bit) e qualche
 * prefisso piu' lungo, non in ordine: si tengono solo quelli di 24 bit,
 * in un indice ordinato (prefisso, posizione del nome nel file). */
struct Voce {
    quint32 prefisso;
    quint32 inizio, lunghezza;
};

QString produttore(const QString &mac)
{
    static const char *dati = nullptr;
    static std::vector<Voce> indice;
    static bool caricato = false;
    if (!caricato) {
        caricato = true;
        const QByteArray f = percorso("/usr/share/nmap/nmap-mac-prefixes").toLocal8Bit();
        const int fd = open(f.constData(), O_RDONLY | O_CLOEXEC);
        struct stat st;
        if (fd >= 0 && fstat(fd, &st) == 0 && st.st_size > 0) {
            void *m = mmap(nullptr, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
            if (m != MAP_FAILED) {
                dati = (const char *)m;
                const char *p = dati, *fine = dati + st.st_size;
                while (p < fine) {
                    const char *a_capo = (const char *)memchr(p, '\n', (size_t)(fine - p));
                    if (!a_capo)
                        a_capo = fine;
                    if (a_capo - p > 7 && p[0] != '#' && p[6] == ' ') {
                        char h[7];
                        memcpy(h, p, 6);
                        h[6] = '\0';
                        char *e;
                        const unsigned long v = strtoul(h, &e, 16);
                        if (*e == '\0')
                            indice.push_back({ (quint32)v, (quint32)(p + 7 - dati), (quint32)(a_capo - p - 7) });
                    }
                    p = a_capo + 1;
                }
                std::sort(indice.begin(), indice.end(),
                          [](const Voce &a, const Voce &b) { return a.prefisso < b.prefisso; });
            }
        }
        if (fd >= 0)
            close(fd);
    }
    if (!dati || mac.size() < 8)
        return QString();
    QString h = mac.left(8);
    h.remove(QLatin1Char(':'));
    bool ok;
    const quint32 v = h.toUInt(&ok, 16);
    if (!ok)
        return QString();
    auto i = std::lower_bound(indice.begin(), indice.end(), v,
                              [](const Voce &a, quint32 x) { return a.prefisso < x; });
    if (i == indice.end() || i->prefisso != v)
        return QString();
    return QString::fromUtf8(dati + i->inizio, (int)i->lunghezza).trimmed();
}

QString quando(qint64 t)
{
    if (t <= 0)
        return T("mai");
    const qint64 ora = time(nullptr), d = ora - t;
    if (d < 120)
        return T("adesso");
    struct tm a, b;
    const time_t tt = (time_t)t, oo = (time_t)ora;
    localtime_r(&tt, &a);
    localtime_r(&oo, &b);
    char s[16];
    strftime(s, sizeof(s), "%H:%M", &a);
    if (a.tm_yday == b.tm_yday && a.tm_year == b.tm_year)
        return T("alle ") + QLatin1String(s);
    const int giorni = (int)((d + 43200) / 86400);
    if (giorni <= 1)
        return T("ieri alle ") + QLatin1String(s);
    return T("%1 giorni fa").arg(giorni);
}
