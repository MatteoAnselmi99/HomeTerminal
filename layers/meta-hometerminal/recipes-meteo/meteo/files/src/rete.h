/* Network requests to Open-Meteo. */

#ifndef RETE_H
#define RETE_H

#include <QByteArray>
#include <QNetworkAccessManager>
#include <QString>
#include <QTimer>
#include <ctime>
#include <functional>

#define RETE_INTERVALLO   (30 * 60)
#define RETE_RIPROVA      60

class Rete : public QObject {
public:
    Rete(double latitudine, double longitudine, const QString &cache, bool aria = true);
    void avvia();

    std::function<void(const QByteArray &previsioni, const QByteArray &aria)> nuovi;
    std::function<void()> cambiato;

    time_t ultimo_ok = 0;
    bool errore = false;
    time_t prossimo = 0;

private:
    void scarica();
    void riuscito(const QByteArray &previsioni, const QByteArray &aria);
    void fallito();
    QByteArray leggi(const char *nome, time_t *quando);
    void salva(const char *nome, const QByteArray &dati);

    QNetworkAccessManager nam_;
    QTimer timer_;
    QString url_previsioni_, url_aria_, cartella_;
    double lat_, lon_;
    QByteArray aria_buona_;
};

#endif
