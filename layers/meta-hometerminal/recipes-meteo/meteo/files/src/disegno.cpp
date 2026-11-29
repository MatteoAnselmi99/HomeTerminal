/*
 * meteo - pezzi comuni dell'interfaccia (vedi disegno.h).
 *
 * Lo schermo e' quasi sempre fermo: si ridisegna tutto solo quando
 * arrivano dati nuovi (ogni 30 minuti), quando cambia il minuto
 * dell'orologio o la riga di stato. Gli effetti costosi (ombre sfocate)
 * si calcolano una volta per misura e restano in memoria.
 */
#include <QFontDatabase>
#include <QFontMetrics>
#include <QHash>
#include <QImage>
#include <QLinearGradient>
#include <QPainterPath>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <vector>

#include "disegno.h"

static QString cartella_risorse = QStringLiteral("/usr/share/meteo");
static QString famiglia = QStringLiteral("Roboto");

static QColor colore(QRgb c, int opa = 255)
{
    QColor q = QColor::fromRgb(c);
    q.setAlpha(opa);
    return q;
}

void ui_inizia(const char *risorse, const char *font)
{
    if (risorse)
        cartella_risorse = QString::fromLocal8Bit(risorse);
    const QString f = QString::fromLocal8Bit(font ? font : "/usr/share/fonts/truetype");
    for (const char *peso : { "Light", "Regular", "Medium" }) {
        int id = QFontDatabase::addApplicationFont(f + QStringLiteral("/Roboto-") +
                                                   QLatin1String(peso) + QStringLiteral(".ttf"));
        if (id < 0)
            fprintf(stderr, "meteo: font Roboto-%s non trovato in %s\n", peso,
                    f.toLocal8Bit().constData());
        else if (!QFontDatabase::applicationFontFamilies(id).isEmpty())
            famiglia = QFontDatabase::applicationFontFamilies(id).first();
    }
}

/* --- font e immagini ----------------------------------------------- */

const QFont &ui_font(char peso, int px)
{
    static std::map<int, QFont> font;       /* riferimenti stabili */
    const int chiave = peso * 1000 + px;
    auto i = font.find(chiave);
    if (i != font.end())
        return i->second;
    QFont f(famiglia);
    f.setPixelSize(px);
    f.setWeight(peso == 'L' ? QFont::Light : peso == 'M' ? QFont::Medium : QFont::Normal);
    return font.emplace(chiave, f).first->second;
}

static QImage immagine(const QString &nome)
{
    static QHash<QString, QImage> cache;
    auto i = cache.constFind(nome);
    if (i != cache.constEnd())
        return *i;
    QImage img(cartella_risorse + QLatin1Char('/') + nome + QStringLiteral(".png"));
    if (img.isNull())
        fprintf(stderr, "meteo: immagine %s.png non trovata\n", nome.toLocal8Bit().constData());
    else
        img = img.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    cache.insert(nome, img);
    return img;
}

void ui_immagine(QPainter &p, const QString &nome, int x, int y)
{
    p.drawImage(x, y, immagine(nome));
}

void ui_icona(QPainter &p, int codice, int giorno, int px, int x, int y)
{
    ui_immagine(p, QStringLiteral("meteo-%1-%2").arg(QLatin1String(meteo_icona(codice, giorno))).arg(px),
                x, y);
}

void ui_sfondo(QPainter &p, const Tema &t)
{
    p.fillRect(0, 0, UI_L, UI_A, Qt::black);
    ui_immagine(p, QStringLiteral("sfondo-") + QLatin1String(t.nome), 0, 0);
}

/* --- ombre --------------------------------------------------------- */

