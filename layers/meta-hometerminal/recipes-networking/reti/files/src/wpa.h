/*
 * reti - il dialogo con wpa_supplicant (gia' in esecuzione per
 * wlan0) sulla sua interfaccia di controllo: un socket Unix a datagrammi
 * in /run/wpa_supplicant/<interfaccia>, comandi di testo e risposte di
 * testo, lo stesso protocollo di wpa_cli. Solo syscall: niente wpa_cli,
 * niente libwpa_client.
 *
 * Due socket, come wpa_cli: uno per comando/risposta, uno "ATTACH" che
 * riceve gli eventi (CTRL-EVENT-...), cosi' le risposte non si mescolano
 * agli eventi. Il socket di controllo deve essere accessibile: gruppo
 * netdev (ctrl_interface=DIR=/run/wpa_supplicant GROUP=netdev).
 */
#ifndef WPA_H
#define WPA_H

#include <stddef.h>

/* 0 se collegato; altrimenti -errno (ENOENT: supplicant spento, EACCES:
 * permessi) */
int wpa_apri(const char *iface);
void wpa_chiudi(void);

/* Un comando; la risposta (terminata da \0) in risp. Lunghezza della
 * risposta, o -1 (errore o nessuna risposta entro 3 s). */
int wpa_comando(char *risp, size_t n, const char *fmt, ...)
    __attribute__((format(printf, 3, 4)));
/* come wpa_comando, ma 0 solo se la risposta e' "OK" */
int wpa_ok(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

/* il socket degli eventi, per poll() */
int wpa_fd_eventi(void);
/* un evento arrivato (senza il "<n>" iniziale), non bloccante: lunghezza
 * o 0 se non c'e' niente */
int wpa_evento(char *buf, size_t n);

#endif
