/*
 * meteo-imposta - logica e disegno (vedi imposta.h).
 *
 * La finestra, 800x448 (lo schermo meno il pannello della scrivania):
 *
 *   Dashboard meteo                                  [stato]
 *   Citta'                          Anteprima           [nota]
 *   [nome da cercare      ][Cerca]  +-----------------------+
 *   Roma                            |  la dashboard, ridotta |
 *   Roma · Lazio · Italia · ...     |  con i dati scelti     |
 *   Sulla schermata, oltre a ...    +-----------------------+
 *   [x] Prossime ore   [x] UV       Tema   <  Prato  >
 *   ...                             com'e' fatto il tema
 *   Tab: passa · ...                        [Salva] [Chiudi]
 *
 * Solo tastiera (la scrivania non ha il mouse): Tab e Maiusc+Tab passano
 * da un elemento all'altro, Spazio o Invio lo usano (una casella si
 * segna o si toglie), le frecce si muovono fra le caselle e cambiano
 * tema; nella casella del nome si scrive e Invio cerca; i luoghi trovati
 * si scelgono con le frecce e Invio. Ctrl+S salva; Esc esce, ma con
 * modifiche non salvate prima avvisa. L'elemento col fuoco ha il bordo e
 * un colore piu' chiaro.
 *
 * L'anteprima e' la dashboard vera (temi.cpp), disegnata a 800x480 e
 * ridotta: si rifa' solo quando cambia qualcosa (dati, tema, citta',
 * previsioni), poi e' un'immagine pronta.
 */
#include <QFontMetrics>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainterPath>
#include <QStringList>
#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstring>
#include <unistd.h>

#include "disegno.h"
#include "imposta.h"
#include "temi.h"

#define T(s) QStringLiteral(s)

/* i colori di reti, l'altra finestra della scrivania */
#define SFONDO 0x0b2238
#define PANNELLO 0x12324f
#define PANNELLO_SOPRA 0x1b4466
#define SCELTA 0x0096dc
#define SCELTA_SOPRA 0x22aaee
#define BIANCO 0xffffff
#define GRIGIO 0x8fb0cc
#define SPENTO 0x35546f
#define SEGNAPOSTO 0x6a8aa8
#define VERDE 0x5ce08c
#define ARANCIO 0xffb454
#define ROSSO 0xff7070

static const int PAD = 12;
static const int MAX_LUOGHI = 6;

static QColor colore(QRgb c, int opa = 255)
{
    QColor q = QColor::fromRgb(c);
    q.setAlpha(opa);
    return q;
}

/* testo in un rettangolo, tagliato con "…" se non ci sta */
static void scrivi(QPainter &p, const QRect &r, const QString &s, const QFont &f, QRgb c, int allinea)
{
    p.setFont(f);
    p.setPen(colore(c));
    p.drawText(r, allinea, QFontMetrics(f).elidedText(s, Qt::ElideRight, r.width()));
}

static void riempi(QPainter &p, const QRectF &r, QRgb c, qreal raggio, int opa = 255)
{
    p.setPen(Qt::NoPen);
    p.setBrush(colore(c, opa));
    p.drawRoundedRect(r, raggio, raggio);
}

static void bordo(QPainter &p, const QRect &r, QRgb c, qreal spessore, qreal raggio)
{
    const qreal m = spessore / 2;
    p.setPen(QPen(colore(c), spessore));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(QRectF(r).adjusted(m, m, -m, -m), raggio, raggio);
}

static const int SINISTRA_V = Qt::AlignLeft | Qt::AlignVCenter;

/* --- inizio --------------------------------------------------------- */

Imposta::Imposta(const char *file) : file_(file)
{
    /* come le legge il meteo: la distro e sopra il file dell'utente */
    conf_predefinita(&conf_);
    conf_leggi(&conf_, CONF_FILE);
    const bool salvate = conf_leggi(&conf_, file) == 0;
    salvata_ = conf_;
    tema_ = std::max(0, tema_cerca(conf_.tema));
    messaggio(salvate ? T("Le impostazioni salvate") : T("Le impostazioni della distro: niente di salvato"),
              GRIGIO);
}

