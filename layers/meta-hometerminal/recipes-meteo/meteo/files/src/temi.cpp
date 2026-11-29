/*
 * meteo - i quattro temi della dashboard, 800x480, con i dati
 * scelti nella configurazione ("dati = ...", meteo-imposta).
 *
 * Citta', ora e tempo di adesso ci sono sempre; il resto solo se scelto,
 * e la disposizione si adatta: i pannelli che ci sono prendono lo spazio
 * di quelli che mancano, e caratteri e grafici crescono con loro. Con i
 * dati predefiniti (DATI_PREDEFINITI) ogni tema e' come prima della
 * scelta. Le disposizioni:
 *
 *   cielo   in alto citta' e ora; "adesso" a sinistra, i riquadri dei
 *           dettagli a destra; prossime ore e giorni in basso
 *   prato   la colonna "adesso" a sinistra, con i dettagli numerici in
 *           righe; a destra prossime ore, sole, aria e pollini, giorni
 *   acqua   adesso (con la pioggia di oggi) e orologio (con alba e
 *           tramonto) in alto, i dettagli in bolle, ore e giorni in basso
 *   aurora  riquadri tutti uguali: adesso (con umidita' e pressione),
 *           orologio (con sole e luna), vento (con UV e visibilita'),
 *           prossime ore, aria e pollini (con la pioggia), settimana
 *
 * Ogni "{ Pannello ... }" e' un pannello di vetro: dentro le coordinate
 * sono relative al pannello.
 */
#include <QFontMetrics>
#include <algorithm>
#include <cmath>
#include <cstring>

#include "temi.h"

#define T(s) QStringLiteral(s)

static const Tema stile_cielo = {
    "cielo", 0x0b2545, 0x2d4f73, 0x0a6ad0, 0x1e88e5, 0xffffff, 96, 120, 0xffffff, 210, 70,
};
static const Tema stile_prato = {
    "prato", 0x0d2b3a, 0x2e5263, 0x1a8c3c, 0x1e88e5, 0xffffff, 104, 120, 0xffffff, 210, 70,
};
static const Tema stile_acqua = {
    "acqua", 0xffffff, 0xc9efff, 0x7ff3ff, 0x9fdcff, 0x00324f, 100, 70, 0xbff6ff, 170, 90,
};
static const Tema stile_aurora = {
    "aurora", 0xffffff, 0xa6c6d6, 0x5dffc0, 0x6ab8ff, 0x020f1d, 130, 40, 0x7fffd4, 110, 120,
};

/* lo spazio fra due pannelli */
static const int G = 10;

/* --- pezzi ricorrenti ---------------------------------------------- */

static QString U(const char *s)
{
    return QString::fromUtf8(s);
}

static bool ha(const conf_t *c, int d)
{
    return conf_ha(c, d);
}

static void titolo(QPainter &p, const Tema &t, int x, int y, const QString &s)
{
    ui_testo(p, s, ui_font('M', 15), t.testo2, x, y);
}

static void orologio(QPainter &p, char peso, int px, char formato, QRgb c, int x, int y, int w,
                     Allinea a)
{
    ui_testo(p, ui_orologio(formato), ui_font(peso, px), c, x, y, w, a);
}

static void stato(QPainter &p, const Tema &t, int x, int y, int w, Allinea a)
{
    ui_testo(p, ui_stato(), ui_font('R', 12), t.testo2, x, y, w, a);
}

/* Un testo che deve stare su una riga (la citta', ora che puo' essere
 * qualsiasi): carattere piu' piccolo se non ci sta, fino a tre quarti,
 * poi tagliato con "…". */
static void una_riga(QPainter &p, const QString &s, char peso, int px, QRgb c, int x, int y, int w,
                     Allinea a)
{
    int q = px;
    while (q > px * 3 / 4 && ui_larghezza(ui_font(peso, q), s) > w)
        q--;
    const QFont &f = ui_font(peso, q);
    ui_testo(p, QFontMetrics(f).elidedText(s, Qt::ElideRight, w), f, c, x, y + (px - q) / 2, w, a);
}

static QString gradi_adesso(const meteo_t *m)
{
    return m->valido ? ui_gradi(m->temp) : T("—");
}

static QString min_max(const meteo_t *m)
{
    return T("Min %1 · Max %2").arg(ui_gradi(m->giorni[0].tmin), ui_gradi(m->giorni[0].tmax));
}

static QString percepita(const meteo_t *m)
{
    return T("Percepita ") + ui_gradi(m->percepita);
}

static QString descrizione(const meteo_t *m)
{
    return m->valido ? U(meteo_descrizione(m->codice)) : T("In attesa dei dati");
}

static QString vento(const meteo_t *m)
{
    return ui_num(m->vento, 0, " km/h");
}

static QString pioggia_oggi(const meteo_t *m)
{
    return T("pioggia %1 · %2").arg(ui_num(m->giorni[0].prec, 1, " mm"),
                                    ui_num(m->giorni[0].prob, 0, "%"));
}

/* metri -> km, senza perdere "valore assente" */
static double km(double metri)
{
    return metri == METEO_ND ? METEO_ND : metri / 1000;
}

/* i pollini sopra 1 granulo/m3, dal piu' alto; nd: nessun dato */
static int pollini_presenti(const meteo_t *m, int *ordine, bool *nd)
{
    int n = 0;
    *nd = true;
    for (int i = 0; i < METEO_POLLINI; i++) {
        if (m->pollini[i] != METEO_ND)
            *nd = false;
        if (m->pollini[i] != METEO_ND && m->pollini[i] >= 1)
            ordine[n++] = i;
    }
    std::sort(ordine, ordine + n, [m](int a, int b) { return m->pollini[a] > m->pollini[b]; });
    return n;
}

/* --- i blocchi ------------------------------------------------------ */

/* Cio' che i temi dispongono nei pannelli: un dato ciascuno, aria e
 * pollini anche insieme, prossime ore e giorni. */
