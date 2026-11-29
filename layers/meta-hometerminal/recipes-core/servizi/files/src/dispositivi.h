/* Devices seen by monitord (MAC, IP, name) and the last scan time. */

#ifndef DISPOSITIVI_H
#define DISPOSITIVI_H

#include <QString>
#include <QVector>

struct Dispositivo {
    QString mac, ip, nome;
    qint64 primo = 0, ultimo = 0;
    bool presente = false, nuovo = false;
};

QVector<Dispositivo> leggi_dispositivi();

struct StatoMonitor {
    qint64 scansione = 0;
    int presenti = 0, totale = 0, intervallo = 0;
    long durata_ms = 0;
    QString interfaccia, rete, errore;
};
StatoMonitor leggi_stato_monitor();

QString richiesta_monitor(const char *cosa);

QString produttore(const QString &mac);

QString quando(qint64 t);

#endif
