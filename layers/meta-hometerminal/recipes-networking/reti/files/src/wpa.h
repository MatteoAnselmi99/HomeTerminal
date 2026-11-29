/* Client of the wpa_supplicant control socket. */

#ifndef WPA_H
#define WPA_H

#include <stddef.h>

int wpa_apri(const char *iface);
void wpa_chiudi(void);

int wpa_comando(char *risp, size_t n, const char *fmt, ...)
    __attribute__((format(printf, 3, 4)));
int wpa_ok(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

int wpa_fd_eventi(void);
int wpa_evento(char *buf, size_t n);

#endif