enum {
    B_UMIDITA, B_VENTO, B_PRESSIONE, B_PIOGGIA, B_UV, B_VISIBILITA, B_SOLE,
    B_ARIA, B_POLLINI, B_ARIA_POLLINI, B_ORE, B_GIORNI,
};

/* I riquadri dei dettagli scelti, in ordine di lettura, tranne quelli
 * in salta (bit DATO_*, che il tema mette altrove); aria e pollini in un
 * riquadro solo se ci sono tutti e due e "insieme". */
static int dettagli(const conf_t *c, int *b, unsigned salta, bool insieme)
{
    static const int ordine[][2] = {
        { DATO_UMIDITA, B_UMIDITA }, { DATO_VENTO, B_VENTO }, { DATO_PRESSIONE, B_PRESSIONE },
        { DATO_PIOGGIA, B_PIOGGIA }, { DATO_UV, B_UV }, { DATO_VISIBILITA, B_VISIBILITA },
        { DATO_SOLE, B_SOLE },
    };
    auto scelto = [c, salta](int d) { return ha(c, d) && !(salta & (1u << d)); };
    int n = 0;
    for (const auto &o : ordine)
        if (scelto(o[0]))
            b[n++] = o[1];
    const bool aria = scelto(DATO_ARIA), pollini = scelto(DATO_POLLINI);
    if (aria && pollini && insieme) {
        b[n++] = B_ARIA_POLLINI;
    } else {
        if (aria)
            b[n++] = B_ARIA;
        if (pollini)
            b[n++] = B_POLLINI;
    }
    return n;
}

/* nome, valore, nota: un riquadro piccolo o una bolla; "corta" e' la
 * nota per quando la lunga non ci sta (vuota: la stessa) */
struct Testi {
    QString nome, valore, nota, corta;
};

static QString nome_luna()
{
    double illuminazione;
    const char *nome;
    meteo_luna(ui_adesso(), &illuminazione, &nome);
    return U(nome);
}

static Testi testi_lunghi(int b, const meteo_t *m)
{
    const meteo_giorno_t &g = m->giorni[0];
    Testi s;
    switch (b) {
    case B_UMIDITA:
        s = { T("Umidità"), ui_num(m->umidita, 0, "%"), T("Rugiada ") + ui_gradi(m->rugiada) };
        break;
    case B_VENTO:
        s = { T("Vento"), vento(m),
              T("da %1 · raffiche %2").arg(U(meteo_direzione(m->vento_dir)), ui_num(m->raffiche, 0, "")),
              T("%1 · raff. %2").arg(U(meteo_direzione(m->vento_dir)), ui_num(m->raffiche, 0, "")) };
        break;
    case B_PRESSIONE:
        s = { T("Pressione"), ui_num(m->pressione, 0, " hPa"),
              T("Al suolo ") + ui_num(m->pressione_suolo, 0, " hPa"),
              T("Al suolo ") + ui_num(m->pressione_suolo, 0, "") };
        break;
    case B_PIOGGIA:
        s = { T("Pioggia oggi"), ui_num(g.prec, 1, " mm"), T("Probabilità ") + ui_num(g.prob, 0, "%"),
              T("Prob. ") + ui_num(g.prob, 0, "%") };
        break;
    case B_UV:
        s = { T("Indice UV"), ui_num(m->uv, 0, ""),
              U(meteo_categoria_uv(m->uv)) + T(" · max ") + ui_num(g.uv_max, 0, ""),
              U(meteo_categoria_uv(m->uv)) };
        break;
    case B_VISIBILITA:
        s = { T("Visibilità"), ui_num(km(m->visibilita), 0, " km"), T("Nuvole ") + ui_num(m->nuvole, 0, "%") };
        break;
    case B_SOLE:
        s = { T("Sole"), T("%1 · %2").arg(ui_ora(g.alba), ui_ora(g.tramonto)),
              T("Luce ") + ui_durata(g.luce_s) + T("\n") + ui_luna(),
              ui_durata(g.luce_s) + T("\n") + nome_luna() };
        if (!m->valido)
            return { s.nome, T("—"), ui_luna(), nome_luna() };
        return s;
    case B_ARIA:
    case B_ARIA_POLLINI:
        if (!m->aria_valida)
            return { T("Aria"), T("—"), T("Non disponibile"), T("—") };
        return { T("Aria"), ui_num(m->aqi, 0, ""),
                 U(meteo_categoria_aqi(m->aqi)) + T(" · PM2,5 ") + ui_num(m->pm25, 0, ""),
                 U(meteo_categoria_aqi(m->aqi)) };
    case B_POLLINI: {
        int o[METEO_POLLINI];
        bool nd;
        const int n = pollini_presenti(m, o, &nd);
        if (nd)
            return { T("Pollini"), T("—"), T("Non disponibili"), T("—") };
        if (!n)
            return { T("Pollini"), T("Assenti"), QString() };
        return { T("Pollini"), U(meteo_nome_polline(o[0])),
                 ui_num(m->pollini[o[0]], 0, " granuli/m³") +
                     (n > 1 ? T("\npoi ") + U(meteo_nome_polline(o[1])) : QString()),
                 ui_num(m->pollini[o[0]], 0, "/m³") };
    }
    }
    if (!m->valido)
        return { s.nome, T("—"), QString(), QString() };
    return s;
}

static Testi testi(int b, const meteo_t *m)
{
    Testi s = testi_lunghi(b, m);
    if (s.corta.isEmpty())
        s.corta = s.nota;
    return s;
}

/* la nota che sta in larghezza w riga per riga: la lunga, se no la corta
 * (che al limite va a capo) */
static QString nota_in(const Testi &s, const QFont &f, int w)
{
    for (const QString *n : { &s.nota, &s.corta }) {
        bool sta = true;
        for (const QString &riga : n->split(QLatin1Char('\n')))
            if (ui_larghezza(f, riga) > w)
                sta = false;
        if (sta)
            return *n;
    }
    return s.corta;
}