/* sfocatura a scatola, tre passate per verso: quasi una gaussiana */
static void sfoca(QImage &img, int r)
{
    const int w = img.width(), h = img.height(), n = 2 * r + 1;
    std::vector<int> v((size_t)std::max(w, h));
    for (int passata = 0; passata < 3; passata++) {
        for (int y = 0; y < h; y++) {
            uchar *s = img.scanLine(y);
            for (int x = 0; x < w; x++)
                v[(size_t)x] = s[x];
            int somma = 0;
            for (int x = -r; x <= r; x++)
                somma += v[(size_t)std::clamp(x, 0, w - 1)];
            for (int x = 0; x < w; x++) {
                s[x] = (uchar)(somma / n);
                somma += v[(size_t)std::min(x + r + 1, w - 1)] - v[(size_t)std::max(x - r, 0)];
            }
        }
        for (int x = 0; x < w; x++) {
            for (int y = 0; y < h; y++)
                v[(size_t)y] = img.scanLine(y)[x];
            int somma = 0;
            for (int y = -r; y <= r; y++)
                somma += v[(size_t)std::clamp(y, 0, h - 1)];
            for (int y = 0; y < h; y++) {
                img.scanLine(y)[x] = (uchar)(somma / n);
                somma += v[(size_t)std::min(y + r + 1, h - 1)] - v[(size_t)std::max(y - r, 0)];
            }
        }
    }
}

/* L'ombra (o l'alone) di un pannello w x h: il rettangolo arrotondato
 * allargato di spread, sfocato su "larghezza" pixel, nel colore e
 * nell'opacita' chiesti. In memoria per misura e colore. */
static QImage ombra(int w, int h, int raggio, int larghezza, int spread, QRgb c, int opa)
{
    static QHash<QString, QImage> cache;
    const QString chiave = QStringLiteral("%1,%2,%3,%4,%5,%6,%7")
                               .arg(w).arg(h).arg(raggio).arg(larghezza).arg(spread).arg(c).arg(opa);
    auto i = cache.constFind(chiave);
    if (i != cache.constEnd())
        return *i;
    const int m = larghezza;
    QImage maschera(w + 2 * (spread + m), h + 2 * (spread + m), QImage::Format_Alpha8);
    maschera.fill(0);
    {
        QPainter q(&maschera);
        q.setRenderHint(QPainter::Antialiasing);
        q.setPen(Qt::NoPen);
        q.setBrush(Qt::black);
        const qreal r = (raggio == CERCHIO ? std::min(w, h) / 2.0 : raggio) + spread;
        q.drawRoundedRect(QRectF(m, m, w + 2 * spread, h + 2 * spread), r, r);
    }
    sfoca(maschera, std::max(1, larghezza / 4));
    QImage img(maschera.size(), QImage::Format_ARGB32_Premultiplied);
    img.fill(colore(c, opa));
    {
        QPainter q(&img);
        q.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        q.drawImage(0, 0, maschera);
    }
    cache.insert(chiave, img);
    return img;
}

static void disegna_ombra(QPainter &p, int x, int y, int w, int h, int raggio, int larghezza,
                          int spread, int dy, QRgb c, int opa)
{
    p.drawImage(x - spread - larghezza, y - spread - larghezza + dy,
                ombra(w, h, raggio, larghezza, spread, c, opa));
}

/* --- pannelli ------------------------------------------------------ */

Pannello::Pannello(QPainter &p, const Tema &t, int x, int y, int w, int h, int raggio,
                   const Alone *a)
    : p_(p)
{
    const qreal r = raggio == CERCHIO ? std::min(w, h) / 2.0 : raggio;
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);

    if (a && a->alone_px > 0)
        disegna_ombra(p, x, y, w, h, raggio, a->alone_px, 2, 0, a->colore, 220);
    else if (t.ombra_opa > 0)
        disegna_ombra(p, x, y, w, h, raggio, 26, 0, 6, 0x001428, t.ombra_opa);

    QPainterPath forma;
    forma.addRoundedRect(QRectF(x, y, w, h), r, r);
    p.setPen(Qt::NoPen);

    /* il vetro: il fondo sfocato, nella posizione del fondo vero, cosi'
     * dal pannello si vede "lo stesso" paesaggio, sfocato */
    p.setBrush(QBrush(immagine(QStringLiteral("vetro-") + QLatin1String(t.nome))));
    p.drawPath(forma);
    p.setBrush(colore(t.tinta, t.tinta_opa));
    p.drawPath(forma);

    /* il riflesso: bianco in alto, sfuma a meta' pannello */
    QPainterPath alto;
    alto.addRect(x, y, w, h * 45 / 100);
    QLinearGradient g(0, y, 0, y + h * 45 / 100);
    g.setColorAt(0, colore(0xffffff, t.lucido_opa));
    g.setColorAt(1, colore(0xffffff, 0));
    p.setBrush(g);
    p.drawPath(forma.intersected(alto));

    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(colore(t.bordo, t.bordo_opa), 1));
    p.drawRoundedRect(QRectF(x + 0.5, y + 0.5, w - 1, h - 1), r - 0.5, r - 0.5);

    if (a) {
        if (a->luce_opa > 0) {
            p.setPen(Qt::NoPen);
            p.setBrush(colore(0xffffff, a->luce_opa));
            p.drawPath(forma);
        }
        if (a->bordo_px > 0) {
            const qreal b = a->bordo_px / 2.0;
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(colore(a->colore), a->bordo_px));
            p.drawRoundedRect(QRectF(x + b, y + b, w - 2 * b, h - 2 * b), r - b, r - b);
        }
    }

    p.translate(x, y);
    p.setClipRect(0, 0, w, h, Qt::IntersectClip);
}

