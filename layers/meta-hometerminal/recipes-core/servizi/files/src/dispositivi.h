/*
 * dispositivi - cio' che il demone monitord sa della rete di
 * casa, per le applicazioni Monitor e Firewall: l'archivio dei
 * dispositivi visti, lo stato dell'ultima scansione, il produttore di
 * una scheda di rete dal suo indirizzo MAC.
 */
#ifndef DISPOSITIVI_H
#define DISPOSITIVI_H

#include <QString>
#include <QVector>

struct Dispositivo {
    QString mac, ip, nome;      /* nome: "" se non c'e' (o "-": cercato, nessuno) */
    qint64 primo = 0, ultimo = 0;
    bool presente = false, nuovo = false;
};

/* /var/lib/monitor/dispositivi, in ordine di indirizzo */
QVector<Dispositivo> leggi_dispositivi();

struct StatoMonitor {
    qint64 scansione = 0;       /* 0: nessuna scansione ancora */
    int presenti = 0, totale = 0, intervallo = 0;
    long durata_ms = 0;
    QString interfaccia, rete, errore;
};
/* /run/monitor/stato */
StatoMonitor leggi_stato_monitor();

/* chiede al demone una scansione subito, o di togliere il segno "nuovo"
 * a tutti (scrive /run/monitor/richiesta): "" se va */
QString richiesta_monitor(const char *cosa);

/* il produttore dal prefisso del MAC (il file di nmap, letto una volta
 * con mmap): "" se non c'e' */
QString produttore(const QString &mac);

/* "adesso", "alle 14:32", "ieri", "3 giorni fa" */
QString quando(qint64 t);

#endif
