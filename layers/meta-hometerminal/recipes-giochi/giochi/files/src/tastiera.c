/*
 * giochi - tastiera da evdev (vedi tastiera.h).
 *
 * Si aprono i /dev/input/event* che hanno il tasto spazio: sono le
 * tastiere (il pulsante POWER della scheda e simili non ce l'hanno). Non
 * si "afferrano" (EVIOCGRAB): la console intanto non legge i tasti perche'
 * vt.c le toglie la tastiera. Se non c'e' nessuna tastiera, o una sparisce,
 * si riprova ogni due secondi.
 */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "tastiera.h"

#define MAX 8
#define BIT(b, n) ((b)[(n) / 8] & (1 << ((n) % 8)))

static int fds[MAX], n_fds;
static int conta, riapri;
static int sx, dx, su, giu, w, s;

static void chiudi_tutti(void)
{
    for (int i = 0; i < n_fds; i++)
        close(fds[i]);
    n_fds = 0;
}

static void apri_tutti(void)
{
    char p[300];
    unsigned char tasti[KEY_MAX / 8 + 1];
    chiudi_tutti();
    DIR *d = opendir("/dev/input");
    if (!d)
        return;
    struct dirent *e;
    while ((e = readdir(d)) && n_fds < MAX) {
        if (strncmp(e->d_name, "event", 5))
            continue;
        snprintf(p, sizeof(p), "/dev/input/%s", e->d_name);
        int fd = open(p, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0)
            continue;
        memset(tasti, 0, sizeof(tasti));
        if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(tasti)), tasti) >= 0 && BIT(tasti, KEY_SPACE))
            fds[n_fds++] = fd;
        else
            close(fd);
    }
    closedir(d);
    sx = dx = su = giu = w = s = 0;
}

void tastiera_apri(void)
{
    apri_tutti();
}

void tastiera_leggi(tasti_t *t)
{
    struct input_event ev[32];
    memset(t, 0, sizeof(*t));
    if ((n_fds == 0 || riapri) && ++conta % 120 == 0) {
        apri_tutti();
        riapri = 0;
    }
    for (int i = 0; i < n_fds; i++) {
        ssize_t r;
        while ((r = read(fds[i], ev, sizeof(ev))) > 0) {
            for (size_t k = 0; k < (size_t)r / sizeof(ev[0]); k++) {
                if (ev[k].type != EV_KEY || ev[k].value == 2)
                    continue;           /* 2 = ripetizione automatica */
                int premuto = ev[k].value == 1;
                switch (ev[k].code) {
                case KEY_LEFT: sx = premuto; t->p_sinistra += premuto; break;
                case KEY_RIGHT: dx = premuto; t->p_destra += premuto; break;
                case KEY_UP: su = premuto; t->p_su += premuto; break;
                case KEY_DOWN: giu = premuto; t->p_giu += premuto; break;
                case KEY_SPACE: t->fuoco += premuto; break;
                case KEY_ENTER: case KEY_KPENTER: t->invio += premuto; break;
                case KEY_P: t->pausa += premuto; break;
                case KEY_ESC: t->esc += premuto; break;
                case KEY_Z: t->tasto_z += premuto; break;
                case KEY_X: t->tasto_x += premuto; break;
                case KEY_W: w = premuto; break;
                case KEY_S: s = premuto; break;
                }
            }
        }
        if (r < 0 && errno == ENODEV)
            riapri = 1;             /* tastiera staccata */
    }
    t->sinistra = sx;
    t->destra = dx;
    t->su = su;
    t->giu = giu;
    t->tasto_w = w;
    t->tasto_s = s;
}

void tastiera_chiudi(void)
{
    chiudi_tutti();
}
