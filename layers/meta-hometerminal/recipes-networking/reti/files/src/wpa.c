/*
 * reti - interfaccia di controllo di wpa_supplicant (vedi wpa.h).
 *
 * Ogni socket del client ha un indirizzo suo nel filesystem (in
 * $XDG_RUNTIME_DIR, o /tmp): wpa_supplicant risponde all'indirizzo da cui
 * arriva il comando. All'uscita gli indirizzi si cancellano.
 */
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include "wpa.h"

#define CTRL_DIR "/run/wpa_supplicant"
#define ATTESA_MS 3000

static int fd_cmd = -1, fd_ev = -1;
static char nome_cmd[108], nome_ev[108];

static int collega(const char *iface, char *nome, int k)
{
    struct sockaddr_un locale = { .sun_family = AF_UNIX }, remoto = { .sun_family = AF_UNIX };
    const char *dir = getenv("XDG_RUNTIME_DIR");
    int fd = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (fd < 0)
        return -errno;
    snprintf(nome, sizeof(locale.sun_path), "%s/reti-%d-%d", dir && *dir ? dir : "/tmp",
             (int)getpid(), k);
    unlink(nome);
    memcpy(locale.sun_path, nome, strlen(nome) + 1);
    snprintf(remoto.sun_path, sizeof(remoto.sun_path), CTRL_DIR "/%s", iface);
    if (bind(fd, (struct sockaddr *)&locale, sizeof(locale)) < 0 ||
        connect(fd, (struct sockaddr *)&remoto, sizeof(remoto)) < 0) {
        int e = errno;
        close(fd);
        unlink(nome);
        nome[0] = '\0';
        return -e;
    }
    return fd;
}

/* invia e aspetta la risposta, saltando gli eventi ("<n>...") */
static int richiesta(int fd, const char *cmd, char *risp, size_t n)
{
    if (send(fd, cmd, strlen(cmd), 0) < 0)
        return -1;
    for (;;) {
        struct pollfd p = { fd, POLLIN, 0 };
        int r = poll(&p, 1, ATTESA_MS);
        if (r < 0 && errno == EINTR)
            continue;
        if (r <= 0)
            return -1;
        ssize_t l = recv(fd, risp, n - 1, 0);
        if (l < 0)
            return -1;
        risp[l] = '\0';
        if (l > 0 && risp[0] == '<')
            continue;
        while (l > 0 && risp[l - 1] == '\n')     /* senza l'a capo finale */
            risp[--l] = '\0';
        return (int)l;
    }
}

int wpa_apri(const char *iface)
{
    char r[16];
    fd_cmd = collega(iface, nome_cmd, 0);
    if (fd_cmd < 0)
        return fd_cmd;
    fd_ev = collega(iface, nome_ev, 1);
    if (fd_ev < 0) {
        int e = fd_ev;
        wpa_chiudi();
        return e;
    }
    if (richiesta(fd_ev, "ATTACH", r, sizeof(r)) < 0 || strcmp(r, "OK")) {
        wpa_chiudi();
        return -EIO;
    }
    fcntl(fd_ev, F_SETFL, O_NONBLOCK);
    return 0;
}

void wpa_chiudi(void)
{
    if (fd_ev >= 0) {
        send(fd_ev, "DETACH", 6, MSG_DONTWAIT);
        close(fd_ev);
    }
    if (fd_cmd >= 0)
        close(fd_cmd);
    if (nome_ev[0])
        unlink(nome_ev);
    if (nome_cmd[0])
        unlink(nome_cmd);
    fd_cmd = fd_ev = -1;
    nome_cmd[0] = nome_ev[0] = '\0';
}

static int vcomando(char *risp, size_t n, const char *fmt, va_list ap)
{
    char cmd[512];
    if (fd_cmd < 0)
        return -1;
    vsnprintf(cmd, sizeof(cmd), fmt, ap);
    int r = richiesta(fd_cmd, cmd, risp, n);
    memset(cmd, 0, sizeof(cmd));        /* poteva contenere una chiave */
    return r;
}

int wpa_comando(char *risp, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int r = vcomando(risp, n, fmt, ap);
    va_end(ap);
    return r;
}

int wpa_ok(const char *fmt, ...)
{
    char r[64];
    va_list ap;
    va_start(ap, fmt);
    int l = vcomando(r, sizeof(r), fmt, ap);
    va_end(ap);
    return l >= 0 && !strcmp(r, "OK") ? 0 : -1;
}

int wpa_fd_eventi(void)
{
    return fd_ev;
}

int wpa_evento(char *buf, size_t n)
{
    ssize_t l = recv(fd_ev, buf, n - 1, 0);
    if (l <= 0)
        return 0;
    buf[l] = '\0';
    char *p = buf;
    if (*p == '<') {                    /* "<3>CTRL-EVENT-..." -> senza livello */
        char *q = strchr(p, '>');
        if (q)
            p = q + 1;
    }
    size_t m = strlen(p);
    memmove(buf, p, m + 1);
    return (int)m;
}
