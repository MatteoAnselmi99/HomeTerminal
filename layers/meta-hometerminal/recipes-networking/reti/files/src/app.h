/* reti: logic and drawing of the WiFi window. */

#ifndef APP_H
#define APP_H

#include <QPainter>
#include <cstdint>
#include <functional>

#define IFACE "wlan0"

enum {
    TASTO_SU = 0x10000,
    TASTO_GIU,
    TASTO_SINISTRA,
    TASTO_DESTRA,
    TASTO_INVIO,
    TASTO_ESC,
    TASTO_CANCELLA,
    TASTO_TAB,
};

extern volatile int app_fine;
extern std::function<void()> app_ridisegna;
extern std::function<uint32_t()> app_ms;

void app_carica_font(const char *cartella);
void app_inizia();
void app_tasto(uint32_t tasto);
void app_disegna(QPainter &p, int w, int h);
int app_fd_wpa();
int app_fd_indirizzo();
void app_eventi_wpa();
void app_indirizzo();
bool app_prova_in_corso();
void app_tic_prova();
void app_esci();

#endif
