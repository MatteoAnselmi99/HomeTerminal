/*
 * meteo - download da Open-Meteo (vedi rete.h).
 *
 * Due servizi, entrambi senza chiave e solo in https:
 *   api.open-meteo.com              previsioni (adesso, 24 ore, 7 giorni)
 *   air-quality-api.open-meteo.com  qualita' dell'aria e pollini
 * Conta solo il primo: se l'aria non arriva si tiene l'ultima buona.
 */
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSaveFile>
#include <cstdio>

#include "meteo.h"
#include "rete.h"

Rete::Rete(double lat, double lon, const QString &cache, bool aria)
    : cartella_(cache), lat_(lat), lon_(lon)
{
    url_previsioni_ = QString::asprintf(
        "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
        "&timezone=Europe%%2FRome&wind_speed_unit=kmh&forecast_days=7&forecast_hours=24"
        "&current=temperature_2m,relative_humidity_2m,apparent_temperature,dew_point_2m,"
        "is_day,precipitation,rain,showers,snowfall,weather_code,cloud_cover,pressure_msl,"
        "surface_pressure,wind_speed_10m,wind_direction_10m,wind_gusts_10m,visibility,uv_index"
        "&hourly=temperature_2m,precipitation_probability,precipitation,weather_code,is_day"
        "&daily=weather_code,temperature_2m_max,temperature_2m_min,apparent_temperature_max,"
        "apparent_temperature_min,sunrise,sunset,daylight_duration,sunshine_duration,"
        "uv_index_max,precipitation_sum,precipitation_hours,precipitation_probability_max,"
        "wind_speed_10m_max,wind_gusts_10m_max,wind_direction_10m_dominant",
        lat, lon);
    url_aria_ = QString::asprintf(
        "https://air-quality-api.open-meteo.com/v1/air-quality?latitude=%.4f&longitude=%.4f"
        "&timezone=Europe%%2FRome&current=european_aqi,pm10,pm2_5,ozone,nitrogen_dioxide,"
        "sulphur_dioxide,carbon_monoxide,alder_pollen,birch_pollen,grass_pollen,"
        "mugwort_pollen,olive_pollen,ragweed_pollen",
        lat, lon);
    /* senza aria e pollini sulla schermata il secondo servizio non serve */
    if (!aria)
        url_aria_.clear();
    if (!cartella_.isEmpty())
        QDir().mkpath(cartella_);
    timer_.setSingleShot(true);
    connect(&timer_, &QTimer::timeout, this, [this] { scarica(); });
}

void Rete::avvia()
{
    /* All'avvio, se c'e', l'ultima risposta salvata: lo schermo non resta
     * vuoto mentre si aspetta la rete. */
    time_t quando = 0;
    const QByteArray prev = leggi("previsioni.json", &quando);
    aria_buona_ = leggi("aria.json", nullptr);
    if (!prev.isEmpty() && !meteo_stesso_luogo(prev, lat_, lon_)) {
        /* di un'altra citta': si aspettano i dati nuovi */
        aria_buona_.clear();
    } else if (!prev.isEmpty()) {
        ultimo_ok = quando;
        if (nuovi)
            nuovi(prev, aria_buona_);
    }
    scarica();
}

static QNetworkRequest richiesta(const QString &url)
{
    QNetworkRequest r{QUrl(url)};
    r.setHeader(QNetworkRequest::UserAgentHeader, QByteArrayLiteral("meteo/1.0"));
    r.setTransferTimeout(30000);
    return r;
}

/* La risposta solo se HTTP 200 e JSON con "current". */
static QByteArray valida(QNetworkReply *r)
{
    const int http = r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray dati = r->readAll();
    if (r->error() != QNetworkReply::NoError || http != 200) {
        fprintf(stderr, "meteo: %s: %s (HTTP %d)\n",
                r->url().host().toLocal8Bit().constData(),
                r->errorString().toLocal8Bit().constData(), http);
        return QByteArray();
    }
    if (!QJsonDocument::fromJson(dati).object().contains(QLatin1String("current"))) {
        fprintf(stderr, "meteo: %s: JSON senza \"current\"\n",
                r->url().host().toLocal8Bit().constData());
        return QByteArray();
    }
    return dati;
}

void Rete::scarica()
{
    QNetworkReply *r = nam_.get(richiesta(url_previsioni_));
    connect(r, &QNetworkReply::finished, this, [this, r] {
        r->deleteLater();
        const QByteArray prev = valida(r);
        if (prev.isEmpty()) {
            fallito();
            return;
        }
        if (url_aria_.isEmpty()) {
            riuscito(prev, QByteArray());
            return;
        }
        QNetworkReply *a = nam_.get(richiesta(url_aria_));
        connect(a, &QNetworkReply::finished, this, [this, a, prev] {
            a->deleteLater();
            riuscito(prev, valida(a));
        });
    });
}

void Rete::riuscito(const QByteArray &prev, const QByteArray &aria)
{
    const time_t ora = time(nullptr);
    if (!aria.isEmpty()) {
        aria_buona_ = aria;
        salva("aria.json", aria);
    }
    salva("previsioni.json", prev);
    ultimo_ok = ora;
    errore = false;
    prossimo = ora + RETE_INTERVALLO;
    timer_.start(RETE_INTERVALLO * 1000);
    if (nuovi)
        nuovi(prev, aria_buona_);
    if (cambiato)
        cambiato();
}

void Rete::fallito()
{
    errore = true;
    prossimo = time(nullptr) + RETE_RIPROVA;
    timer_.start(RETE_RIPROVA * 1000);
    if (cambiato)
        cambiato();
}

QByteArray Rete::leggi(const char *nome, time_t *quando)
{
    if (cartella_.isEmpty())
        return QByteArray();
    QFile f(cartella_ + QLatin1Char('/') + QLatin1String(nome));
    if (!f.open(QIODevice::ReadOnly) || f.size() <= 0 || f.size() > (1 << 20))
        return QByteArray();
    if (quando)
        *quando = QFileInfo(f).lastModified().toSecsSinceEpoch();
    return f.readAll();
}

void Rete::salva(const char *nome, const QByteArray &dati)
{
    if (cartella_.isEmpty())
        return;
    /* scritto accanto e poi rinominato: il menu non legge mai mezzo file */
    QSaveFile f(cartella_ + QLatin1Char('/') + QLatin1String(nome));
    if (f.open(QIODevice::WriteOnly) && f.write(dati) == dati.size())
        f.commit();
}