Pannello::~Pannello()
{
    p_.restore();
}

/* --- testi e forme ------------------------------------------------- */

void ui_testo(QPainter &p, const QString &s, const QFont &f, QRgb c, int x, int y, int w,
              Allinea a)
{
    if (s.isEmpty())
        return;
    p.setFont(f);
    p.setPen(colore(c));
    if (w > 0) {
        const int h = a == CENTRO ? Qt::AlignHCenter : a == DESTRA ? Qt::AlignRight : Qt::AlignLeft;
        p.drawText(QRect(x, y, w, 1000), Qt::AlignTop | Qt::TextWordWrap | h, s);
    } else {
        p.drawText(QRect(x, y, 4000, 1000), Qt::AlignTop | Qt::AlignLeft, s);
    }
}

int ui_larghezza(const QFont &f, const QString &s)
{
    return QFontMetrics(f).horizontalAdvance(s);
}

void ui_rettangolo(QPainter &p, int x, int y, int w, int h, QRgb c, int opa, int raggio)
{
    const qreal r = raggio == CERCHIO ? std::min(w, h) / 2.0 : raggio;
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(colore(c, opa));
    if (r > 0)
        p.drawRoundedRect(QRectF(x, y, w, h), r, r);
    else
        p.drawRect(x, y, w, h);
    p.restore();
}

/* un cerchio pieno con il bordo bianco di 2 px (i punti sui grafici) */
static void punto(QPainter &p, int x, int y, int d, QRgb c)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(Qt::white, 2));
    p.setBrush(colore(c));
    p.drawEllipse(QRectF(x + 1, y + 1, d - 2, d - 2));
    p.restore();
}

/* --- formattazione ------------------------------------------------- */

static const QString TRATTINO = QStringLiteral("—");

QString ui_gradi(double v)
{
    if (v == METEO_ND)
        return TRATTINO;
    long g = lround(v);
    return QString::number(g == 0 ? 0L : g) + QStringLiteral("°");
}

QString ui_num(double v, int decimali, const char *unita)
{
    if (v == METEO_ND)
        return TRATTINO;
    char b[48];
    snprintf(b, sizeof(b), "%.*f%s", decimali, v, unita ? unita : "");
    for (char *c = b; *c; c++)
        if (*c == '.')
            *c = ',';
    return QString::fromUtf8(b);
}

QString ui_ora(time_t t)
{
    if (!t)
        return TRATTINO;
    char b[16];
    struct tm tm;
    localtime_r(&t, &tm);
    strftime(b, sizeof(b), "%H:%M", &tm);
    return QString::fromLatin1(b);
}

QString ui_durata(double s)
{
    if (s == METEO_ND || s < 0)
        return TRATTINO;
    int min = (int)lround(s / 60.0);
    char b[32];
    snprintf(b, sizeof(b), "%d h %02d min", min / 60, min % 60);
    return QString::fromLatin1(b);
}

QString ui_luna()
{
    double illum;
    const char *nome;
    meteo_luna(ui_adesso(), &illum, &nome);
    return QStringLiteral("%1 · %2%").arg(QLatin1String(nome)).arg(lround(illum * 100));
}

/* --- orologio e stato ---------------------------------------------- */

static time_t adesso_finto;
static QString stato_testo;

