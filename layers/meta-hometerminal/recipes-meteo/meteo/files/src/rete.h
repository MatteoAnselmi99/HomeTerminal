/*
 * meteo - download dei dati da Open-Meteo, senza fermare
 * l'interfaccia (QNetworkAccessManager: tutto nel ciclo degli eventi,
 * nessun thread nostro).
 *
 * Ogni 30 minuti se l'ultimo download e' riuscito, ogni minuto se e'
 * fallito. L'ultima risposta buona resta su disco (cache) e alla
 * partenza si mostra subito, anche senza rete (se e' dello stesso
 * luogo); il menu la usa per la sua anteprima.
 *
 * Senza cartella niente cache (meteo-imposta, per l'anteprima).
 */
#ifndef RETE_H
#define RETE_H

#include <QByteArray>
#include <QNetworkAccessManager>
#include <QString>
#include <QTimer>
#include <ctime>
#include <functional>

#define RETE_INTERVALLO   (30 * 60)   /* secondi fra due aggiornamenti */
#define RETE_RIPROVA      60          /* secondi fra due tentativi falliti */

class Rete : public QObject {
public:
    /* aria: anche qualita' dell'aria e pollini (un secondo servizio) */
    Rete(double latitudine, double longitudine, const QString &cache, bool aria = true);
    /* l'ultima risposta salvata (se c'e') e il primo download */
    void avvia();

    /* dati nuovi: le due risposte JSON (aria puo' essere vuota) */
    std::function<void(const QByteArray &previsioni, const QByteArray &aria)> nuovi;
    /* cambiato lo stato qui sotto */
    std::function<void()> cambiato;

    time_t ultimo_ok = 0;       /* ultimo download riuscito (0 = mai) */
    bool errore = false;        /* l'ultimo tentativo e' fallito */
    time_t prossimo = 0;        /* quando sara' il prossimo */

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
