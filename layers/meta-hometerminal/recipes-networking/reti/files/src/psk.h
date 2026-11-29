/*
 * reti - la chiave WPA (PSK) da password e nome della rete, come
 * wpa_passphrase: PBKDF2-HMAC-SHA1, sale = SSID, 4096 iterazioni, 32 byte.
 * Cosi' nella configurazione salvata va la chiave, mai la password in
 * chiaro (stessa scelta di ~/wifi e del file di partenza in crypto/wifi).
 */
#ifndef PSK_H
#define PSK_H

#include <stddef.h>
#include <stdint.h>

/* psk: 32 byte */
void psk_calcola(const char *password, const uint8_t *ssid, size_t ssid_len, uint8_t psk[32]);

#endif