/* Un riquadro di dettagli w x h: nome, valore grande, nota (anche su
 * piu' righe). I caratteri crescono con il riquadro, il testo sta al
 * centro in verticale; "destra" resta libero (la bussola). */
static void riquadro(QPainter &p, const Tema &t, int w, int h, const Testi &s, int destra = 0)
{
    const int pad = w >= 140 ? 14 : 10, ww = w - 2 * pad - destra;
    int fn = 13, fv = 22, fo = 13;
    if (h >= 170 && w >= 220) {
        fn = 16;
        fv = 40;
        fo = 16;
    } else if (h >= 116 && w >= 160) {
        fn = 14;
        fv = 30;
        fo = 14;
    }
    while (fv > 16 && ui_larghezza(ui_font('M', fv), s.valore) > ww)
        fv -= 2;
    const QString nota = nota_in(s, ui_font('R', fo), ww);
    const int righe = nota.isEmpty() ? 0 : (int)nota.count(QLatin1Char('\n')) + 1;
    const int hn = fn * 125 / 100, hv = fv * 122 / 100, ho = fo * 125 / 100;
    const int y = std::max(pad - 4, (h - hn - hv - righe * ho) / 2);
    ui_testo(p, s.nome, ui_font('R', fn), t.testo2, pad, y, ww, SINISTRA);
    ui_testo(p, s.valore, ui_font('M', fv), t.testo, pad, y + hn);
    ui_testo(p, nota, ui_font('R', fo), t.testo2, pad, y + hn + hv, ww, SINISTRA);
}

/* una bolla di diametro d (tema acqua) */
static void bolla(QPainter &p, const Tema &t, int x, int y, int d, const Testi &s)
{
    Pannello pan(p, t, x, y, d, d, CERCHIO);
    const int fn = d >= 110 ? 13 : 11, fo = d >= 110 ? 12 : 11;
    int fv = d >= 150 ? 30 : d >= 110 ? 24 : 20;
    while (fv > 14 && ui_larghezza(ui_font('M', fv), s.valore) > d - 18)
        fv -= 2;
    const int y0 = d / 5, hn = fn * 125 / 100 + 2, hv = fv * 122 / 100;
    ui_testo(p, s.nome, ui_font('R', fn), t.testo2, 0, y0, d, CENTRO);
    ui_testo(p, s.valore, ui_font('M', fv), t.testo, 0, y0 + hn, d, CENTRO);
    /* nella bolla c'e' posto per una riga sola */
    const QFont &f = ui_font('R', fo);
    const int wn = d - d / 6;
    QString nota = s.nota.section(QLatin1Char('\n'), 0, 0);
    if (ui_larghezza(f, nota) > wn - 4)
        nota = s.corta.section(QLatin1Char('\n'), 0, 0);
    ui_testo(p, QFontMetrics(f).elidedText(nota, Qt::ElideRight, wn), f, t.testo2, d / 12,
             y0 + hn + hv + 2, wn, CENTRO);
}

static void blocco_vento(QPainter &p, const Tema &t, const meteo_t *m, int w, int h)
{
    const Testi s = testi(B_VENTO, m);
    if (w < 220 || h < 90) {
        riquadro(p, t, w, h, s);
        return;
    }
    const int r = std::min(std::min((h - 24) / 2, 58), w / 5);
    riquadro(p, t, w, h, s, 2 * r + 14);
    ui_bussola(p, t, m, w - r - 14, h / 2, r);
}

static void blocco_sole(QPainter &p, const Tema &t, const meteo_t *m, int w, int h)
{
    if (w < 200 || h < 120) {
        riquadro(p, t, w, h, testi(B_SOLE, m));
        return;
    }
    /* l'arco alto quanto serve (ui_arco_sole: mezzo cerchio largo fino a
     * w - 60, e le scritte sotto), il tutto al centro in verticale */
    const int arco = std::min(h - 56, (w - 76) / 2 + 34);
    p.translate(0, std::max(0, (h - arco - 54) / 2));
    titolo(p, t, 16, 8, T("Sole e luna"));
    ui_arco_sole(p, t, m, 8, 30, w - 16, arco);
    ui_testo(p, ui_luna(), ui_font('R', 13), t.testo2, 0, 32 + arco, w, CENTRO);
}

static void blocco_aria(QPainter &p, const Tema &t, const meteo_t *m, int w, int h, bool pollini)
{
    if (w < 220 || h < 120) {
        riquadro(p, t, w, h, testi(pollini ? B_ARIA_POLLINI : B_ARIA, m));
        return;
    }
    p.translate(0, std::max(0, (h - (pollini ? 130 : 112)) / 2));
    titolo(p, t, 16, 8, pollini ? T("Aria e pollini") : T("Qualità dell'aria"));
    ui_aria(p, t, m, 16, 36, w - 32, 90, pollini);
}

static void blocco_pollini(QPainter &p, const Tema &t, const meteo_t *m, int w, int h)
{
    if (w < 180 || h < 110) {
        riquadro(p, t, w, h, testi(B_POLLINI, m));
        return;
    }
    int o[METEO_POLLINI];
    bool nd;
    const int n = pollini_presenti(m, o, &nd);
    const int righe = std::min(n, (h - 44) / 22);
    p.translate(0, std::max(0, (h - 40 - std::max(righe, 1) * 22) / 2));
    titolo(p, t, 16, 8, T("Pollini"));
    if (nd || !n)
        ui_testo(p, nd ? T("Non disponibili") : T("Assenti"), ui_font('M', 18), t.testo, 16, 36);
    for (int i = 0; i < righe; i++) {
        const int y = 36 + i * 22;
        ui_testo(p, U(meteo_nome_polline(o[i])), ui_font('R', 15), t.testo2, 16, y, w / 2, SINISTRA);
        ui_testo(p, ui_num(m->pollini[o[i]], 0, " granuli/m³"), ui_font('M', 15), t.testo, w / 2, y,
                 w / 2 - 16, DESTRA);
    }
}

