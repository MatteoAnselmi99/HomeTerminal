/*
 * meteo - lettura e scrittura della configurazione (vedi conf.h).
 * Solo syscall per scrivere: open, write, fsync, rename.
 */
#include <cctype>
#include <cerrno>
#include <clocale>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <locale.h>
#include <sys/stat.h>
#include <unistd.h>

#include "conf.h"

static const char *const nomi[N_DATI] = {
    "ore", "giorni", "umidita", "vento", "pressione", "pioggia",
    "uv", "visibilita", "sole", "aria", "pollini",
};
static const char *const titoli[N_DATI] = {
    "Prossime ore", "Prossimi giorni", "Umidità e rugiada", "Vento", "Pressione",
    "Pioggia di oggi", "Indice UV", "Visibilità e nuvole", "Sole e luna",
    "Qualità dell'aria", "Pollini",
};

const char *conf_nome_dato(int d)
{
    return d >= 0 && d < N_DATI ? nomi[d] : "";
}

const char *conf_titolo_dato(int d)
{
    return d >= 0 && d < N_DATI ? titoli[d] : "";
}

void conf_predefinita(conf_t *c)
{
    snprintf(c->citta, sizeof(c->citta), "Roma");
    c->latitudine = 41.8919;
    c->longitudine = 12.5113;
    snprintf(c->tema, sizeof(c->tema), "prato");
    c->dati = DATI_PREDEFINITI;
}

/* La lingua "C" per i numeri, solo in questo thread e solo finche'
 * serve (uselocale): punto decimale qualunque sia LANG. */
class NumeriC {
public:
    NumeriC()
    {
        static locale_t c = newlocale(LC_ALL_MASK, "C", (locale_t)0);
        vecchia_ = c ? uselocale(c) : (locale_t)0;
    }
    ~NumeriC()
    {
        if (vecchia_)
            uselocale(vecchia_);
    }

private:
    locale_t vecchia_;
};

static char *pulisci(char *s)
{
    while (isspace((unsigned char)*s))
        s++;
    char *e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1]))
        *--e = '\0';
    return s;
}

/* "ore giorni, vento" -> bit; i nomi sconosciuti si saltano */
static unsigned leggi_dati(char *v)
{
    unsigned d = 0;
    for (char *s = strtok(v, " \t,"); s; s = strtok(nullptr, " \t,"))
        for (int i = 0; i < N_DATI; i++)
            if (!strcmp(s, nomi[i]))
                d |= 1u << i;
    return d;
}

int conf_leggi(conf_t *c, const char *file)
{
    char riga[256];
    FILE *f = fopen(file, "re");
    if (!f)
        return -1;
    NumeriC numeri;
    while (fgets(riga, sizeof(riga), f)) {
        char *uguale = strchr(riga, '=');
        char *k = pulisci(riga);
        if (*k == '#' || !uguale)
            continue;
        *uguale = '\0';
        k = pulisci(k);
        char *v = pulisci(uguale + 1);
        if (!strcmp(k, "citta"))
            snprintf(c->citta, sizeof(c->citta), "%s", v);
        else if (!strcmp(k, "latitudine"))
            c->latitudine = strtod(v, nullptr);
        else if (!strcmp(k, "longitudine"))
            c->longitudine = strtod(v, nullptr);
        else if (!strcmp(k, "tema"))
            snprintf(c->tema, sizeof(c->tema), "%s", v);
        else if (!strcmp(k, "dati"))
            c->dati = leggi_dati(v);
    }
    fclose(f);
    return 0;
}

const char *conf_utente()
{
    static char percorso[512];
    const char *xdg = getenv("XDG_CONFIG_HOME"), *casa = getenv("HOME");
    if (xdg && *xdg == '/')
        snprintf(percorso, sizeof(percorso), "%s/meteo.conf", xdg);
    else
        snprintf(percorso, sizeof(percorso), "%s/.config/meteo.conf",
                 casa && *casa ? casa : "/tmp");
    return percorso;
}

void conf_carica(conf_t *c, const char *file)
{
    conf_predefinita(c);
    if (file) {
        conf_leggi(c, file);
        return;
    }
    conf_leggi(c, CONF_FILE);
    conf_leggi(c, conf_utente());
}

/* mkdir -p della cartella di file */
static int crea_cartella(const char *file)
{
    char d[512];
    snprintf(d, sizeof(d), "%s", file);
    char *barra = strrchr(d, '/');
    if (!barra || barra == d)
        return 0;
    *barra = '\0';
    for (char *s = d + 1; *s; s++) {
        if (*s != '/')
            continue;
        *s = '\0';
        if (mkdir(d, 0755) != 0 && errno != EEXIST)
            return -errno;
        *s = '/';
    }
    if (mkdir(d, 0755) != 0 && errno != EEXIST)
        return -errno;
    return 0;
}

int conf_scrivi_file(const char *file, const void *dati, size_t n)
{
    char tmp[600];
    int e = crea_cartella(file);
    if (e < 0)
        return e;
    snprintf(tmp, sizeof(tmp), "%s.nuovo", file);
    int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    if (fd < 0)
        return -errno;
    const char *p = (const char *)dati;
    while (n > 0) {
        ssize_t w = write(fd, p, n);
        if (w < 0 && errno == EINTR)
            continue;
        if (w <= 0) {
            e = w < 0 ? -errno : -EIO;
            close(fd);
            unlink(tmp);
            return e;
        }
        p += w;
        n -= (size_t)w;
    }
    if (fsync(fd) != 0 || close(fd) != 0) {
        e = -errno;
        unlink(tmp);
        return e;
    }
    if (rename(tmp, file) != 0) {
        e = -errno;
        unlink(tmp);
        return e;
    }
    return 0;
}

int conf_scrivi(const conf_t *c, const char *file)
{
    char b[1024];
    int n;
    {
        NumeriC numeri;
        time_t ora = time(nullptr);
        struct tm tm;
        char quando[32];
        localtime_r(&ora, &tm);
        strftime(quando, sizeof(quando), "%d/%m/%Y %H:%M", &tm);
        n = snprintf(b, sizeof(b),
                     "# meteo: scritto da meteo-imposta il %s.\n"
                     "# Vale sopra /etc/meteo.conf, chiave per chiave.\n"
                     "citta = %s\n"
                     "latitudine = %.4f\n"
                     "longitudine = %.4f\n"
                     "tema = %s\n"
                     "# sulla schermata, oltre a citta', ora e tempo di adesso; si possono\n"
                     "# mettere: ore giorni umidita vento pressione pioggia uv visibilita\n"
                     "# sole aria pollini\n"
                     "dati =",
                     quando, c->citta, c->latitudine, c->longitudine, c->tema);
    }
    for (int i = 0; i < N_DATI && n < (int)sizeof(b) - 16; i++)
        if (conf_ha(c, i))
            n += snprintf(b + n, sizeof(b) - n, " %s", nomi[i]);
    n += snprintf(b + n, sizeof(b) - n, "\n");
    return conf_scrivi_file(file, b, (size_t)n);
}