time_t ui_adesso()
{
    return adesso_finto ? adesso_finto : time(nullptr);
}

void ui_finto_adesso(time_t t)
{
    adesso_finto = t;
}

QString ui_orologio(char formato)
{
    char b[64];
    time_t ora = ui_adesso();
    struct tm tm;
    localtime_r(&ora, &tm);
    if (formato == 'O')
        strftime(b, sizeof(b), "%H:%M", &tm);
    else if (formato == 'd')
        snprintf(b, sizeof(b), "%s %d %.3s", meteo_giorno_settimana(ora, 1), tm.tm_mday,
                 meteo_mese(ora));
    else
        snprintf(b, sizeof(b), "%s %d %s", meteo_giorno_settimana(ora, 0), tm.tm_mday,
                 meteo_mese(ora));
    return QString::fromUtf8(b);
}

void ui_stato_imposta(const QString &s)
{
    stato_testo = s;
}

const QString &ui_stato()
{
    return stato_testo;
}

/* --- blocchi ------------------------------------------------------- */

void ui_grafico_ore(QPainter &p, const Tema &t, const meteo_t *m, int x, int y, int w, int h,
                    int n, int icone_ogni)
{
    if (!m->valido || m->n_ore < 2) {
        ui_testo(p, QStringLiteral("Previsioni orarie in arrivo"), ui_font('R', 16), t.testo2, x,
                 y + h / 2 - 10, w, CENTRO);
        return;
    }
    if (n > m->n_ore)
        n = m->n_ore;
    int passo = n > 12 ? 3 : 2;           /* ogni quante ore le scritte */
    int col = w / n;
    int x0 = x + (w - col * n) / 2;
    int alto_icone = icone_ogni ? 28 : 0;
    int y_temp = y + alto_icone;
    int y_linea0 = y_temp + 20;
    int y_ore = y + h - 16;
    int y_linea1 = y_ore - 6;
    int area = y_linea1 - y_linea0;

    double tmin = 1e9, tmax = -1e9;
    for (int i = 0; i < n; i++) {
        if (m->ore[i].temp == METEO_ND)
            continue;
        tmin = fmin(tmin, m->ore[i].temp);
        tmax = fmax(tmax, m->ore[i].temp);
    }
    if (tmax - tmin < 2) {
        tmax += 1;
        tmin -= 1;
    }

    /* barre della pioggia, dietro alla linea */
    int alt_barre = area * 55 / 100;
    for (int i = 0; i < n; i++) {
        double prob = m->ore[i].prob;
        if (prob == METEO_ND || prob < 1)
            continue;
        int hb = (int)lround(prob / 100.0 * alt_barre);
        if (hb < 2)
            hb = 2;
        ui_rettangolo(p, x0 + col * i + 2, y_linea1 - hb, col - 4, hb, t.pioggia, 150, 3);
    }

    /* linea della temperatura */
    QPolygonF linea;
    for (int i = 0; i < n; i++) {
        double v = m->ore[i].temp == METEO_ND ? tmin : m->ore[i].temp;
        linea << QPointF(x0 + col * i + col / 2,
                         y_linea0 + 6 + (tmax - v) / (tmax - tmin) * (area * 70 / 100 - 6));
    }
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(colore(t.accento), 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPolyline(linea);
    p.restore();

    for (int i = 0; i < n; i += passo) {
        int cx = x0 + col * i + col / 2;
        punto(p, cx - 4, (int)linea[i].y() - 4, 8, t.accento);
        ui_testo(p, ui_gradi(m->ore[i].temp), ui_font('M', 15), t.testo, cx - 24, y_temp, 48, CENTRO);
        ui_testo(p, i == 0 ? QStringLiteral("Ora") : QStringLiteral("%1").arg(m->ore[i].ora, 2, 10, QLatin1Char('0')),
                 ui_font('R', 13), t.testo2, cx - 24, y_ore, 48, CENTRO);
        if (icone_ogni)
            ui_icona(p, m->ore[i].codice, m->ore[i].giorno, 24, cx - 12, y);
    }
}

void ui_giorni_colonne(QPainter &p, const Tema &t, const meteo_t *m, int x, int y, int w,
                       int h, int n, int icona_px)
{
    if (!m->valido) {
        ui_testo(p, QStringLiteral("Previsioni in arrivo"), ui_font('R', 16), t.testo2, x,
                 y + h / 2 - 10, w, CENTRO);
        return;
    }
    if (n > m->n_giorni)
        n = m->n_giorni;
    int col = w / n;
    int yi = y + 22;
    int yt = yi + icona_px + 2;
    for (int i = 0; i < n; i++) {
        const meteo_giorno_t *g = &m->giorni[i];
        int cx = x + col * i;
        if (i > 0)
            ui_rettangolo(p, cx, y + 6, 1, h - 12, t.testo2, 60, 0);
        ui_testo(p, i == 0 ? QStringLiteral("Oggi") : QString::fromUtf8(meteo_giorno_settimana(g->data, 1)),
                 ui_font('M', 15), t.testo2, cx, y, col, CENTRO);
        ui_icona(p, g->codice, 1, icona_px, cx + (col - icona_px) / 2, yi);
        /* "max  min": la massima nel colore del testo, la minima piu' tenue */
        const QFont &f = ui_font('M', 18);
        const QString max = ui_gradi(g->tmax) + QStringLiteral("  "), min = ui_gradi(g->tmin);
        int lm = ui_larghezza(f, max), x1 = cx + (col - lm - ui_larghezza(f, min)) / 2;
        ui_testo(p, max, f, t.testo, x1, yt);
        ui_testo(p, min, f, t.testo2, x1 + lm, yt);
        if (yt + 24 + 16 <= y + h)
            ui_testo(p, ui_num(g->prob, 0, "%"), ui_font('R', 14), t.pioggia, cx, yt + 24, col,
                     CENTRO);
    }
}

void ui_giorni_righe(QPainter &p, const Tema &t, const meteo_t *m, int x, int y, int w,
                     int h, int n)
{
    if (!m->valido) {
        ui_testo(p, QStringLiteral("Previsioni in arrivo"), ui_font('R', 16), t.testo2, x,
                 y + h / 2 - 10, w, CENTRO);
        return;
    }
    if (n > m->n_giorni)
        n = m->n_giorni;
    double sett_min = 1e9, sett_max = -1e9;
    for (int i = 0; i < n; i++) {
        if (m->giorni[i].tmin != METEO_ND)
            sett_min = fmin(sett_min, m->giorni[i].tmin);
        if (m->giorni[i].tmax != METEO_ND)
            sett_max = fmax(sett_max, m->giorni[i].tmax);
    }
    if (sett_max - sett_min < 1)
        sett_max = sett_min + 1;

    int riga = h / n;
    int xb0 = x + 158, xb1 = x + w - 42;
    for (int i = 0; i < n; i++) {
        const meteo_giorno_t *g = &m->giorni[i];
        int ry = y + riga * i;
        int ty = ry + (riga - 18) / 2;
        ui_testo(p, i == 0 ? QStringLiteral("Oggi") : QString::fromUtf8(meteo_giorno_settimana(g->data, 1)),
                 ui_font('M', 15), t.testo, x, ty);
        ui_icona(p, g->codice, 1, 24, x + 44, ry + (riga - 24) / 2);
        ui_testo(p, ui_num(g->prob, 0, "%"), ui_font('R', 13), t.pioggia, x + 72, ty + 1, 40, DESTRA);
        ui_testo(p, ui_gradi(g->tmin), ui_font('R', 15), t.testo2, x + 112, ty, 40, DESTRA);
        int by = ry + riga / 2 - 3;
        ui_rettangolo(p, xb0, by, xb1 - xb0, 6, t.testo2, 70, 3);
        if (g->tmin != METEO_ND && g->tmax != METEO_ND) {
            int a = xb0 + (int)((g->tmin - sett_min) / (sett_max - sett_min) * (xb1 - xb0));
            int z = xb0 + (int)((g->tmax - sett_min) / (sett_max - sett_min) * (xb1 - xb0));
            if (z - a < 6)
                z = a + 6;
            QLinearGradient gr(a, 0, z, 0);
            gr.setColorAt(0, colore(0x3fb8ff));
            gr.setColorAt(1, colore(0xffa53a));
            p.save();
            p.setRenderHint(QPainter::Antialiasing);
            p.setPen(Qt::NoPen);
            p.setBrush(gr);
            p.drawRoundedRect(QRectF(a, by, z - a, 6), 3, 3);
            p.restore();
        }
        ui_testo(p, ui_gradi(g->tmax), ui_font('M', 15), t.testo, x + w - 38, ty, 38, DESTRA);
    }
}

void ui_bussola(QPainter &p, const Tema &t, const meteo_t *m, int cx, int cy, int r)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(colore(t.testo2, 140), 2));
    p.setBrush(colore(0xffffff, 40));
    p.drawEllipse(QRectF(cx - r + 1, cy - r + 1, 2 * r - 2, 2 * r - 2));
    p.restore();

    static const char *punti[4] = { "N", "E", "S", "O" };
    const QFont &f = ui_font('M', r >= 50 ? 14 : 12);
    int d = r - (r >= 50 ? 13 : 10);
    for (int k = 0; k < 4; k++) {
        double a = k * M_PI / 2;
        int px = cx + (int)lround(d * sin(a));
        int py = cy - (int)lround(d * cos(a));
        ui_testo(p, QLatin1String(punti[k]), f, k == 0 ? t.accento : t.testo2, px - 10, py - 8, 20,
                 CENTRO);
    }
    if (!m->valido || m->vento_dir == METEO_ND)
        return;
    int lato = r >= 50 ? 64 : 40;
    /* la direzione e' da dove viene il vento: la freccia va dove soffia */
    p.save();
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.translate(cx, cy);
    p.rotate(fmod(m->vento_dir + 180.0, 360.0));
    p.drawImage(-lato / 2, -lato / 2, immagine(QStringLiteral("freccia-%1").arg(lato)));
    p.restore();
}

