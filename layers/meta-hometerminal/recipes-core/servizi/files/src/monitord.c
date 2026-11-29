/*
 * monitord - il monitor di rete di servizi: chi c'e' sulla
 * rete di casa.
 *
 * Ogni "intervallo" minuti (/etc/servizi/monitor.conf) chiede a
 * tutti gli indirizzi della rete dell'interfaccia scelta (eth0 o wlan0)
 * "chi ha questo indirizzo?" (ARP, da un socket AF_PACKET: serve
 * CAP_NET_RAW, che da' il servizio) e raccoglie per 3 secondi le
 * risposte, e anche le richieste ARP degli altri. Chi risponde e'
 * presente. Chi non era mai stato visto e' nuovo: una riga nel journal e
 * il segno "nuovo" per l'applicazione Monitor, finche' non lo si segna
 * come visto. La prima scansione fa da punto di partenza: li' nessuno e'
 * nuovo.
 *
 *   /var/lib/monitor/dispositivi  uno per riga, separati da tab:
 *        mac ip primo ultimo presente nuovo nome
 *   /run/monitor/stato            com'e' andata l'ultima scansione
 *   /run/monitor/richiesta        dall'applicazione: "scansiona"
 *                                        o "visti"; si legge e si toglie
 *
 * Solo syscall: socket, ioctl, sendto, recvfrom, timerfd, signalfd,
 * inotify, poll; niente thread. I nomi vengono dal DNS inverso
 * (getnameinfo, cioe' il router o systemd-resolved), per i dispositivi
 * che non ne hanno ancora uno, al massimo 16 per scansione.
 */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/if_packet.h>
#include <net/ethernet.h>
#include <net/if.h>
#include <net/if_arp.h>
#include <netdb.h>
#include <netinet/if_ether.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stdalign.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/ioctl.h>
#include <sys/signalfd.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/timerfd.h>
#include <time.h>
#include <unistd.h>

#define MAX_DISP        1024
#define MAX_HOST        1024    /* reti piu' grandi di /22: solo la /24 della scheda */
#define ATTESA_MS       3000    /* risposte dopo l'ultima richiesta */
#define NOMI_PER_GIRO   16

struct disp {
    uint8_t mac[6];
    uint32_t ip;                /* in ordine di rete */
    long long primo, ultimo;
    int presente, nuovo;
    char nome[64];
};

static struct disp disp[MAX_DISP];
static int n_disp;
static int partenza = 1;        /* nessun archivio: la prima scansione e' la base */
static char radice[256];
static char interfaccia[IFNAMSIZ] = "eth0";
static int intervallo = 5;      /* minuti */

static void percorso(char *b, size_t n, const char *p)
{
    snprintf(b, n, "%s%s", radice, p);
}

/* --- configurazione -------------------------------------------------- */

static char *pulisci(char *s)
{
    while (*s == ' ' || *s == '\t')
        s++;
    char *e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\n' || e[-1] == '\r'))
        *--e = '\0';
    return s;
}

static void leggi_conf(void)
{
    char f[512], riga[256];
    percorso(f, sizeof(f), "/etc/servizi/monitor.conf");
    FILE *c = fopen(f, "re");
    if (!c)
        return;
    while (fgets(riga, sizeof(riga), c)) {
        char *u = strchr(riga, '=');
        char *k = pulisci(riga);
        if (*k == '#' || !u)
            continue;
        *u = '\0';
        k = pulisci(k);
        char *v = pulisci(u + 1);
        if (!strcmp(k, "interfaccia") && (!strcmp(v, "eth0") || !strcmp(v, "wlan0")))
            snprintf(interfaccia, sizeof(interfaccia), "%s", v);
        else if (!strcmp(k, "intervallo")) {
            int m = atoi(v);
            if (m >= 1 && m <= 1440)
                intervallo = m;
        }
    }
    fclose(c);
}

/* --- archivio -------------------------------------------------------- */

static int mac_da_testo(const char *s, uint8_t *m)
{
    unsigned b[6];
    if (sscanf(s, "%x:%x:%x:%x:%x:%x", &b[0], &b[1], &b[2], &b[3], &b[4], &b[5]) != 6)
        return -1;
    for (int i = 0; i < 6; i++)
        m[i] = (uint8_t)b[i];
    return 0;
}