/* prossime ore: 24 se c'e' posto, le icone se e' alto */
static void striscia_ore(QPainter &p, const Tema &t, const meteo_t *m, int w, int h)
{
    const int n = w >= 440 ? 24 : 12;
    const int y = h < 140 ? 26 : 32;
    titolo(p, t, 16, y - 20, n == 24 ? T("Prossime 24 ore") : T("Prossime 12 ore"));
    if (n == 24)
        ui_testo(p, T("barre: probabilità di pioggia"), ui_font('R', 12), t.pioggia, w / 2, y - 18,
                 w / 2 - 16, DESTRA);
    ui_grafico_ore(p, t, m, 8, y, w - 16, h - y - 8, n, h >= 180 ? 3 : 0);
}

/* prossimi giorni: in righe con le barre se il pannello e' alto, in
 * colonne se e' largo */
static void striscia_giorni(QPainter &p, const Tema &t, const meteo_t *m, int w, int h)
{
    if (h >= 180 && w >= 240 && h * 10 >= w * 6) {
        titolo(p, t, 16, 8, T("Settimana"));
        ui_giorni_righe(p, t, m, 14, 32, w - 28, h - 40, std::min(7, (h - 40) / 22));
        return;
    }
    const int n = std::max(3, std::min(7, w / 70));
    const int icona = h >= 200 ? 64 : h >= 135 ? 40 : 24;
    const int alto = std::min(h - 12, 88 + icona);
    ui_giorni_colonne(p, t, m, 6, (h - alto) / 2, w - 12, alto, n, icona);
}

static void blocco(QPainter &p, const Tema &t, const meteo_t *m, int b, int w, int h)
{
    switch (b) {
    case B_VENTO: blocco_vento(p, t, m, w, h); break;
    case B_SOLE: blocco_sole(p, t, m, w, h); break;
    case B_ARIA: blocco_aria(p, t, m, w, h, false); break;
    case B_ARIA_POLLINI: blocco_aria(p, t, m, w, h, true); break;
    case B_POLLINI: blocco_pollini(p, t, m, w, h); break;
    case B_ORE: striscia_ore(p, t, m, w, h); break;
    case B_GIORNI: striscia_giorni(p, t, m, w, h); break;
    default: riquadro(p, t, w, h, testi(b, m));
    }
}

static void pannello(QPainter &p, const Tema &t, const meteo_t *m, int b, const QRect &r, int raggio)
{
    Pannello pan(p, t, r.x(), r.y(), r.width(), r.height(), raggio);
    blocco(p, t, m, b, r.width(), r.height());
}

/* --- disposizione --------------------------------------------------- */

/* n celle a griglia in r: righe e colonne perche' le celle siano il piu'
 * possibile della forma "forma" (larghezza/altezza) e non piu' piccole
 * di min_w x min_h; l'ultima riga, se ha meno celle, le allarga. Quante
 * celle: se non ci stanno tutte, le ultime restano fuori. */
static int griglia(const QRect &r, int n, int min_w, int min_h, double forma, QRect *celle)
{
    for (; n > 0; n--) {
        int righe = 0;
        double meglio = 1e9;
        for (int rr = 1; rr <= n; rr++) {
            const int cc = (n + rr - 1) / rr;
            if ((rr - 1) * cc >= n)
                continue;           /* l'ultima riga sarebbe vuota */
            const int cw = (r.width() - (cc - 1) * G) / cc, ch = (r.height() - (rr - 1) * G) / rr;
            if (cw < min_w || ch < min_h)
                continue;
            const double v = fabs(log((double)cw / ch / forma)) + 0.15 * (rr * cc - n);
            if (v < meglio) {
                meglio = v;
                righe = rr;
            }
        }
        if (!righe)
            continue;
        const int cc = (n + righe - 1) / righe, ch = (r.height() - (righe - 1) * G) / righe;
        for (int i = 0, k = 0; k < righe; k++) {
            const int in_riga = std::min(cc, n - i), cw = (r.width() - (in_riga - 1) * G) / in_riga;
            const int y = r.y() + k * (ch + G);
            const int h = k == righe - 1 ? r.bottom() + 1 - y : ch;
            for (int j = 0; j < in_riga; j++, i++) {
                const int x = r.x() + j * (cw + G);
                celle[i] = QRect(x, y, j == in_riga - 1 ? r.right() + 1 - x : cw, h);
            }
        }
        return n;
    }
    return 0;
}

/* Divide l'altezza h da y fra le parti con pref > 0, in proporzione alle
 * altezze preferite, con G fra l'una e l'altra. */
static void dividi(int y, int h, const int *pref, int n, int *ys, int *hs)
{
    int somma = 0, k = 0;
    for (int i = 0; i < n; i++)
        if (pref[i] > 0) {
            somma += pref[i];
            k++;
        }
    const int libero = h - (k - 1) * G;
    int fatto = 0, j = 0, yy = y;
    for (int i = 0; i < n; i++) {
        hs[i] = 0;
        ys[i] = yy;
        if (pref[i] <= 0)
            continue;
        fatto += pref[i];
        const int fine = y + j++ * G + libero * fatto / somma;
        hs[i] = fine - yy;
        yy = fine + G;
    }
}

/* Adesso in un pannello largo: icona, temperatura in grande e
 * descrizione, al centro; con la citta' anche citta', data e ora in
 * alto. Quando non c'e' altro da mostrare. */
