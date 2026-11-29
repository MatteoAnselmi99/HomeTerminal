/*
 * giochi - schermo su DRM (vedi schermo.h).
 *
 * Due "dumb buffer" RGB565 (il formato che l'uscita LCD della BeagleBone
 * verso l'HDMI accetta, vedi la wiki, 17-trappole), il modo gia' impostato (dalla
 * console: 800x480), e a ogni fotogramma un page flip: il display passa
 * all'altro buffer al refresh successivo, senza strappi. Si aspetta
 * quel momento: il gioco gira al ritmo del display (~66 Hz).
 * Alla chiusura si rimette il buffer della console (il CRTC salvato).
 */
#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include <drm_fourcc.h>
#include <xf86drm.h>
#include <xf86drmMode.h>

#include "schermo.h"

static int fd = -1;
static uint32_t connettore, crtc;
static drmModeModeInfo modo;
static drmModeCrtc *salvato;

static struct {
    uint32_t handle, fb, pitch;
    uint64_t dim;
    uint16_t *mappa;
} buf[2];
static int retro = 1;
static tela_t tela;
static volatile int in_attesa;

static void girato(int f, unsigned int seq, unsigned int s, unsigned int us, void *dati)
{
    (void)f; (void)seq; (void)s; (void)us; (void)dati;
    in_attesa = 0;
}

static int crea_buffer(int i, int l, int a)
{
    struct drm_mode_create_dumb crea = { .width = l, .height = a, .bpp = 16 };
    if (drmIoctl(fd, DRM_IOCTL_MODE_CREATE_DUMB, &crea))
        return -1;
    buf[i].handle = crea.handle;
    buf[i].pitch = crea.pitch;
    buf[i].dim = crea.size;
    uint32_t handles[4] = { crea.handle }, pitches[4] = { crea.pitch }, offsets[4] = { 0 };
    if (drmModeAddFB2(fd, l, a, DRM_FORMAT_RGB565, handles, pitches, offsets, &buf[i].fb, 0))
        return -1;
    struct drm_mode_map_dumb mappa = { .handle = crea.handle };
    if (drmIoctl(fd, DRM_IOCTL_MODE_MAP_DUMB, &mappa))
        return -1;
    buf[i].mappa = mmap(NULL, crea.size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, mappa.offset);
    if (buf[i].mappa == MAP_FAILED)
        return -1;
    memset(buf[i].mappa, 0, crea.size);
    return 0;
}

int schermo_apri(void)
{
    fd = open("/dev/dri/card0", O_RDWR | O_CLOEXEC);
    if (fd < 0) {
        perror("/dev/dri/card0");
        return -1;
    }
    drmModeRes *res = drmModeGetResources(fd);
    if (!res)
        return -1;
    drmModeConnector *conn = NULL;
    for (int i = 0; i < res->count_connectors && !conn; i++) {
        conn = drmModeGetConnector(fd, res->connectors[i]);
        if (conn && (conn->connection != DRM_MODE_CONNECTED || conn->count_modes == 0)) {
            drmModeFreeConnector(conn);
            conn = NULL;
        }
    }
    if (!conn) {
        fprintf(stderr, "giochi: nessun display collegato\n");
        return -1;
    }
    connettore = conn->connector_id;
    modo = conn->modes[0];
    for (int i = 0; i < conn->count_modes; i++)
        if (conn->modes[i].type & DRM_MODE_TYPE_PREFERRED)
            modo = conn->modes[i];
    drmModeEncoder *enc = conn->encoder_id ? drmModeGetEncoder(fd, conn->encoder_id) : NULL;
    if (enc && enc->crtc_id)
        crtc = enc->crtc_id;
    else
        for (int i = 0; i < res->count_crtcs && !crtc; i++)
            for (int e = 0; e < conn->count_encoders && !crtc; e++) {
                drmModeEncoder *x = drmModeGetEncoder(fd, conn->encoders[e]);
                if (x && (x->possible_crtcs & (1u << i)))
                    crtc = res->crtcs[i];
                drmModeFreeEncoder(x);
            }
    drmModeFreeEncoder(enc);
    drmModeFreeConnector(conn);
    drmModeFreeResources(res);
    if (!crtc)
        return -1;
    /* Il modo gia' impostato (dalla console o dal programma di prima), se
     * va bene: cosi' aprire il gioco e' solo un altro buffer sullo stesso
     * modo, non un cambio di modo completo (uscita LCD spenta e riaccesa,
     * chip HDMI riprogrammato). */
    salvato = drmModeGetCrtc(fd, crtc);
    if (salvato && salvato->mode_valid && salvato->mode.hdisplay >= SCHERMO_L &&
        salvato->mode.vdisplay >= SCHERMO_A)
        modo = salvato->mode;
    if (modo.hdisplay < SCHERMO_L || modo.vdisplay < SCHERMO_A) {
        fprintf(stderr, "giochi: display %dx%d, serve almeno %dx%d\n",
                modo.hdisplay, modo.vdisplay, SCHERMO_L, SCHERMO_A);
        return -1;
    }
    for (int i = 0; i < 2; i++)
        if (crea_buffer(i, modo.hdisplay, modo.vdisplay))
            return -1;
    if (drmModeSetCrtc(fd, crtc, buf[0].fb, 0, 0, &connettore, 1, &modo)) {
        perror("drmModeSetCrtc");
        return -1;
    }
    retro = 1;
    return 0;
}

tela_t *schermo_retro(void)
{
    /* il gioco disegna in 800x480 in alto a sinistra: va bene anche se il
     * display fosse piu' grande */
    tela.px = buf[retro].mappa;
    tela.passo = buf[retro].pitch / 2;
    return &tela;
}

void schermo_mostra(void)
{
    drmEventContext ctx = { .version = 2, .page_flip_handler = girato };
    in_attesa = 1;
    if (drmModePageFlip(fd, crtc, buf[retro].fb, DRM_MODE_PAGE_FLIP_EVENT, NULL) == 0) {
        while (in_attesa) {
            struct pollfd p = { .fd = fd, .events = POLLIN };
            if (poll(&p, 1, 100) <= 0)
                break;              /* niente evento: si va avanti lo stesso */
            drmHandleEvent(fd, &ctx);
        }
    } else {
        /* senza page flip: si cambia buffer subito, a ritmo fisso */
        drmModeSetCrtc(fd, crtc, buf[retro].fb, 0, 0, &connettore, 1, &modo);
        usleep(15000);
    }
    retro ^= 1;
}

void schermo_chiudi(void)
{
    if (fd < 0)
        return;
    if (salvato) {
        drmModeSetCrtc(fd, salvato->crtc_id, salvato->buffer_id, salvato->x, salvato->y,
                       &connettore, 1, &salvato->mode);
        drmModeFreeCrtc(salvato);
    }
    for (int i = 0; i < 2; i++) {
        if (buf[i].mappa && buf[i].mappa != MAP_FAILED)
            munmap(buf[i].mappa, buf[i].dim);
        if (buf[i].fb)
            drmModeRmFB(fd, buf[i].fb);
        if (buf[i].handle) {
            struct drm_mode_destroy_dumb d = { .handle = buf[i].handle };
            drmIoctl(fd, DRM_IOCTL_MODE_DESTROY_DUMB, &d);
        }
    }
    close(fd);
    fd = -1;
}