void ui_arco_sole(QPainter &p, const Tema &t, const meteo_t *m, int x, int y, int w, int h)
{
    if (!m->valido || !m->giorni[0].alba) {
        ui_testo(p, QStringLiteral("Alba e tramonto in arrivo"), ui_font('R', 14), t.testo2, x, y, w,
                 CENTRO);
        return;
    }
    const meteo_giorno_t *g = &m->giorni[0];
    int d = w - 60;
    if (d > 2 * (h - 34))
        d = 2 * (h - 34);
    int ax = x + (w - d) / 2, ay = y + 4;
    int cx = ax + d / 2, cy = ay + d / 2;

    time_t ora = ui_adesso();
    double frazione = (double)(ora - g->alba) / (double)(g->tramonto - g->alba);
    if (frazione < 0)
        frazione = 0;
    if (frazione > 1)
        frazione = 1;

    /* mezzo cerchio in alto, da sinistra (alba) a destra (tramonto); la
     * parte gia' percorsa dal sole in arancio */
    const QRectF arco(ax + 2, ay + 2, d - 4, d - 4);
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(colore(t.testo2, 110), 4, Qt::SolidLine, Qt::RoundCap));
    p.drawArc(arco, 180 * 16, -180 * 16);
    if (frazione > 0) {
        p.setPen(QPen(colore(0xffa52a), 4, Qt::SolidLine, Qt::RoundCap));
        p.drawArc(arco, 180 * 16, -(int)lround(frazione * 180 * 16));
    }
    p.restore();

    if (ora > g->alba && ora < g->tramonto) {
        double a = M_PI * (1.0 + frazione);
        int sx = cx + (int)lround((d / 2 - 2) * cos(a));
        int sy = cy + (int)lround((d / 2 - 2) * sin(a));
        ui_icona(p, 0, 1, 24, sx - 12, sy - 12);
    } else {
        ui_icona(p, 0, 0, 24, cx - 12, cy - 30);
    }

    ui_testo(p, ui_ora(g->alba), ui_font('M', 15), t.testo, x, cy - 2, 60, CENTRO);
    ui_testo(p, QStringLiteral("alba"), ui_font('R', 12), t.testo2, x, cy + 16, 60, CENTRO);
    ui_testo(p, ui_ora(g->tramonto), ui_font('M', 15), t.testo, x + w - 60, cy - 2, 60, CENTRO);
    ui_testo(p, QStringLiteral("tramonto"), ui_font('R', 12), t.testo2, x + w - 60, cy + 16, 60,
             CENTRO);
    ui_testo(p, QStringLiteral("Luce ") + ui_durata(g->luce_s), ui_font('R', 13), t.testo2, x,
             cy + 2, w, CENTRO);
}