static void adesso_largo(QPainter &p, const Tema &t, const meteo_t *m, const char *citta, int w, int h)
{
    int y0 = 0, alto = h - 26;
    if (citta) {
        una_riga(p, U(citta), 'M', 26, t.testo, 24, 18, w / 2, SINISTRA);
        orologio(p, 'R', 17, 'D', t.testo2, 24, 54, w / 2, SINISTRA);
        orologio(p, 'L', 56, 'O', t.testo, w / 2, 10, w / 2 - 24, DESTRA);
        y0 = 86;
        alto = h - y0 - 26;
    }
    const QString temp = gradi_adesso(m);
    const QFont &ft = ui_font('L', alto >= 300 ? 110 : 84);
    const int icona = alto >= 300 ? 128 : 64, lt = ui_larghezza(ft, temp);
    const int riga = alto >= 300 ? 140 : 104;
    int x = (w - (m->valido ? icona + 28 : 0) - lt) / 2;
    const int y = y0 + std::max(0, (alto - riga - 64) / 2);
    if (m->valido) {
        ui_icona(p, m->codice, m->giorno, icona, x, y + (riga - icona) / 2);
        x += icona + 28;
    }
    ui_testo(p, temp, ft, t.testo, x, y);
    ui_testo(p, descrizione(m), ui_font('M', 24), t.testo, 0, y + riga, w, CENTRO);
    ui_testo(p, percepita(m) + T(" · ") + min_max(m), ui_font('R', 16), t.testo2, 0, y + riga + 34,
             w, CENTRO);
    stato(p, t, 0, h - 24, w, CENTRO);
}

/* --- cielo --------------------------------------------------------- */

static void cielo_adesso(QPainter &p, const Tema &t, const meteo_t *m, int h)
{
    const int y = (h - 220) / 2;
    if (m->valido)
        ui_icona(p, m->codice, m->giorno, 128, 6, y - 4);
    ui_testo(p, gradi_adesso(m), ui_font('L', 76), t.testo, 136, y + 2, 156, CENTRO);
    ui_testo(p, percepita(m), ui_font('R', 15), t.testo2, 136, y + 92, 156, CENTRO);
    ui_testo(p, descrizione(m), ui_font('M', 19), t.testo, 18, y + 130, 270, SINISTRA);
    ui_testo(p, min_max(m), ui_font('R', 15), t.testo2, 18, y + 157, 270, SINISTRA);
    stato(p, t, 18, y + 196, 270, SINISTRA);
}

static void cielo(QPainter &p, const Tema &t, const meteo_t *m, const conf_t *c)
{
    ui_sfondo(p, t);
    {
        Pannello pan(p, t, 10, 10, 780, 48, 14);
        una_riga(p, U(c->citta), 'M', 22, t.testo, 18, 11, 360, SINISTRA);
        orologio(p, 'R', 17, 'D', t.testo2, 380, 15, 290, DESTRA);
        orologio(p, 'M', 26, 'O', t.testo, 680, 8, 84, DESTRA);
    }
    const bool ore = ha(c, DATO_ORE), giorni = ha(c, DATO_GIORNI);
    const int alto = ore || giorni ? 246 : 404;

    /* i riquadri a destra di "adesso"; senza, "adesso" prende la riga */
    int b[N_DATI];
    QRect r[N_DATI];
    const int n = griglia(QRect(320, 66, 470, alto), dettagli(c, b, 0, true), 105, 70, 1.27, r);
    if (n) {
        {
            Pannello pan(p, t, 10, 66, 300, alto, 18);
            cielo_adesso(p, t, m, alto);
        }
        for (int i = 0; i < n; i++)
            pannello(p, t, m, b[i], r[i], 16);
    } else {
        Pannello pan(p, t, 10, 66, 780, alto, 18);
        adesso_largo(p, t, m, nullptr, 780, alto);
    }

    if (ore && giorni) {
        pannello(p, t, m, B_ORE, QRect(10, 320, 440, 150), 18);
        pannello(p, t, m, B_GIORNI, QRect(460, 320, 330, 150), 18);
    } else if (ore || giorni) {
        pannello(p, t, m, ore ? B_ORE : B_GIORNI, QRect(10, 320, 780, 150), 18);
    }
}

/* --- prato --------------------------------------------------------- */

/* una riga di dettaglio nella colonna: nome a sinistra, valore a destra */
static void riga(QPainter &p, const Tema &t, int x, int y, int w, const QString &nome,
                 const QString &valore)
{
    ui_testo(p, nome, ui_font('R', 13), t.testo2, x, y + 1, w, SINISTRA);
    ui_testo(p, valore, ui_font('M', 14), t.testo, x, y, w, DESTRA);
}

/* i dettagli che prato mette in righe nella colonna */
#define PRATO_RIGHE                                                                           \
    ((1u << DATO_UMIDITA) | (1u << DATO_PRESSIONE) | (1u << DATO_VISIBILITA) |               \
     (1u << DATO_VENTO) | (1u << DATO_UV) | (1u << DATO_PIOGGIA))

struct Cella {
    QString nome, valore;
};
struct RigaPrato {
    Cella a, b;
    int n;                      /* celle: 1 (anche "intera") o 2 */
    bool intera;
};

/* Le righe: due mezze per riga, il vento da solo su una riga intera. Con
 * i dati predefiniti: umidita' e rugiada, pressione e nuvole, vento, UV
 * e visibilita'. */
