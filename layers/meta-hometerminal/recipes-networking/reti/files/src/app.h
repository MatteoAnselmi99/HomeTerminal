/*
 * reti - l'applicazione: elenco delle reti, password, prova di
 * collegamento, e il suo disegno. Non sa niente di Wayland: main.cpp le
 * da' una finestra e i tasti e le passa gli eventi; sul PC lo fa
 * pc.cpp.
 */
#ifndef APP_H
#define APP_H

#include <QPainter>
#include <cstdint>
#include <functional>

#define IFACE "wlan0"

/* i tasti per app_tasto, oltre ai caratteri stampabili (32..126) */
enum {
    TASTO_SU = 0x10000,
    TASTO_GIU,
    TASTO_SINISTRA,
    TASTO_DESTRA,
    TASTO_INVIO,
    TASTO_ESC,
    TASTO_CANCELLA,         /* Backspace */
    TASTO_TAB,
};

/* l'utente vuole uscire (Esc sull'elenco) */
extern volatile int app_fine;
/* da chiamare quando la finestra va ridisegnata */
extern std::function<void()> app_ridisegna;
/* l'orologio in millisecondi (sul PC uno finto) */
extern std::function<uint32_t()> app_ms;

/* i font Roboto (Regular e Medium) dalla cartella, prima del disegno */
void app_carica_font(const char *cartella);
void app_inizia();
void app_tasto(uint32_t tasto);
void app_disegna(QPainter &p, int w, int h);
/* i socket da sorvegliare (-1 se non ci sono) e cosa fare quando sono
 * pronti */
int app_fd_wpa();
int app_fd_indirizzo();
void app_eventi_wpa();
void app_indirizzo();
/* il passo della prova in corso (ogni 500 ms; sul PC lo chiama la prova) */
bool app_prova_in_corso();
void app_tic_prova();
/* uscita: se c'e' una prova in corso torna alla rete di prima */
void app_esci();

#endif
