/*
 * giochi - console del display (vedi vt.h; stesso file di meteo).
 *
 * Servono i permessi sulla console: il servizio di systemd la da' al
 * programma con TTYPath=/dev/tty1 e StandardInput=tty, che la rende il
 * suo terminale di controllo. Se il programma si chiudesse senza
 * ripristinarla, il login della modalita' PC (getty, TTYReset) la rimette
 * in modo testo da se'.
 */
#include <linux/kd.h>
#include <sys/ioctl.h>

#include "vt.h"

static int attiva;
static int tastiera = K_UNICODE;

void vt_grafica(void)
{
    if (ioctl(0, KDGKBMODE, &tastiera) != 0)
        return;                 /* non e' una console virtuale */
    attiva = 1;
    ioctl(0, KDSETMODE, KD_GRAPHICS);
    ioctl(0, KDSKBMODE, K_OFF);
}

void vt_ripristina(void)
{
    if (!attiva)
        return;
    ioctl(0, KDSKBMODE, tastiera);
    ioctl(0, KDSETMODE, KD_TEXT);
    attiva = 0;
}
