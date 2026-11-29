/* WPA2 PSK derivation (same choice as ~/wifi and the files in crypto/wifi). */

#ifndef PSK_H
#define PSK_H

#include <stddef.h>
#include <stdint.h>

void psk_calcola(const char *password, const uint8_t *ssid, size_t ssid_len, uint8_t psk[32]);

#endif
