/* tty1 in graphics mode while a game runs, restored on exit. */

#include <linux/kd.h>
#include <sys/ioctl.h>

#include "vt.h"

static int attiva;
static int tastiera = K_UNICODE;

void vt_grafica(void)
{
    if (ioctl(0, KDGKBMODE, &tastiera) != 0)
        return;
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
