/*
 * onda - i quattro LED utente della BeagleBone (USR0..USR3,
 * vicino al connettore Ethernet) accesi uno alla volta in sequenza, avanti
 * e indietro, come un'onda: 0 1 2 3 2 1 0 1 ...
 *
 *   onda [millisecondi per passo]      (predefinito 120)
 *
 * Gira finche' non arriva SIGTERM o SIGINT, poi spegne i LED ed esce con
 * 0. Il chiamante (scrivi, il flasher) decide lo stato finale dei LED.
 *
 * Solo syscall: il trigger di ogni LED a "none" e la luminosita' con
 * pwrite su sysfs, un timerfd per il passo, un signalfd per i segnali, un
 * poll() che aspetta tutti e due: nessuna attesa attiva.
 */
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/signalfd.h>
#include <sys/timerfd.h>
#include <unistd.h>

#define N_LED 4
#define BASE "/sys/class/leds/beaglebone:green:usr"

static int luce[N_LED];

static int scrivi(const char *percorso, const char *valore)
{
    int fd = open(percorso, O_WRONLY | O_CLOEXEC);
    if (fd < 0)
        return -1;
    ssize_t n = write(fd, valore, strlen(valore));
    close(fd);
    return n < 0 ? -1 : 0;
}

static void accendi(int i, int acceso)
{
    /* un LED che non risponde non ferma gli altri */
    if (luce[i] >= 0 && pwrite(luce[i], acceso ? "1" : "0", 1, 0) != 1)
        return;
}

int main(int argc, char **argv)
{
    long passo_ms = argc > 1 ? strtol(argv[1], NULL, 10) : 120;
    char p[64];
    int trovati = 0;

    if (passo_ms < 20 || passo_ms > 5000)
        passo_ms = 120;

    /* niente piu' heartbeat, mmc, cpu: i LED li comanda questo programma */
    for (int i = 0; i < N_LED; i++) {
        snprintf(p, sizeof(p), BASE "%d/trigger", i);
        scrivi(p, "none");
        snprintf(p, sizeof(p), BASE "%d/brightness", i);
        luce[i] = open(p, O_WRONLY | O_CLOEXEC);
        if (luce[i] >= 0)
            trovati++;
        accendi(i, 0);
    }
    if (!trovati) {
        fprintf(stderr, "onda: nessun LED in " BASE "N\n");
        return 1;
    }

    sigset_t s;
    sigemptyset(&s);
    sigaddset(&s, SIGTERM);
    sigaddset(&s, SIGINT);
    sigprocmask(SIG_BLOCK, &s, NULL);
    int sfd = signalfd(-1, &s, SFD_CLOEXEC);
    int tfd = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC);
    struct itimerspec it = {
        .it_interval = { passo_ms / 1000, (passo_ms % 1000) * 1000000L },
        .it_value = { 0, 1 },
    };
    if (sfd < 0 || tfd < 0 || timerfd_settime(tfd, 0, &it, NULL) < 0) {
        perror("onda");
        return 1;
    }

    /* 0 1 2 3 2 1, poi da capo: l'onda va e torna */
    int fase = 0, prima = -1;
    for (;;) {
        struct pollfd f[2] = { { tfd, POLLIN, 0 }, { sfd, POLLIN, 0 } };
        if (poll(f, 2, -1) < 0) {
            if (errno == EINTR)
                continue;
            break;
        }
        if (f[1].revents)
            break;
        if (f[0].revents) {
            unsigned long long scaduti;
            if (read(tfd, &scaduti, sizeof(scaduti)) != sizeof(scaduti))
                continue;
            int qui = fase < N_LED ? fase : 2 * (N_LED - 1) - fase;
            if (prima >= 0)
                accendi(prima, 0);
            accendi(qui, 1);
            prima = qui;
            fase = (fase + 1) % (2 * (N_LED - 1));
        }
    }
    for (int i = 0; i < N_LED; i++)
        accendi(i, 0);
    return 0;
}