void Imposta::inizia()
{
    if (meteo_leggi_cache(&dati_, conf_.latitudine, conf_.longitudine) == 0) {
        stato_dati_ = DATI_CACHE;
    } else if (scarica) {
        stato_dati_ = DATI_SCARICO;
        scarica(conf_.latitudine, conf_.longitudine);
    }
    anteprima_vecchia_ = true;
}

bool Imposta::modificata() const
{
    return strcmp(conf_.citta, salvata_.citta) || conf_.latitudine != salvata_.latitudine ||
           conf_.longitudine != salvata_.longitudine || strcmp(conf_.tema, salvata_.tema) ||
           conf_.dati != salvata_.dati;
}

void Imposta::messaggio(const QString &s, QRgb c)
{
    stato_ = s;
    colore_stato_ = c;
}

/* --- disposizione e disegno ----------------------------------------- */

void Imposta::disponi(int w, int h)
{
    if (w == w_ && h == h_)
        return;
    w_ = w;
    h_ = h;
    const int lw = (w - 3 * PAD) / 2, xl = PAD, xr = 2 * PAD + lw;
    r_[E_CAMPO] = QRect(xl, 74, lw - 96, 36);
    r_[E_CERCA] = QRect(xl + lw - 88, 74, 88, 36);
    /* le caselle in due colonne di sei, nell'ordine dei DATO_ */
    for (int i = 0; i < N_DATI; i++)
        r_[E_DATO + i] = QRect(xl + (i / 6) * (lw / 2 + 4), 196 + (i % 6) * 30, lw / 2 - 4, 28);
    r_anteprima_ = QRect(xr, 74, lw, lw * UI_A / UI_L);
    const int yt = r_anteprima_.bottom() + 12;
    r_[E_TEMA_PREC] = QRect(xr + 52, yt, 34, 32);
    r_[E_TEMA_SUCC] = QRect(xr + 52 + 34 + 150, yt, 34, 32);
    r_[E_CHIUDI] = QRect(w - PAD - 110, h - PAD - 36, 110, 36);
    r_[E_SALVA] = QRect(w - PAD - 230, h - PAD - 36, 110, 36);
    for (int i = 0; i < MAX_LUOGHI; i++)
        r_luoghi_[i] = QRect(xl, r_[E_CAMPO].bottom() + 5 + i * 38, lw, 38);
}

