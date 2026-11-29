/*
 * meteo - lettura delle risposte di Open-Meteo e descrizioni.
 *
 * Le ore arrivano come testo locale ("2026-10-11T23:30", fuso
 * Europe/Rome chiesto nella richiesta) e si convertono con mktime: il
 * fuso del sistema deve essere lo stesso (lo e': DEFAULT_TIMEZONE della
 * distro).
 */
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "meteo.h"

static double numero(const QJsonObject &o, const char *nome)
{
    const QJsonValue v = o.value(QLatin1String(nome));
    return v.isDouble() ? v.toDouble() : METEO_ND;
}

static double elemento(const QJsonObject &o, const char *nome, int i)
{
    const QJsonValue v = o.value(QLatin1String(nome)).toArray().at(i);
    return v.isDouble() ? v.toDouble() : METEO_ND;
}

/* il testo, da un array (i >= 0) o dal campo stesso (i < 0) */
static QByteArray testo(const QJsonObject &o, const char *nome, int i)
{
    const QJsonValue a = o.value(QLatin1String(nome));
    const QJsonValue v = i >= 0 ? a.toArray().at(i) : a;
    return v.isString() ? v.toString().toLatin1() : QByteArray();
}

/* "AAAA-MM-GG" oppure "AAAA-MM-GGThh:mm", ora locale -> time_t */
static time_t ora_locale(const QByteArray &s)
{
    struct tm tm = {};
    if (s.isEmpty())
        return 0;
    if (sscanf(s.constData(), "%d-%d-%dT%d:%d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday,
               &tm.tm_hour, &tm.tm_min) < 3)
        return 0;
    tm.tm_year -= 1900;
    tm.tm_mon -= 1;
    tm.tm_isdst = -1;
    return mktime(&tm);
}

static int intero(double v, int predefinito)
{
    return v == METEO_ND ? predefinito : (int)v;
}

static void leggi_aria(meteo_t *m, const QByteArray &aria)
{
    static const char *pollini[METEO_POLLINI] = {
        "alder_pollen", "birch_pollen", "grass_pollen",
        "mugwort_pollen", "olive_pollen", "ragweed_pollen",
    };
    const QJsonValue c = QJsonDocument::fromJson(aria).object().value(QLatin1String("current"));

    m->aria_valida = 0;
    for (int i = 0; i < METEO_POLLINI; i++)
        m->pollini[i] = METEO_ND;
    if (c.isObject()) {
        const QJsonObject o = c.toObject();
        m->aqi = numero(o, "european_aqi");
        m->pm10 = numero(o, "pm10");
        m->pm25 = numero(o, "pm2_5");
        m->ozono = numero(o, "ozone");
        m->no2 = numero(o, "nitrogen_dioxide");
        m->so2 = numero(o, "sulphur_dioxide");
        m->co = numero(o, "carbon_monoxide");
        for (int i = 0; i < METEO_POLLINI; i++)
            m->pollini[i] = numero(o, pollini[i]);
        m->aria_valida = m->aqi != METEO_ND;
    }
}