static int righe_prato(const meteo_t *m, const conf_t *c, RigaPrato *r)
{
    struct {
        int dato;
        Cella c;
        bool intera;
    } celle[10];
    int n = 0, nr = 0, attesa = -1;
    auto metti = [&](int d, const QString &nome, const QString &valore, bool intera = false) {
        if (ha(c, d))
            celle[n++] = { d, { nome, m->valido ? valore : T("—") }, intera };
    };
    metti(DATO_UMIDITA, T("Umidità"), ui_num(m->umidita, 0, "%"));
    metti(DATO_UMIDITA, T("Rugiada"), ui_gradi(m->rugiada));
    metti(DATO_PRESSIONE, T("Pressione"), ui_num(m->pressione, 0, ""));
    metti(DATO_VISIBILITA, T("Nuvole"), ui_num(m->nuvole, 0, "%"));
    metti(DATO_VENTO, T("Vento"),
          T("%1 da %2 · raffiche %3").arg(ui_num(m->vento, 0, " km/h"), U(meteo_direzione(m->vento_dir)),
                                         ui_num(m->raffiche, 0, "")),
          true);
    metti(DATO_UV, T("UV"), ui_num(m->uv, 0, ""));
    metti(DATO_VISIBILITA, T("Visibilità"), ui_num(km(m->visibilita), 0, " km"));
    metti(DATO_PIOGGIA, T("Pioggia"), ui_num(m->giorni[0].prec, 1, " mm"));
    metti(DATO_PIOGGIA, T("Probabilità"), ui_num(m->giorni[0].prob, 0, "%"));
    /* una mezza riga rimasta sola aspetta la prossima, anche dopo il vento */
    for (int i = 0; i < n; i++) {
        if (celle[i].intera) {
            r[nr++] = { celle[i].c, {}, 1, true };
        } else if (attesa < 0) {
            attesa = i;
        } else {
            r[nr++] = { celle[attesa].c, celle[i].c, 2, false };
            attesa = -1;
        }
    }
    if (attesa >= 0)
        r[nr++] = { celle[attesa].c, {}, 1, false };
    return nr;
}

static void prato_colonna(QPainter &p, const Tema &t, const meteo_t *m, const conf_t *c, bool righe)
{
    una_riga(p, U(c->citta), 'M', 21, t.testo, 16, 12, 134, SINISTRA);
    orologio(p, 'M', 26, 'O', t.testo, 150, 10, 84, DESTRA);
    orologio(p, 'R', 14, 'D', t.testo2, 16, 40, 220, SINISTRA);

    /* le righe in fondo (fino a 426, poi lo stato), sopra adesso: icona,
     * temperatura, descrizione, alte 250, al centro dello spazio rimasto */
    RigaPrato r[8];
    const int nr = righe ? righe_prato(m, c, r) : 0;
    const int passo = nr > 4 ? 22 : 26, y_righe = 426 - passo * nr;
    const int y = 60 + std::max(0, ((nr ? y_righe - 12 : 426) - 60 - 250) / 2);
    if (m->valido)
        ui_icona(p, m->codice, m->giorno, 128, 61, y);
    ui_testo(p, gradi_adesso(m), ui_font('L', 72), t.testo, 0, y + 122, 250, CENTRO);
    ui_testo(p, descrizione(m), ui_font('M', 18), t.testo, 0, y + 206, 250, CENTRO);
    ui_testo(p, percepita(m) + T(" · ") + min_max(m), ui_font('R', 13), t.testo2, 0, y + 232, 250,
             CENTRO);

    const int c1 = 16, c2 = 132, cw = 102;
    for (int i = 0; i < nr; i++) {
        const int yr = y_righe + i * passo;
        if (r[i].intera) {
            riga(p, t, c1, yr, c2 + cw - c1, r[i].a.nome, r[i].a.valore);
            continue;
        }
        riga(p, t, c1, yr, cw, r[i].a.nome, r[i].a.valore);
        if (r[i].n == 2)
            riga(p, t, c2, yr, cw, r[i].b.nome, r[i].b.valore);
    }
    stato(p, t, 12, 432, 228, SINISTRA);
}

static void prato(QPainter &p, const Tema &t, const meteo_t *m, const conf_t *c)
{
    ui_sfondo(p, t);
    const bool ore = ha(c, DATO_ORE), giorni = ha(c, DATO_GIORNI);

    /* a destra: prossime ore, i riquadri (sole, aria, pollini), giorni.
     * Se a destra non c'e' niente, i dettagli delle righe diventano
     * riquadri a destra; se non c'e' proprio niente, adesso in grande. */
    int b[N_DATI];
    int n = dettagli(c, b, PRATO_RIGHE, true);
    bool righe = true;
    if (!ore && !giorni && !n) {
        n = dettagli(c, b, 0, true);
        righe = false;
    }
    if (!ore && !giorni && !n) {
        Pannello pan(p, t, 10, 10, 780, 460, 20);
        adesso_largo(p, t, m, c->citta, 780, 460);
        return;
    }
    {
        Pannello pan(p, t, 10, 10, 250, 460, 20);
        prato_colonna(p, t, m, c, righe);
    }
    const int pref[3] = { ore ? 200 : 0, n ? 130 : 0, giorni ? 110 : 0 };
    int ys[3], hs[3];
    dividi(10, 460, pref, 3, ys, hs);
    if (ore)
        pannello(p, t, m, B_ORE, QRect(270, ys[0], 520, hs[0]), 18);
    if (n) {
        QRect r[N_DATI];
        const int k = griglia(QRect(270, ys[1], 520, hs[1]), n, 120, 90, 1.9, r);
        for (int i = 0; i < k; i++)
            pannello(p, t, m, b[i], r[i], 18);
    }
    if (giorni)
        pannello(p, t, m, B_GIORNI, QRect(270, ys[2], 520, hs[2]), 18);
}

/* --- acqua --------------------------------------------------------- */

static void acqua_adesso(QPainter &p, const Tema &t, const meteo_t *m, const conf_t *c, int h)
{
    const int y = (h - 200) / 2;
    if (m->valido)
        ui_icona(p, m->codice, m->giorno, 128, 12, y + 36);
    ui_testo(p, gradi_adesso(m), ui_font('L', 84), t.testo, 150, y + 12);
    ui_testo(p, percepita(m), ui_font('R', 16), t.testo2, 156, y + 108);
    ui_testo(p, descrizione(m), ui_font('M', 21), t.testo, 156, y + 132, 300, SINISTRA);
    ui_testo(p, min_max(m) + (ha(c, DATO_PIOGGIA) ? T(" · ") + pioggia_oggi(m) : QString()),
             ui_font('R', 15), t.testo2, 156, y + 162, 300, SINISTRA);
}

