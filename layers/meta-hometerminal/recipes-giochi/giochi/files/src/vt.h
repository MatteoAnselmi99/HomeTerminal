/*
 * giochi - la console del display mentre un programma grafico la
 * usa (copia di quello di meteo).
 *
 * Il programma disegna con DRM, ma sotto c'e' sempre la console di tty1:
 * senza queste due cose il cursore lampeggerebbe sopra lo schermo e i
 * tasti premuti per il menu arriverebbero anche a un'eventuale shell su
 * tty1 (frecce e Invio rieseguirebbero comandi).
 */
#ifndef VT_H
#define VT_H

/* Se lo standard input e' una console virtuale: modo grafico (la console
 * non disegna) e tastiera spenta per la console (LVGL la legge da evdev).
 * Altrimenti (SSH, PC) non fa niente. */
void vt_grafica(void);

/* Rimette console e tastiera com'erano. */
void vt_ripristina(void);

#endif
