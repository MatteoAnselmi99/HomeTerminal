/* High scores: one small file per game under ~/.local/share/giochi. */

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

#include "record.h"

static void percorso(char *b, size_t n, const char *gioco, int crea)
{
    const char *casa = getenv("HOME");
    if (!casa)
        casa = "/tmp";
    if (crea) {
        snprintf(b, n, "%s/.local", casa);
        mkdir(b, 0755);
        snprintf(b, n, "%s/.local/share", casa);
        mkdir(b, 0755);
        snprintf(b, n, "%s/.local/share/giochi", casa);
        mkdir(b, 0755);
    }
    snprintf(b, n, "%s/.local/share/giochi/%s.record", casa, gioco);
}

int record_leggi(const char *gioco)
{
    char p[512];
    int v = 0;
    percorso(p, sizeof(p), gioco, 0);
    FILE *f = fopen(p, "r");
    if (f) {
        if (fscanf(f, "%d", &v) != 1 || v < 0)
            v = 0;
        fclose(f);
    }
    return v;
}

void record_salva(const char *gioco, int valore)
{
    char p[512];
    percorso(p, sizeof(p), gioco, 1);
    FILE *f = fopen(p, "w");
    if (f) {
        fprintf(f, "%d\n", valore);
        fclose(f);
    }
}