static void leggi_archivio(void)
{
    char f[512], riga[512];
    percorso(f, sizeof(f), "/var/lib/monitor/dispositivi");
    FILE *a = fopen(f, "re");
    if (!a)
        return;
    partenza = 0;
    while (fgets(riga, sizeof(riga), a) && n_disp < MAX_DISP) {
        if (riga[0] == '#')
            continue;
        char *campi[7] = { 0 };
        int n = 0;
        for (char *s = strtok(riga, "\t\n"); s && n < 7; s = strtok(NULL, "\t\n"))
            campi[n++] = s;
        struct disp *d = &disp[n_disp];
        struct in_addr ip;
        if (n < 6 || mac_da_testo(campi[0], d->mac) || !inet_pton(AF_INET, campi[1], &ip))
            continue;
        d->ip = ip.s_addr;
        d->primo = atoll(campi[2]);
        d->ultimo = atoll(campi[3]);
        d->presente = atoi(campi[4]);
        d->nuovo = atoi(campi[5]);
        snprintf(d->nome, sizeof(d->nome), "%s", n > 6 ? campi[6] : "");
        n_disp++;
    }
    fclose(a);
}

/* scritto accanto e poi rinominato: l'applicazione non legge mai mezzo file */
static int scrivi_file(const char *rel, const char *dati, size_t n)
{
    char f[512], t[520];
    percorso(f, sizeof(f), rel);
    snprintf(t, sizeof(t), "%s.nuovo", f);
    int fd = open(t, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (fd < 0)
        return -errno;
    while (n > 0) {
        ssize_t w = write(fd, dati, n);
        if (w < 0 && errno == EINTR)
            continue;
        if (w <= 0) {
            close(fd);
            unlink(t);
            return -EIO;
        }
        dati += w;
        n -= (size_t)w;
    }
    fsync(fd);
    close(fd);
    return rename(t, f) == 0 ? 0 : -errno;
}

static void scrivi_archivio(void)
{
    static char b[MAX_DISP * 160 + 256];
    size_t n = (size_t)snprintf(b, sizeof(b),
                                "# monitord: mac ip primo ultimo presente nuovo nome\n");
    for (int i = 0; i < n_disp && n < sizeof(b) - 200; i++) {
        const struct disp *d = &disp[i];
        char ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &d->ip, ip, sizeof(ip));
        n += (size_t)snprintf(b + n, sizeof(b) - n,
                              "%02x:%02x:%02x:%02x:%02x:%02x\t%s\t%lld\t%lld\t%d\t%d\t%s\n",
                              d->mac[0], d->mac[1], d->mac[2], d->mac[3], d->mac[4], d->mac[5], ip,
                              d->primo, d->ultimo, d->presente, d->nuovo, d->nome);
    }
    if (scrivi_file("/var/lib/monitor/dispositivi", b, n) < 0)
        printf("monitord: non riesco a scrivere l'archivio dei dispositivi\n");
}

static void scrivi_stato(long long quando, long durata_ms, int presenti, const char *rete,
                         const char *errore)
{
    char b[512];
    int n = snprintf(b, sizeof(b),
                     "scansione=%lld\ndurata_ms=%ld\npresenti=%d\ntotale=%d\ninterfaccia=%s\n"
                     "rete=%s\nintervallo=%d\nerrore=%s\n",
                     quando, durata_ms, presenti, n_disp, interfaccia, rete, intervallo,
                     errore ? errore : "");
    scrivi_file("/run/monitor/stato", b, (size_t)n);
}

/* --- scansione ------------------------------------------------------- */

static long long adesso_ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long long)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

static struct disp *trova(const uint8_t *mac)
{
    for (int i = 0; i < n_disp; i++)
        if (!memcmp(disp[i].mac, mac, 6))
            return &disp[i];
    return NULL;
}

static void visto(const uint8_t *mac, uint32_t ip, long long ora)
{
    /* niente indirizzi vuoti, multicast o broadcast */
    static const uint8_t zero[6];
    if (!memcmp(mac, zero, 6) || (mac[0] & 1) || ip == 0)
        return;
    struct disp *d = trova(mac);
    if (!d) {
        if (n_disp >= MAX_DISP)
            return;
        d = &disp[n_disp++];
        memset(d, 0, sizeof(*d));
        memcpy(d->mac, mac, 6);
        d->primo = ora;
        d->nuovo = !partenza;
        if (d->nuovo) {
            char s[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &ip, s, sizeof(s));
            printf("monitord: nuovo dispositivo %02x:%02x:%02x:%02x:%02x:%02x, %s\n", mac[0],
                   mac[1], mac[2], mac[3], mac[4], mac[5], s);
        }
    }
    d->ip = ip;
    d->ultimo = ora;
    d->presente = 1;
}

/* un pacchetto ARP ricevuto: il mittente e' presente */
static void ricevi(int s, uint32_t rete, uint32_t maschera, long long ora)
{
    struct ether_arp a;
    ssize_t n;
    while ((n = recv(s, &a, sizeof(a), MSG_DONTWAIT)) >= (ssize_t)sizeof(a)) {
        if (ntohs(a.arp_hrd) != ARPHRD_ETHER || ntohs(a.arp_pro) != ETHERTYPE_IP)
            continue;
        uint32_t ip;
        memcpy(&ip, a.arp_spa, 4);
        if ((ip & maschera) == rete)
            visto(a.arp_sha, ip, ora);
    }
}