static QRgb colore_aqi(int livello)
{
    static const QRgb colori[6] = {
        0x50f0e6, 0x50ccaa, 0xf0e641, 0xff5050, 0x960032, 0x7d2181,
    };
    return colori[livello < 0 ? 0 : livello > 5 ? 5 : livello];
}

void ui_aria(QPainter &p, const Tema &t, const meteo_t *m, int x, int y, int w, int h,
             bool pollini)
{
    (void)h;
    if (!m->aria_valida) {
        ui_testo(p, QStringLiteral("Qualità dell'aria non disponibile"), ui_font('R', 14), t.testo2,
                 x, y, w, SINISTRA);
        return;
    }
    int livello = meteo_livello_aqi(m->aqi);
    ui_testo(p, ui_num(m->aqi, 0, ""), ui_font('M', 30), t.testo, x, y - 4);
    ui_testo(p, QString::fromUtf8(meteo_categoria_aqi(m->aqi)), ui_font('M', 16), t.testo, x + 52, y + 2);
    ui_testo(p, QStringLiteral("indice europeo"), ui_font('R', 12), t.testo2, x + 52, y + 20);

    int by = y + 42, seg = w / 6;
    for (int i = 0; i < 6; i++)
        ui_rettangolo(p, x + seg * i, by, seg - 2, 6, colore_aqi(i), i == livello ? 255 : 150, 3);
    double pos = m->aqi > 120 ? 120 : m->aqi < 0 ? 0 : m->aqi;
    int mx = x + (int)(pos / 120.0 * (seg * 6)) - 6;
    punto(p, mx, by - 3, 12, colore_aqi(livello));

    ui_testo(p,
             QStringLiteral("PM2,5 %1 · PM10 %2 · O3 %3 · NO2 %4")
                 .arg(ui_num(m->pm25, 0, ""), ui_num(m->pm10, 0, ""), ui_num(m->ozono, 0, ""),
                      ui_num(m->no2, 0, "")),
             ui_font('R', 13), t.testo2, x, by + 14, w, SINISTRA);
    if (!pollini)
        return;

    /* pollini: i tre piu' alti sopra 1 granulo/m3 */
    QString riga = QStringLiteral("Pollini: ");
    int ordine[METEO_POLLINI], n = 0, nd = 1;
    for (int i = 0; i < METEO_POLLINI; i++) {
        if (m->pollini[i] != METEO_ND)
            nd = 0;
        if (m->pollini[i] != METEO_ND && m->pollini[i] >= 1)
            ordine[n++] = i;
    }
    for (int i = 0; i < n; i++)
        for (int k = i + 1; k < n; k++)
            if (m->pollini[ordine[k]] > m->pollini[ordine[i]])
                std::swap(ordine[i], ordine[k]);
    if (nd)
        riga += QStringLiteral("non disponibili");
    else if (n == 0)
        riga += QStringLiteral("assenti");
    int massimo = w < 240 ? 2 : 3;      /* su una riga sola */
    for (int i = 0; i < n && i < massimo; i++)
        riga += QStringLiteral("%1%2 %3")
                    .arg(i ? QStringLiteral(" · ") : QString(),
                         QString::fromUtf8(meteo_nome_polline(ordine[i])),
                         ui_num(m->pollini[ordine[i]], 0, ""));
    ui_testo(p, riga, ui_font('R', 13), t.testo2, x, by + 32, w, SINISTRA);
}

void ui_dato(QPainter &p, const Tema &t, int x, int y, int w, const QString &nome,
             const QString &valore, const QString &nota)
{
    ui_testo(p, nome, ui_font('R', 13), t.testo2, x, y, w, SINISTRA);
    ui_testo(p, valore, ui_font('M', 22), t.testo, x, y + 16, w, SINISTRA);
    if (!nota.isEmpty())
        ui_testo(p, nota, ui_font('R', 13), t.testo2, x, y + 44, w, SINISTRA);
}