static void acqua_orologio(QPainter &p, const Tema &t, const meteo_t *m, const conf_t *c, int w,
                           int h)
{
    const bool sole = ha(c, DATO_SOLE), luna = sole && h >= 230;
    const int y = (h - (luna ? 222 : sole ? 194 : 168)) / 2;
    orologio(p, 'L', 64, 'O', t.testo, 0, y + 8, w, CENTRO);
    orologio(p, 'R', 16, 'D', t.testo2, 0, y + 86, w, CENTRO);
    una_riga(p, U(c->citta), 'M', 18, t.accento, 10, y + 110, w - 20, CENTRO);
    int ys = y + 142;
    if (sole) {
        ui_testo(p, T("Alba %1 · Tramonto %2").arg(ui_ora(m->giorni[0].alba), ui_ora(m->giorni[0].tramonto)),
                 ui_font('R', 14), t.testo2, 0, ys, w, CENTRO);
        ys += 26;
    }
    if (luna) {
        ui_testo(p, ui_luna(), ui_font('R', 14), t.testo2, 0, ys, w, CENTRO);
        ys += 28;
    }
    stato(p, t, 10, ys + 2, w - 20, CENTRO);
}

static void acqua(QPainter &p, const Tema &t, const meteo_t *m, const conf_t *c)
{
    ui_sfondo(p, t);
    const bool ore = ha(c, DATO_ORE), giorni = ha(c, DATO_GIORNI), strisce = ore || giorni;
    /* sole e pioggia vanno nei pannelli in alto, aria e pollini in due bolle */
    int b[N_DATI];
    const int n = dettagli(c, b, (1u << DATO_SOLE) | (1u << DATO_PIOGGIA), false);
    const int alto = n ? 200 : strisce ? 330 : 460, alto_bolle = strisce ? 120 : 250;
    {
        Pannello pan(p, t, 10, 10, 470, alto, 26);
        acqua_adesso(p, t, m, c, alto);
    }
    {
        Pannello pan(p, t, 490, 10, 300, alto, 26);
        acqua_orologio(p, t, m, c, 300, alto);
    }
    if (n) {
        QRect r[N_DATI];
        const int k = griglia(QRect(10, 220, 780, alto_bolle), n, 84, 84, 1.0, r);
        for (int i = 0; i < k; i++) {
            const int d = std::min(std::min(r[i].width(), r[i].height()), 150);
            bolla(p, t, r[i].x() + (r[i].width() - d) / 2, r[i].y() + (r[i].height() - d) / 2, d,
                  testi(b[i], m));
        }
    }
    if (ore && giorni) {
        pannello(p, t, m, B_ORE, QRect(10, 350, 470, 120), 22);
        pannello(p, t, m, B_GIORNI, QRect(490, 350, 300, 120), 22);
    } else if (strisce) {
        pannello(p, t, m, ore ? B_ORE : B_GIORNI, QRect(10, 350, 780, 120), 22);
    }
}

/* --- aurora -------------------------------------------------------- */

/* Le celle di aurora hanno il disegno pensato per 253 x 225 (sei celle):
 * piu' grandi, il contenuto sta al centro. */
static void al_centro(QPainter &p, int w, int h, int cw, int ch)
{
    p.translate(std::max(0, (w - cw) / 2), std::max(0, (h - ch) / 2));
}

static void aurora_adesso(QPainter &p, const Tema &t, const meteo_t *m, const conf_t *c, int w,
                          int h)
{
    const bool um = ha(c, DATO_UMIDITA), pr = ha(c, DATO_PRESSIONE);
    al_centro(p, w, h, 253, um || pr ? 214 : 148);
    if (m->valido)
        ui_icona(p, m->codice, m->giorno, 64, 12, 10);
    ui_testo(p, gradi_adesso(m), ui_font('L', 58), t.testo, 88, 2, 150, SINISTRA);
    ui_testo(p, percepita(m), ui_font('R', 14), t.testo2, 92, 70, 150, SINISTRA);
    ui_testo(p, descrizione(m), ui_font('M', 17), t.testo, 14, 94, 225, SINISTRA);
    ui_testo(p, min_max(m), ui_font('R', 14), t.testo2, 14, 118, 225, SINISTRA);
    int x = 14;
    if (um) {
        ui_dato(p, t, x, 146, 110, T("Umidità"), m->valido ? ui_num(m->umidita, 0, "%") : T("—"),
                T("rugiada ") + ui_gradi(m->rugiada));
        x = 132;
    }
    if (pr)
        ui_dato(p, t, x, 146, 110, T("Pressione"), m->valido ? ui_num(m->pressione, 0, " hPa") : T("—"),
                T("al suolo ") + ui_num(m->pressione_suolo, 0, ""));
}

static void aurora_orologio(QPainter &p, const Tema &t, const meteo_t *m, const conf_t *c, int w,
                            int h)
{
    const bool sole = ha(c, DATO_SOLE);
    p.translate(0, std::max(0, (h - (sole ? 214 : 166)) / 2));
    orologio(p, 'L', 64, 'O', t.testo, 0, 6, w, CENTRO);
    orologio(p, 'R', 16, 'D', t.testo2, 0, 84, w, CENTRO);
    una_riga(p, U(c->citta), 'M', 18, t.accento, 10, 108, w - 20, CENTRO);
    int y = 140;
    if (sole) {
        ui_testo(p, T("Alba %1 · Tramonto %2").arg(ui_ora(m->giorni[0].alba), ui_ora(m->giorni[0].tramonto)),
                 ui_font('R', 14), t.testo2, 0, y, w, CENTRO);
        ui_testo(p, ui_luna(), ui_font('R', 14), t.testo2, 0, y + 22, w, CENTRO);
        y += 52;
    }
    stato(p, t, 8, y, w - 16, CENTRO);
}