static void nomi(void)
{
    int fatti = 0;
    for (int i = 0; i < n_disp && fatti < NOMI_PER_GIRO; i++) {
        struct disp *d = &disp[i];
        if (d->nome[0] || !d->presente)
            continue;
        struct sockaddr_in sa = { .sin_family = AF_INET, .sin_addr.s_addr = d->ip };
        char h[NI_MAXHOST];
        fatti++;
        if (getnameinfo((struct sockaddr *)&sa, sizeof(sa), h, sizeof(h), NULL, 0, NI_NAMEREQD) == 0) {
            /* niente tab ne' a capo nell'archivio */
            for (char *c = h; *c; c++)
                if (*c == '\t' || *c == '\n')
                    *c = ' ';
            snprintf(d->nome, sizeof(d->nome), "%.63s", h);
        } else {
            snprintf(d->nome, sizeof(d->nome), "-");     /* provato, nessun nome */
        }
    }
}

static void scansiona(void)
{
    const long long ora = time(NULL), inizio = adesso_ms();
    char rete_s[48] = "";
    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    snprintf(ifr.ifr_name, sizeof(ifr.ifr_name), "%s", interfaccia);

    int u = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (u < 0 || ioctl(u, SIOCGIFINDEX, &ifr) < 0) {
        scrivi_stato(ora, 0, 0, "", "interfaccia non trovata");
        if (u >= 0)
            close(u);
        return;
    }
    const int indice = ifr.ifr_ifindex;
    uint8_t mio_mac[6];
    uint32_t mio_ip, maschera;
    if (ioctl(u, SIOCGIFHWADDR, &ifr) < 0) {
        close(u);
        scrivi_stato(ora, 0, 0, "", "nessun indirizzo MAC");
        return;
    }
    memcpy(mio_mac, ifr.ifr_hwaddr.sa_data, 6);
    if (ioctl(u, SIOCGIFADDR, &ifr) < 0) {
        close(u);
        scrivi_stato(ora, 0, 0, "", "l'interfaccia non ha un indirizzo IPv4 (non collegata?)");
        return;
    }
    mio_ip = ((struct sockaddr_in *)&ifr.ifr_addr)->sin_addr.s_addr;
    ioctl(u, SIOCGIFNETMASK, &ifr);
    maschera = ((struct sockaddr_in *)&ifr.ifr_netmask)->sin_addr.s_addr;
    close(u);

    /* reti troppo grandi: solo la /24 della scheda */
    if (ntohl(~maschera) + 1 > MAX_HOST)
        maschera = htonl(0xffffff00);
    const uint32_t rete = mio_ip & maschera, primo = ntohl(rete) + 1, ultimo = ntohl(rete | ~maschera) - 1;
    char ip_s[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &rete, ip_s, sizeof(ip_s));
    snprintf(rete_s, sizeof(rete_s), "%s/%d", ip_s, __builtin_popcount(maschera));

    int s = socket(AF_PACKET, SOCK_DGRAM | SOCK_CLOEXEC, htons(ETH_P_ARP));
    if (s < 0) {
        scrivi_stato(ora, 0, 0, rete_s, errno == EPERM ? "serve CAP_NET_RAW" : strerror(errno));
        return;
    }
    struct sockaddr_ll ll = { .sll_family = AF_PACKET, .sll_protocol = htons(ETH_P_ARP),
                              .sll_ifindex = indice };
    if (bind(s, (struct sockaddr *)&ll, sizeof(ll)) < 0) {
        scrivi_stato(ora, 0, 0, rete_s, strerror(errno));
        close(s);
        return;
    }

    for (int i = 0; i < n_disp; i++)
        disp[i].presente = 0;
    visto(mio_mac, mio_ip, ora);

    struct sockaddr_ll a = ll;
    a.sll_halen = 6;
    memset(a.sll_addr, 0xff, 6);
    struct ether_arp q;
    memset(&q, 0, sizeof(q));
    q.arp_hrd = htons(ARPHRD_ETHER);
    q.arp_pro = htons(ETHERTYPE_IP);
    q.arp_hln = 6;
    q.arp_pln = 4;
    q.arp_op = htons(ARPOP_REQUEST);
    memcpy(q.arp_sha, mio_mac, 6);
    memcpy(q.arp_spa, &mio_ip, 4);

    /* le richieste a gruppi di 8, leggendo le risposte fra un gruppo e
     * l'altro (16 ms): circa mezzo secondo per una /24 */
    struct pollfd p = { .fd = s, .events = POLLIN };
    for (uint32_t h = primo; h <= ultimo; h++) {
        const uint32_t ip = htonl(h);
        if (ip == mio_ip)
            continue;
        memcpy(q.arp_tpa, &ip, 4);
        sendto(s, &q, sizeof(q), 0, (struct sockaddr *)&a, sizeof(a));
        if ((h - primo) % 8 == 7 && poll(&p, 1, 16) > 0)
            ricevi(s, rete, maschera, ora);
    }
    for (long long fine = adesso_ms() + ATTESA_MS, resto; (resto = fine - adesso_ms()) > 0;)
        if (poll(&p, 1, (int)resto) > 0)
            ricevi(s, rete, maschera, ora);
    close(s);

    partenza = 0;
    nomi();
    int presenti = 0;
    for (int i = 0; i < n_disp; i++)
        presenti += disp[i].presente;
    scrivi_archivio();
    scrivi_stato(ora, (long)(adesso_ms() - inizio), presenti, rete_s, NULL);
    printf("monitord: %s, %d dispositivi presenti su %d visti\n", rete_s, presenti, n_disp);
}

