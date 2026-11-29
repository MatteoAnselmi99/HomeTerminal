/*
 * reti - PSK WPA (vedi psk.h). SHA-1 e HMAC scritti qui: sono
 * poche righe, e una libreria crittografica intera per questo sarebbe
 * sproporzionata. Per la velocita' gli stati interni di HMAC (chiave
 * xor ipad/opad) si calcolano una volta sola: ogni iterazione costa due
 * compressioni SHA-1, 16384 in tutto, qualche decina di ms sul Cortex-A8.
 */
#include <string.h>

#include "psk.h"

typedef struct {
    uint32_t h[5];
    uint64_t lung;                      /* byte elaborati */
    uint8_t blocco[64];
    size_t n;
} sha1_t;

#define ROL(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

static void sha1_comprimi(uint32_t h[5], const uint8_t b[64])
{
    uint32_t w[80], a = h[0], bb = h[1], c = h[2], d = h[3], e = h[4];
    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t)b[4 * i] << 24 | (uint32_t)b[4 * i + 1] << 16 |
               (uint32_t)b[4 * i + 2] << 8 | b[4 * i + 3];
    for (int i = 16; i < 80; i++)
        w[i] = ROL(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    for (int i = 0; i < 80; i++) {
        uint32_t f, k;
        if (i < 20) { f = (bb & c) | (~bb & d); k = 0x5A827999; }
        else if (i < 40) { f = bb ^ c ^ d; k = 0x6ED9EBA1; }
        else if (i < 60) { f = (bb & c) | (bb & d) | (c & d); k = 0x8F1BBCDC; }
        else { f = bb ^ c ^ d; k = 0xCA62C1D6; }
        uint32_t t = ROL(a, 5) + f + e + k + w[i];
        e = d; d = c; c = ROL(bb, 30); bb = a; a = t;
    }
    h[0] += a; h[1] += bb; h[2] += c; h[3] += d; h[4] += e;
}

static void sha1_inizio(sha1_t *s)
{
    static const uint32_t h0[5] = { 0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0 };
    memcpy(s->h, h0, sizeof(h0));
    s->lung = 0;
    s->n = 0;
}

static void sha1_dati(sha1_t *s, const uint8_t *d, size_t n)
{
    s->lung += n;
    while (n) {
        size_t k = 64 - s->n < n ? 64 - s->n : n;
        memcpy(s->blocco + s->n, d, k);
        s->n += k;
        d += k;
        n -= k;
        if (s->n == 64) {
            sha1_comprimi(s->h, s->blocco);
            s->n = 0;
        }
    }
}

static void sha1_fine(sha1_t *s, uint8_t out[20])
{
    uint64_t bit = s->lung * 8;
    uint8_t uno = 0x80, zero = 0, l[8];
    sha1_dati(s, &uno, 1);
    while (s->n != 56)
        sha1_dati(s, &zero, 1);
    for (int i = 0; i < 8; i++)
        l[i] = (uint8_t)(bit >> (56 - 8 * i));
    sha1_dati(s, l, 8);
    for (int i = 0; i < 5; i++) {
        out[4 * i] = (uint8_t)(s->h[i] >> 24);
        out[4 * i + 1] = (uint8_t)(s->h[i] >> 16);
        out[4 * i + 2] = (uint8_t)(s->h[i] >> 8);
        out[4 * i + 3] = (uint8_t)s->h[i];
    }
}

/* HMAC-SHA1 con gli stati della chiave gia' pronti */
static void hmac(const sha1_t *interno, const sha1_t *esterno, const uint8_t *d, size_t n, uint8_t out[20])
{
    sha1_t s = *interno;
    sha1_dati(&s, d, n);
    sha1_fine(&s, out);
    s = *esterno;
    sha1_dati(&s, out, 20);
    sha1_fine(&s, out);
}

void psk_calcola(const char *password, const uint8_t *ssid, size_t ssid_len, uint8_t psk[32])
{
    uint8_t chiave[64] = { 0 }, pad[64];
    size_t lp = strlen(password);
    memcpy(chiave, password, lp > 64 ? 64 : lp);    /* WPA: al massimo 63 */
    sha1_t interno, esterno;
    for (int i = 0; i < 64; i++)
        pad[i] = chiave[i] ^ 0x36;
    sha1_inizio(&interno);
    sha1_dati(&interno, pad, 64);
    for (int i = 0; i < 64; i++)
        pad[i] = chiave[i] ^ 0x5c;
    sha1_inizio(&esterno);
    sha1_dati(&esterno, pad, 64);

    uint8_t sale[36], u[20], t[20];
    if (ssid_len > 32)
        ssid_len = 32;
    memcpy(sale, ssid, ssid_len);
    for (uint32_t blocco = 1; blocco <= 2; blocco++) {
        sale[ssid_len] = 0;
        sale[ssid_len + 1] = 0;
        sale[ssid_len + 2] = 0;
        sale[ssid_len + 3] = (uint8_t)blocco;
        hmac(&interno, &esterno, sale, ssid_len + 4, u);
        memcpy(t, u, 20);
        for (int i = 1; i < 4096; i++) {
            hmac(&interno, &esterno, u, 20, u);
            for (int k = 0; k < 20; k++)
                t[k] ^= u[k];
        }
        memcpy(psk + 20 * (blocco - 1), t, blocco == 1 ? 20 : 12);
    }
    memset(chiave, 0, sizeof(chiave));
    memset(pad, 0, sizeof(pad));
}