int meteo_leggi(meteo_t *m, const QByteArray &previsioni, const QByteArray &aria)
{
    const QJsonObject radice = QJsonDocument::fromJson(previsioni).object();
    const QJsonValue cv = radice.value(QLatin1String("current"));
    const QJsonValue hv = radice.value(QLatin1String("hourly"));
    const QJsonValue dv = radice.value(QLatin1String("daily"));

    memset(m, 0, sizeof(*m));
    if (!cv.isObject() || !hv.isObject() || !dv.isObject())
        return -1;
    const QJsonObject c = cv.toObject(), h = hv.toObject(), d = dv.toObject();

    m->ora_dati = ora_locale(testo(c, "time", -1));
    m->temp = numero(c, "temperature_2m");
    m->percepita = numero(c, "apparent_temperature");
    m->umidita = numero(c, "relative_humidity_2m");
    m->rugiada = numero(c, "dew_point_2m");
    m->pressione = numero(c, "pressure_msl");
    m->pressione_suolo = numero(c, "surface_pressure");
    m->vento = numero(c, "wind_speed_10m");
    m->vento_dir = numero(c, "wind_direction_10m");
    m->raffiche = numero(c, "wind_gusts_10m");
    m->nuvole = numero(c, "cloud_cover");
    m->visibilita = numero(c, "visibility");
    m->uv = numero(c, "uv_index");
    m->precipitazione = numero(c, "precipitation");
    m->pioggia = numero(c, "rain");
    m->rovesci = numero(c, "showers");
    m->neve = numero(c, "snowfall");
    m->codice = intero(numero(c, "weather_code"), 0);
    m->giorno = intero(numero(c, "is_day"), 1);

    m->n_ore = (int)h.value(QLatin1String("time")).toArray().size();
    if (m->n_ore > METEO_ORE)
        m->n_ore = METEO_ORE;
    for (int i = 0; i < m->n_ore; i++) {
        meteo_ora_t *o = &m->ore[i];
        time_t t = ora_locale(testo(h, "time", i));
        struct tm tm;
        localtime_r(&t, &tm);
        o->ora = tm.tm_hour;
        o->temp = elemento(h, "temperature_2m", i);
        o->prob = elemento(h, "precipitation_probability", i);
        o->prec = elemento(h, "precipitation", i);
        o->codice = intero(elemento(h, "weather_code", i), 0);
        o->giorno = intero(elemento(h, "is_day", i), 1);
    }

    m->n_giorni = (int)d.value(QLatin1String("time")).toArray().size();
    if (m->n_giorni > METEO_GIORNI)
        m->n_giorni = METEO_GIORNI;
    for (int i = 0; i < m->n_giorni; i++) {
        meteo_giorno_t *g = &m->giorni[i];
        g->data = ora_locale(testo(d, "time", i));
        g->codice = intero(elemento(d, "weather_code", i), 0);
        g->tmax = elemento(d, "temperature_2m_max", i);
        g->tmin = elemento(d, "temperature_2m_min", i);
        g->perc_max = elemento(d, "apparent_temperature_max", i);
        g->perc_min = elemento(d, "apparent_temperature_min", i);
        g->prec = elemento(d, "precipitation_sum", i);
        g->prec_ore = elemento(d, "precipitation_hours", i);
        g->prob = elemento(d, "precipitation_probability_max", i);
        g->vento_max = elemento(d, "wind_speed_10m_max", i);
        g->raffiche_max = elemento(d, "wind_gusts_10m_max", i);
        g->vento_dir = elemento(d, "wind_direction_10m_dominant", i);
        g->uv_max = elemento(d, "uv_index_max", i);
        g->luce_s = elemento(d, "daylight_duration", i);
        g->sole_s = elemento(d, "sunshine_duration", i);
        g->alba = ora_locale(testo(d, "sunrise", i));
        g->tramonto = ora_locale(testo(d, "sunset", i));
    }

    leggi_aria(m, aria);
    m->valido = m->temp != METEO_ND && m->n_giorni > 0;
    return m->valido ? 0 : -1;
}

QString meteo_cartella_cache()
{
    const QByteArray casa = qgetenv("HOME");
    return QString::fromLocal8Bit(casa.isEmpty() ? QByteArray("/tmp") : casa) +
           QStringLiteral("/.cache/meteo");
}

static QByteArray leggi_file(const QString &p)
{
    QFile f(p);
    if (!f.open(QIODevice::ReadOnly) || f.size() <= 0 || f.size() > (1 << 20))
        return QByteArray();
    return f.readAll();
}

bool meteo_stesso_luogo(const QByteArray &previsioni, double lat, double lon)
{
    const QJsonObject o = QJsonDocument::fromJson(previsioni).object();
    const QJsonValue a = o.value(QLatin1String("latitude")), b = o.value(QLatin1String("longitude"));
    if (!a.isDouble() || !b.isDouble())
        return true;
    return fabs(a.toDouble() - lat) < 0.1 && fabs(b.toDouble() - lon) < 0.1;
}

int meteo_leggi_cache(meteo_t *m, double lat, double lon)
{
    const QString c = meteo_cartella_cache();
    const QByteArray prev = leggi_file(c + QStringLiteral("/previsioni.json"));
    if (prev.isEmpty() || !meteo_stesso_luogo(prev, lat, lon)) {
        memset(m, 0, sizeof(*m));
        return -1;
    }
    return meteo_leggi(m, prev, leggi_file(c + QStringLiteral("/aria.json")));
}

/* --- descrizioni --------------------------------------------------- */