void Imposta::anteprima(QPainter &p)
{
    const QRect &r = r_anteprima_;
    if (anteprima_vecchia_ || anteprima_.size() != r.size()) {
        QImage img(UI_L, UI_A, QImage::Format_RGB32);
        {
            QPainter q(&img);
            ui_stato_imposta(dati_.valido ? T("Dati delle %1").arg(ui_ora(dati_.ora_dati))
                                          : T("In attesa dei dati"));
            temi[tema_].disegna(q, *temi[tema_].stile, &dati_, &conf_);
        }
        anteprima_ = img.scaled(r.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        anteprima_vecchia_ = false;
    }
    p.save();
    QPainterPath forma;
    forma.addRoundedRect(QRectF(r), 8, 8);
    p.setClipPath(forma);
    p.drawImage(r.topLeft(), anteprima_);
    p.restore();
    bordo(p, r, SPENTO, 1, 8);
}

void Imposta::disegna(QPainter &p, int w, int h)
{
    disponi(w, h);
    const int lw = (w - 3 * PAD) / 2, xl = PAD, xr = 2 * PAD + lw;
    const QFont &etichetta = ui_font('R', 14), &piccolo = ui_font('R', 13);
    p.fillRect(0, 0, w, h, colore(SFONDO));
    p.setRenderHint(QPainter::Antialiasing);

    auto pulsante = [&](int e, const QString &testo, bool primario) {
        const QRect &r = r_[e];
        riempi(p, r, primario ? (fuoco_ == e ? SCELTA_SOPRA : SCELTA) : (fuoco_ == e ? PANNELLO_SOPRA : PANNELLO), 6);
        if (!primario)
            bordo(p, r, SPENTO, 1, 6);
        scrivi(p, r, testo, ui_font('M', 15), BIANCO, Qt::AlignCenter);
    };

    /* titolo e stato */
    scrivi(p, QRect(PAD, 8, 260, 36), T("Dashboard meteo"), ui_font('M', 24), BIANCO, SINISTRA_V);
    scrivi(p, QRect(PAD + 260, 8, w - 2 * PAD - 260, 36), stato_, ui_font('R', 15), colore_stato_,
           Qt::AlignRight | Qt::AlignVCenter);

    /* la citta': la casella per cercare, quella scelta sotto */
    scrivi(p, QRect(xl, 50, lw, 22), T("Città"), etichetta, GRIGIO, SINISTRA_V);
    {
        const QRect &r = r_[E_CAMPO];
        const bool f = fuoco_ == E_CAMPO;
        riempi(p, r, PANNELLO, 6);
        bordo(p, r, f ? SCELTA : SPENTO, f ? 2 : 1, 6);
        const QFont &ft = ui_font('R', 16);
        const QFontMetrics fm(ft);
        const QRect dentro = r.adjusted(10, 0, -10, 0);
        /* se il nome e' lungo se ne vede la fine, dove si scrive */
        const QString s = fm.elidedText(campo_, Qt::ElideLeft, dentro.width() - 4);
        if (campo_.isEmpty())
            scrivi(p, dentro, T("Scrivi il nome, poi Invio"), ft, SEGNAPOSTO, SINISTRA_V);
        else
            scrivi(p, dentro, s, ft, BIANCO, SINISTRA_V);
        if (f)
            p.fillRect(dentro.x() + (campo_.isEmpty() ? 0 : fm.horizontalAdvance(s)) + 1, r.y() + 8, 2,
                       r.height() - 16, colore(SCELTA));
    }
    pulsante(E_CERCA, T("Cerca"), false);
    /* la citta' scelta, le coordinate a destra, sotto dov'e' (solo dopo
     * una ricerca: nel file ci sono nome e coordinate) */
    const QString coordinate = T("%1 %2 · %3 %4")
                                   .arg(ui_num(fabs(conf_.latitudine), 4, ""), conf_.latitudine < 0 ? T("S") : T("N"),
                                        ui_num(fabs(conf_.longitudine), 4, ""),
                                        conf_.longitudine < 0 ? T("O") : T("E"));
    const int lc = QFontMetrics(piccolo).horizontalAdvance(coordinate);
    scrivi(p, QRect(xl, 116, lw - lc - 12, 28), QString::fromUtf8(conf_.citta), ui_font('M', 20), BIANCO,
           SINISTRA_V);
    scrivi(p, QRect(xl + lw - lc, 116, lc, 28), coordinate, piccolo, GRIGIO, Qt::AlignRight | Qt::AlignVCenter);
    scrivi(p, QRect(xl, 144, lw, 20), dove_, piccolo, GRIGIO, SINISTRA_V);

    /* i dati: caselle */
    scrivi(p, QRect(xl, 170, lw, 22), T("Sulla schermata, oltre a città, ora e tempo di adesso"), etichetta,
           GRIGIO, SINISTRA_V);
    for (int i = 0; i < N_DATI; i++) {
        const QRect &r = r_[E_DATO + i];
        const QRect box(r.x() + 2, r.y() + (r.height() - 20) / 2, 20, 20);
        const bool si = conf_ha(&conf_, i);
        if (si) {
            riempi(p, box, fuoco_ == E_DATO + i ? SCELTA_SOPRA : SCELTA, 4);
            QPainterPath v;
            v.moveTo(box.x() + 5, box.y() + 10.5);
            v.lineTo(box.x() + 8.5, box.y() + 14);
            v.lineTo(box.x() + 15, box.y() + 6.5);
            p.setPen(QPen(colore(BIANCO), 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p.setBrush(Qt::NoBrush);
            p.drawPath(v);
        } else {
            riempi(p, box, PANNELLO, 4);
            bordo(p, box, fuoco_ == E_DATO + i ? BIANCO : GRIGIO, 1.5, 4);
        }
        scrivi(p, QRect(box.right() + 10, r.y(), r.right() - box.right() - 10, r.height()),
               QString::fromUtf8(conf_titolo_dato(i)), ui_font('R', 15), si ? BIANCO : GRIGIO, SINISTRA_V);
    }

    /* l'anteprima e il tema */
    static const char *const note[] = {
        "senza dati", "con gli ultimi dati del meteo", "scarico i dati...",
        "con i dati appena scaricati", "senza dati: la rete c'è? Riprovo",
    };
    scrivi(p, QRect(xr, 50, 90, 22), T("Anteprima"), etichetta, GRIGIO, SINISTRA_V);
    scrivi(p, QRect(xr + 90, 50, lw - 90, 22), QString::fromUtf8(note[stato_dati_]), piccolo,
           stato_dati_ == DATI_FALLITI ? ARANCIO : GRIGIO, Qt::AlignRight | Qt::AlignVCenter);
    anteprima(p);
    {
        const QRect &a = r_[E_TEMA_PREC], &b = r_[E_TEMA_SUCC];
        scrivi(p, QRect(xr, a.y(), 50, a.height()), T("Tema"), etichetta, GRIGIO, SINISTRA_V);
        for (int e : { E_TEMA_PREC, E_TEMA_SUCC }) {
            const QRect &r = r_[e];
            riempi(p, r, fuoco_ == e ? PANNELLO_SOPRA : PANNELLO, 6);
            bordo(p, r, SPENTO, 1, 6);
            const qreal cx = r.center().x() + 0.5, cy = r.center().y() + 0.5, v = e == E_TEMA_PREC ? -1 : 1;
            QPainterPath f;
            f.moveTo(cx + 4 * v, cy);
            f.lineTo(cx - 3 * v, cy - 7);
            f.lineTo(cx - 3 * v, cy + 7);
            f.closeSubpath();
            p.setPen(Qt::NoPen);
            p.setBrush(colore(BIANCO));
            p.drawPath(f);
        }
        QString nome = QString::fromUtf8(temi[tema_].nome);
        nome[0] = nome[0].toUpper();
        scrivi(p, QRect(a.right() + 1, a.y(), b.x() - a.right() - 1, a.height()), nome, ui_font('M', 17), BIANCO,
               Qt::AlignCenter);
        QString d = QString::fromUtf8(temi[tema_].descrizione);
        const int k = d.indexOf(T(": "));
        if (k >= 0)
            d = d.mid(k + 2);
        d[0] = d[0].toUpper();
        p.setFont(piccolo);
        p.setPen(colore(GRIGIO));
        p.drawText(QRect(xr, a.bottom() + 8, lw, 40), Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, d);
    }

    /* in fondo: i tasti e i pulsanti */
    scrivi(p, QRect(PAD, h - PAD - 36, r_[E_SALVA].x() - 2 * PAD, 36),
           T("Tab: passa · Spazio: segna · Invio: cerca · Ctrl+S: salva · Esc: esci"), piccolo, GRIGIO,
           SINISTRA_V);
    pulsante(E_SALVA, T("Salva"), modificata());
    pulsante(E_CHIUDI, T("Chiudi"), false);

    /* dove si e' con la tastiera (la casella del nome ha il suo bordo) */
    if (fuoco_ != E_CAMPO)
        bordo(p, r_[fuoco_].adjusted(-3, -3, 3, 3), SCELTA, 2, 8);

    /* i luoghi trovati, sopra il resto */
    if (tendina_) {
        const int n = std::min((int)elenco_.size(), MAX_LUOGHI);
        const QRect tutto(r_luoghi_[0].topLeft(), r_luoghi_[n - 1].bottomRight());
        riempi(p, QRectF(tutto).adjusted(-3, 1, 3, 7), 0x000000, 10, 90);
        riempi(p, tutto, PANNELLO, 8);
        bordo(p, tutto, SCELTA, 1.5, 8);
        for (int i = 0; i < n; i++) {
            const QRect &r = r_luoghi_[i];
            if (i == scelto_)
                riempi(p, r.adjusted(4, 3, -4, -3), SCELTA, 6);
            const QFont &fn = ui_font('M', 16);
            const int ln = std::min(QFontMetrics(fn).horizontalAdvance(elenco_[i].nome), r.width() / 2);
            scrivi(p, QRect(r.x() + 14, r.y(), ln + 2, r.height()), elenco_[i].nome, fn, BIANCO, SINISTRA_V);
            scrivi(p, QRect(r.x() + 26 + ln, r.y(), r.width() - 40 - ln, r.height()), elenco_[i].dove, piccolo,
                   i == scelto_ ? BIANCO : GRIGIO, SINISTRA_V);
        }
    }
}

/* --- eventi --------------------------------------------------------- */

void Imposta::premi(int e)
{
    fuoco_ = e;
    if (e != E_CAMPO)
        tasto(TASTO_SPAZIO, QStringLiteral(" "));
    aggiorna();
}

void Imposta::sposta(int verso)
{
    fuoco_ = (fuoco_ + verso + N_ELEMENTI) % N_ELEMENTI;
    aggiorna();
}

void Imposta::attiva(int e)
{
    if (e >= E_DATO && e < E_DATO + N_DATI) {
        conf_.dati ^= 1u << (e - E_DATO);
        anteprima_vecchia_ = true;
        messaggio(modificata() ? T("Modifiche da salvare") : T("Come le impostazioni salvate"), GRIGIO);
        return;
    }
    switch (e) {
    case E_CERCA: avvia_ricerca(); break;
    case E_TEMA_PREC: cambia_tema(-1); break;
    case E_TEMA_SUCC: cambia_tema(1); break;
    case E_SALVA: salva(); break;
    case E_CHIUDI: esci(); break;
    }
}

void Imposta::tasto(int k, const QString &testo)
{
    if (k != TASTO_ESC)
        avviso_ = false;
    if (tendina_) {
        const int n = std::min((int)elenco_.size(), MAX_LUOGHI);
        switch (k) {
        case TASTO_SU: scelto_ = (scelto_ + n - 1) % n; aggiorna(); return;
        case TASTO_GIU: scelto_ = (scelto_ + 1) % n; aggiorna(); return;
        case TASTO_INVIO: scegli(scelto_); return;
        case TASTO_ESC: tendina_ = false; aggiorna(); return;
        default: tendina_ = false; break;      /* si continua a scrivere */
        }
    }
    switch (k) {
    case TASTO_SALVA: salva(); return;
    case TASTO_ESC: esci(); return;
    case TASTO_TAB: sposta(1); return;
    case TASTO_TAB_INDIETRO: sposta(-1); return;
    }

    if (fuoco_ == E_CAMPO) {
        if (k == TASTO_INVIO) {
            avvia_ricerca();
        } else if (k == TASTO_CANCELLA) {
            campo_.chop(1);
            aggiorna();
        } else if (k == TASTO_GIU && !elenco_.isEmpty()) {
            tendina_ = true;
            scelto_ = 0;
            aggiorna();
        } else if (k == TASTO_GIU) {
            sposta(1);
        } else if (!testo.isEmpty() && testo.at(0).isPrint()) {
            if (campo_.size() + testo.size() <= 60)
                campo_ += testo;
            aggiorna();
        }
        return;
    }

    switch (k) {
    case TASTO_SU: sposta(-1); break;
    case TASTO_GIU: sposta(1); break;
    case TASTO_SINISTRA:
    case TASTO_DESTRA: {
        const int v = k == TASTO_DESTRA ? 1 : -1;
        if (fuoco_ == E_TEMA_PREC || fuoco_ == E_TEMA_SUCC) {
            cambia_tema(v);
        } else if (fuoco_ >= E_DATO && fuoco_ < E_DATO + N_DATI) {
            /* fra le due colonne di caselle */
            const int d = fuoco_ - E_DATO + 6 * v;
            if (d >= 0 && d < N_DATI)
                fuoco_ = E_DATO + d;
            aggiorna();
        } else {
            sposta(v);
        }
        break;
    }
    case TASTO_SPAZIO:
    case TASTO_INVIO:
        attiva(fuoco_);
        aggiorna();
        break;
    default:
        /* una lettera fuori dalla casella del nome: si va li' a scrivere */
        if (!testo.isEmpty() && testo.at(0).isLetter()) {
            fuoco_ = E_CAMPO;
            campo_ += testo;
            aggiorna();
        }
    }
}

/* --- citta' ---------------------------------------------------------- */

void Imposta::avvia_ricerca()
{
    const QString nome = campo_.simplified();
    if (nome.size() < 2) {
        messaggio(T("Per cercare scrivi almeno due lettere del nome"), ARANCIO);
        aggiorna();
        return;
    }
    cercato_ = nome;
    messaggio(T("Cerco «%1»...").arg(nome), GRIGIO);
    aggiorna();
    if (cerca)
        cerca(nome);
}

void Imposta::luoghi(const QByteArray &json)
{
    elenco_.clear();
    const QJsonArray a = QJsonDocument::fromJson(json).object().value(QLatin1String("results")).toArray();
    for (const QJsonValue &v : a) {
        const QJsonObject o = v.toObject();
        const QJsonValue la = o.value(QLatin1String("latitude")), lo = o.value(QLatin1String("longitude"));
        const QString nome = o.value(QLatin1String("name")).toString();
        if (!la.isDouble() || !lo.isDouble() || nome.isEmpty())
            continue;
        /* per distinguere i luoghi con lo stesso nome: provincia, regione,
         * nazione (le voci che ci sono e non ripetono il nome) */
        QStringList dove;
        for (const char *k : { "admin2", "admin1", "country" }) {
            const QString s = o.value(QLatin1String(k)).toString();
            if (!s.isEmpty() && s != nome && !dove.contains(s))
                dove << s;
        }
        elenco_.append({ nome, dove.join(T(" · ")), la.toDouble(), lo.toDouble() });
        if (elenco_.size() == MAX_LUOGHI)
            break;
    }
    if (elenco_.isEmpty()) {
        tendina_ = false;
        messaggio(T("Nessun luogo trovato con «%1»").arg(cercato_), ARANCIO);
    } else {
        tendina_ = true;
        scelto_ = 0;
        fuoco_ = E_CAMPO;
        messaggio(elenco_.size() == 1 ? T("Un luogo: Invio per sceglierlo")
                                      : T("%1 luoghi: frecce e Invio").arg(elenco_.size()),
                  GRIGIO);
    }
    aggiorna();
}

void Imposta::ricerca_fallita(const QString &perche)
{
    messaggio(T("Ricerca non riuscita (%1): la rete c'è?").arg(perche), ROSSO);
    aggiorna();
}

void Imposta::scegli(int i)
{
    if (i < 0 || i >= elenco_.size())
        return;
    const Luogo l = elenco_[i];
    /* nel campo di 64 byte, senza tagliare a meta' una lettera UTF-8 */
    const QByteArray u = l.nome.toUtf8();
    int n = std::min((int)u.size(), (int)sizeof(conf_.citta) - 1);
    while (n > 0 && n < u.size() && ((unsigned char)u[n] & 0xc0) == 0x80)
        n--;
    memcpy(conf_.citta, u.constData(), n);
    conf_.citta[n] = '\0';
    /* quattro decimali, come nel file: una decina di metri */
    conf_.latitudine = std::round(l.lat * 1e4) / 1e4;
    conf_.longitudine = std::round(l.lon * 1e4) / 1e4;
    dove_ = l.dove;
    campo_.clear();
    tendina_ = false;
    fuoco_ = E_CAMPO;

    /* le previsioni di prima sono dell'altra citta' */
    memset(&dati_, 0, sizeof(dati_));
    prev_.clear();
    aria_.clear();
    stato_dati_ = scarica ? DATI_SCARICO : DATI_NESSUNO;
    anteprima_vecchia_ = true;
    messaggio(modificata() ? T("%1: Salva per usarla nel meteo").arg(l.nome)
                           : T("Come le impostazioni salvate"),
              GRIGIO);
    aggiorna();
    if (scarica)
        scarica(conf_.latitudine, conf_.longitudine);
}

void Imposta::previsioni(const QByteArray &prev, const QByteArray &aria)
{
    meteo_t m;
    if (meteo_leggi(&m, prev, aria) != 0) {
        previsioni_fallite();
        return;
    }
    dati_ = m;
    prev_ = prev;
    aria_ = aria;
    stato_dati_ = DATI_NUOVI;
    anteprima_vecchia_ = true;
    aggiorna();
}

void Imposta::previsioni_fallite()
{
    /* un aggiornamento fallito dopo uno riuscito non toglie i dati */
    if (stato_dati_ == DATI_NUOVI)
        return;
    stato_dati_ = DATI_FALLITI;
    aggiorna();
}

void Imposta::cambia_tema(int verso)
{
    tema_ = (tema_ + verso + n_temi) % n_temi;
    snprintf(conf_.tema, sizeof(conf_.tema), "%s", temi[tema_].nome);
    anteprima_vecchia_ = true;
    messaggio(modificata() ? T("Modifiche da salvare") : T("Come le impostazioni salvate"), GRIGIO);
    aggiorna();
}

/* --- salvare e uscire ------------------------------------------------ */

/* Dopo un cambio di citta' la cache del meteo e' dell'altra: le
 * previsioni scaricate qui per l'anteprima la sostituiscono (il menu le
 * mostra subito), altrimenti si toglie e il meteo la riscarica. */
void Imposta::aggiorna_cache()
{
    const QByteArray d = meteo_cartella_cache().toLocal8Bit();
    const QByteArray p = d + "/previsioni.json", a = d + "/aria.json";
    if (prev_.isEmpty()) {
        unlink(p.constData());
        unlink(a.constData());
        return;
    }
    conf_scrivi_file(p.constData(), prev_.constData(), (size_t)prev_.size());
    if (aria_.isEmpty())
        unlink(a.constData());
    else
        conf_scrivi_file(a.constData(), aria_.constData(), (size_t)aria_.size());
}

bool Imposta::salva()
{
    tendina_ = false;
    avviso_ = false;
    const bool luogo = strcmp(conf_.citta, salvata_.citta) || conf_.latitudine != salvata_.latitudine ||
                       conf_.longitudine != salvata_.longitudine;
    const int e = conf_scrivi(&conf_, file_.constData());
    if (e < 0) {
        messaggio(T("Non riesco a salvare %1: %2")
                      .arg(QString::fromLocal8Bit(file_), QString::fromLocal8Bit(strerror(-e))),
                  ROSSO);
        aggiorna();
        return false;
    }
    if (luogo)
        aggiorna_cache();
    salvata_ = conf_;
    messaggio(T("Salvato: il meteo lo usa dalla prossima volta che si apre"), VERDE);
    aggiorna();
    return true;
}

void Imposta::esci()
{
    if (modificata() && !avviso_) {
        avviso_ = true;
        messaggio(T("Modifiche non salvate: Esc o Chiudi di nuovo per uscire senza salvare"), ARANCIO);
        aggiorna();
        return;
    }
    if (chiudi)
        chiudi();
}