static void aurora_vento(QPainter &p, const Tema &t, const meteo_t *m, const conf_t *c, int w, int h)
{
    const bool ve = ha(c, DATO_VENTO), uv = ha(c, DATO_UV), vi = ha(c, DATO_VISIBILITA);
    al_centro(p, w, h, 253, 225);
    if (!ve) {
        /* senza vento, UV e visibilita' in grande */
        int y = uv && vi ? 30 : 80;
        if (uv) {
            ui_dato(p, t, 20, y, 213, T("Indice UV"), ui_num(m->uv, 0, ""),
                    U(meteo_categoria_uv(m->uv)) + T(" · max ") + ui_num(m->giorni[0].uv_max, 0, ""));
            y += 90;
        }
        if (vi)
            ui_dato(p, t, 20, y, 213, T("Visibilità"), ui_num(km(m->visibilita), 0, " km"),
                    T("nuvole ") + ui_num(m->nuvole, 0, "%"));
        return;
    }
    titolo(p, t, 16, 10, T("Vento"));
    ui_bussola(p, t, m, 74, uv || vi ? 104 : 116, 58);
    const int y = uv || vi ? 0 : 12;
    ui_testo(p, vento(m), ui_font('M', 22), t.testo, 142, 64 + y, 100, SINISTRA);
    ui_testo(p, T("da ") + U(meteo_direzione(m->vento_dir)), ui_font('R', 14), t.testo2, 142, 92 + y,
             100, SINISTRA);
    ui_testo(p, T("raffiche ") + ui_num(m->raffiche, 0, ""), ui_font('R', 14), t.testo2, 142, 112 + y,
             100, SINISTRA);
    if (uv)
        ui_testo(p, T("UV %1 %2").arg(ui_num(m->uv, 0, ""), U(meteo_categoria_uv(m->uv))),
                 ui_font('R', 14), t.testo2, 16, 192, 120, SINISTRA);
    if (vi)
        ui_testo(p, T("Visib. ") + ui_num(km(m->visibilita), 0, " km"), ui_font('R', 14), t.testo2,
                 uv ? 130 : 16, 192, uv ? 107 : 221, uv ? DESTRA : SINISTRA);
}

static void aurora_aria(QPainter &p, const Tema &t, const meteo_t *m, const conf_t *c, int w, int h)
{
    const bool ar = ha(c, DATO_ARIA), po = ha(c, DATO_POLLINI), pi = ha(c, DATO_PIOGGIA);
    if (!ar && !po) {
        riquadro(p, t, w, h, testi(B_PIOGGIA, m));
        return;
    }
    /* alta piu' di 225, il contenuto sta al centro */
    const int hc = std::min(h, 225);
    p.translate(0, (h - hc) / 2);
    if (!ar) {
        p.save();
        blocco_pollini(p, t, m, w, pi ? hc - 30 : hc);
        p.restore();
    } else {
        titolo(p, t, 16, 10, po ? T("Aria e pollini") : T("Qualità dell'aria"));
        ui_aria(p, t, m, 16, 44, w - 32, 120, po);
    }
    if (pi)
        ui_testo(p, T("Pioggia oggi %1 · %2").arg(ui_num(m->giorni[0].prec, 1, " mm"),
                                                  ui_num(m->giorni[0].prob, 0, "%")),
                 ui_font('R', 14), t.testo2, 16, hc - 39, w - 32, SINISTRA);
}

static void aurora(QPainter &p, const Tema &t, const meteo_t *m, const conf_t *c)
{
    enum { C_ADESSO, C_OROLOGIO, C_VENTO, C_ORE, C_ARIA, C_GIORNI };
    ui_sfondo(p, t);
    int celle[6], n = 0;
    celle[n++] = C_ADESSO;
    celle[n++] = C_OROLOGIO;
    if (ha(c, DATO_VENTO) || ha(c, DATO_UV) || ha(c, DATO_VISIBILITA))
        celle[n++] = C_VENTO;
    if (ha(c, DATO_ORE))
        celle[n++] = C_ORE;
    if (ha(c, DATO_ARIA) || ha(c, DATO_POLLINI) || ha(c, DATO_PIOGGIA))
        celle[n++] = C_ARIA;
    if (ha(c, DATO_GIORNI))
        celle[n++] = C_GIORNI;
    QRect r[6];
    n = griglia(QRect(10, 10, 780, 460), n, 200, 150, 1.12, r);
    for (int i = 0; i < n; i++) {
        const int w = r[i].width(), h = r[i].height();
        Pannello pan(p, t, r[i].x(), r[i].y(), w, h, 18);
        switch (celle[i]) {
        case C_ADESSO: aurora_adesso(p, t, m, c, w, h); break;
        case C_OROLOGIO: aurora_orologio(p, t, m, c, w, h); break;
        case C_VENTO: aurora_vento(p, t, m, c, w, h); break;
        case C_ORE: striscia_ore(p, t, m, w, h); break;
        case C_ARIA: aurora_aria(p, t, m, c, w, h); break;
        case C_GIORNI: striscia_giorni(p, t, m, w, h); break;
        }
    }
}

const tema_t temi[] = {
    { "cielo", "Cielo: adesso, i riquadri dei dettagli, ore e giorni in basso", &stile_cielo, cielo },
    { "prato", "Prato: colonna con i dettagli, a destra ore, sole, aria e giorni", &stile_prato, prato },
    { "acqua", "Acqua: i dettagli in bolle, ore e giorni in basso", &stile_acqua, acqua },
    { "aurora", "Aurora: riquadri scuri tutti uguali", &stile_aurora, aurora },
};
const int n_temi = sizeof(temi) / sizeof(temi[0]);

int tema_cerca(const char *nome)
{
    for (int i = 0; i < n_temi; i++)
        if (!strcmp(temi[i].nome, nome))
            return i;
    return -1;
}