const char *meteo_descrizione(int c)
{
    switch (c) {
    case 0: return "Sereno";
    case 1: return "Quasi sereno";
    case 2: return "Parzialmente nuvoloso";
    case 3: return "Coperto";
    case 45: return "Nebbia";
    case 48: return "Nebbia con brina";
    case 51: return "Pioviggine debole";
    case 53: return "Pioviggine";
    case 55: return "Pioviggine intensa";
    case 56: case 57: return "Pioviggine gelata";
    case 61: return "Pioggia debole";
    case 63: return "Pioggia";
    case 65: return "Pioggia forte";
    case 66: case 67: return "Pioggia gelata";
    case 71: return "Neve debole";
    case 73: return "Neve";
    case 75: return "Neve forte";
    case 77: return "Nevischio";
    case 80: return "Rovesci deboli";
    case 81: return "Rovesci";
    case 82: return "Rovesci violenti";
    case 85: case 86: return "Rovesci di neve";
    case 95: return "Temporale";
    case 96: case 99: return "Temporale con grandine";
    default: return "";
    }
}

const char *meteo_icona(int c, int giorno)
{
    if (c == 0)
        return giorno ? "sole" : "luna";
    if (c == 1 || c == 2)
        return giorno ? "sole-nuvola" : "luna-nuvola";
    if (c == 3)
        return "nuvola";
    if (c == 45 || c == 48)
        return "nebbia";
    if (c >= 51 && c <= 57)
        return "pioviggine";
    if ((c >= 61 && c <= 67) || (c >= 80 && c <= 82))
        return "pioggia";
    if ((c >= 71 && c <= 77) || c == 85 || c == 86)
        return "neve";
    if (c >= 95)
        return "temporale";
    return "nuvola";
}

const char *meteo_direzione(double gradi)
{
    static const char *nomi[8] = { "N", "NE", "E", "SE", "S", "SO", "O", "NO" };
    if (gradi == METEO_ND)
        return "";
    return nomi[(int)floor(fmod(gradi + 22.5 + 360.0, 360.0) / 45.0) % 8];
}

const char *meteo_categoria_uv(double uv)
{
    if (uv == METEO_ND) return "";
    if (uv < 3) return "Basso";
    if (uv < 6) return "Moderato";
    if (uv < 8) return "Alto";
    if (uv < 11) return "Molto alto";
    return "Estremo";
}

int meteo_livello_aqi(double aqi)
{
    if (aqi < 20) return 0;
    if (aqi < 40) return 1;
    if (aqi < 60) return 2;
    if (aqi < 80) return 3;
    if (aqi < 100) return 4;
    return 5;
}

const char *meteo_categoria_aqi(double aqi)
{
    static const char *nomi[6] = {
        "Buona", "Discreta", "Moderata", "Scadente", "Molto scadente", "Pessima",
    };
    return aqi == METEO_ND ? "" : nomi[meteo_livello_aqi(aqi)];
}

const char *meteo_nome_polline(int i)
{
    static const char *nomi[METEO_POLLINI] = {
        "Ontano", "Betulla", "Graminacee", "Artemisia", "Olivo", "Ambrosia",
    };
    return i >= 0 && i < METEO_POLLINI ? nomi[i] : "";
}

const char *meteo_giorno_settimana(time_t t, int breve)
{
    static const char *lunghi[7] = {
        "Domenica", "Lunedì", "Martedì", "Mercoledì", "Giovedì", "Venerdì", "Sabato",
    };
    static const char *brevi[7] = { "Dom", "Lun", "Mar", "Mer", "Gio", "Ven", "Sab" };
    struct tm tm;
    localtime_r(&t, &tm);
    return breve ? brevi[tm.tm_wday] : lunghi[tm.tm_wday];
}

const char *meteo_mese(time_t t)
{
    static const char *mesi[12] = {
        "gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno", "luglio",
        "agosto", "settembre", "ottobre", "novembre", "dicembre",
    };
    struct tm tm;
    localtime_r(&t, &tm);
    return mesi[tm.tm_mon];
}

void meteo_luna(time_t t, double *illuminazione, const char **nome)
{
    static const char *fasi[8] = {
        "Luna nuova", "Falce crescente", "Primo quarto", "Gibbosa crescente",
        "Luna piena", "Gibbosa calante", "Ultimo quarto", "Falce calante",
    };
    /* luna nuova di riferimento: 6 gennaio 2000, 18:14 UTC */
    const double sinodico = 29.530588853;
    double giorni = (double)(t - 947182440) / 86400.0;
    double eta = fmod(giorni, sinodico);
    if (eta < 0)
        eta += sinodico;
    if (illuminazione)
        *illuminazione = (1.0 - cos(2.0 * M_PI * eta / sinodico)) / 2.0;
    if (nome)
        *nome = fasi[(int)floor(eta / sinodico * 8.0 + 0.5) % 8];
}
