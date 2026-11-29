/*
 * meteo - cio' che menu e meteo fanno uguale per stare sul
 * display: la piattaforma di Qt, i segnali, la finestra a tutto schermo.
 *
 * Sul display Qt usa linuxfb su /dev/fb0 (il framebuffer di tilcdc,
 * 800x480 RGB565), non DRM: menu e meteo non prendono la scheda video,
 * che resta libera per i giochi e per Weston; il modo video lo tiene il
 * kernel. La console di tty1 (TTYPath del servizio) la mette in modo
 * grafico Qt stesso, e le toglie la tastiera, che Qt legge da libinput.
 */
#ifndef SCHERMO_H
#define SCHERMO_H

#include <QPainter>
#include <QRasterWindow>

/* Prima di QGuiApplication. pc: niente display (prova sul PC, schermo
 * in un file): piattaforma "offscreen". -1 se il framebuffer non c'e'
 * o non si puo' aprire (il servizio passa allora a un'altra modalita'). */
int schermo_prepara(bool pc);

/* Dopo QGuiApplication: SIGINT e SIGTERM chiudono pulito con 0. Qt da
 * solo uscirebbe con 1 (_exit), e per "dopo" sarebbe un errore. */
void schermo_segnali();

/* La finestra a tutto schermo: chi la usa scrive disegna(). */
class Schermo : public QRasterWindow {
public:
    virtual void disegna(QPainter &p) = 0;
    /* il disegno in un file PNG (prova sul PC) */
    bool salva(const char *file);

protected:
    void paintEvent(QPaintEvent *e) override;
};

#endif
