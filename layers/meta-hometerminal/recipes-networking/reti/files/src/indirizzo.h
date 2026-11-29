/*
 * reti - l'indirizzo IPv4 dell'interfaccia (quello che arriva dal
 * DHCP di systemd-networkd). Si legge con ioctl(SIOCGIFADDR); i cambi si
 * sanno senza interrogare a vuoto, da un socket netlink iscritto agli
 * indirizzi IPv4 (RTMGRP_IPV4_IFADDR): pronto in poll() quando cambia.
 */
#ifndef INDIRIZZO_H
#define INDIRIZZO_H

#include <stddef.h>

/* il socket netlink (per poll), o -1 */
int ind_apri(void);
int ind_fd(void);
void ind_chiudi(void);
/* svuota le notifiche arrivate (da chiamare quando il socket e' pronto) */
void ind_svuota(void);
/* l'indirizzo attuale in testo, o "" se non ce n'e' */
void ind_attuale(const char *iface, char *buf, size_t n);

#endif
