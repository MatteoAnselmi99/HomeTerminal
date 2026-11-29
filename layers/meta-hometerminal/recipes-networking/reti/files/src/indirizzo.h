/* Current address of an interface. */

#ifndef INDIRIZZO_H
#define INDIRIZZO_H

#include <stddef.h>

int ind_apri(void);
int ind_fd(void);
void ind_chiudi(void);
void ind_svuota(void);
void ind_attuale(const char *iface, char *buf, size_t n);

#endif