/* --- richieste dell'applicazione -------------------------------------- */

static void richiesta(void)
{
    char f[512], b[64] = "";
    percorso(f, sizeof(f), "/run/monitor/richiesta");
    int fd = open(f, O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return;
    ssize_t n = read(fd, b, sizeof(b) - 1);
    close(fd);
    unlink(f);
    if (n <= 0)
        return;
    b[n] = '\0';
    if (!strncmp(b, "scansiona", 9)) {
        scansiona();
    } else if (!strncmp(b, "visti", 5)) {
        for (int i = 0; i < n_disp; i++)
            disp[i].nuovo = 0;
        scrivi_archivio();
    }
}

static void imposta_timer(int t)
{
    struct itimerspec it = { .it_interval = { .tv_sec = intervallo * 60 },
                             .it_value = { .tv_sec = intervallo * 60 } };
    timerfd_settime(t, 0, &it, NULL);
}

int main(void)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    const char *r = getenv("HOMETERMINAL_RADICE");
    snprintf(radice, sizeof(radice), "%s", r ? r : "");
    leggi_conf();
    leggi_archivio();

    sigset_t ss;
    sigemptyset(&ss);
    sigaddset(&ss, SIGTERM);
    sigaddset(&ss, SIGINT);
    sigaddset(&ss, SIGHUP);
    sigprocmask(SIG_BLOCK, &ss, NULL);
    const int sfd = signalfd(-1, &ss, SFD_CLOEXEC);
    const int tfd = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC);
    const int ifd = inotify_init1(IN_CLOEXEC);
    char cartella[512];
    percorso(cartella, sizeof(cartella), "/run/monitor");
    mkdir(cartella, 0775);
    if (ifd >= 0)
        inotify_add_watch(ifd, cartella, IN_CLOSE_WRITE | IN_MOVED_TO);
    printf("monitord: %s, una scansione ogni %d minuti\n", interfaccia, intervallo);

    scansiona();
    imposta_timer(tfd);
    for (;;) {
        struct pollfd p[3] = { { .fd = sfd, .events = POLLIN }, { .fd = tfd, .events = POLLIN },
                               { .fd = ifd, .events = POLLIN } };
        if (poll(p, ifd >= 0 ? 3 : 2, -1) < 0) {
            if (errno == EINTR)
                continue;
            break;
        }
        if (p[0].revents & POLLIN) {
            struct signalfd_siginfo si;
            if (read(sfd, &si, sizeof(si)) == (ssize_t)sizeof(si)) {
                if (si.ssi_signo == SIGHUP) {
                    leggi_conf();
                    imposta_timer(tfd);
                    scansiona();
                } else {
                    break;
                }
            }
        }
        if (p[1].revents & POLLIN) {
            uint64_t scadenze;
            if (read(tfd, &scadenze, sizeof(scadenze)) == (ssize_t)sizeof(scadenze))
                scansiona();
        }
        if (ifd >= 0 && (p[2].revents & POLLIN)) {
            alignas(struct inotify_event) char b[1024];
            int c = 0;
            ssize_t n = read(ifd, b, sizeof(b));
            for (char *q = b; n > 0 && q < b + n;) {
                struct inotify_event *ev = (struct inotify_event *)q;
                if (ev->len && !strcmp(ev->name, "richiesta"))
                    c = 1;
                q += sizeof(*ev) + ev->len;
            }
            if (c)
                richiesta();
        }
    }
    scrivi_archivio();
    printf("monitord: fine\n");
    return 0;
}
