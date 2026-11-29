/*
 * reti - prova sul PC: un wpa_supplicant finto al posto di wpa.c.
 * Risponde ai comandi che usa app.c come quello vero (testo e formati di
 * STATUS, SCAN_RESULTS, LIST_NETWORKS...), tiene le sue reti salvate e,
 * a SELECT_NETWORK, manda l'evento giusto: collegato se la chiave e'
 * quella di "password-giusta" (o la rete e' aperta), password sbagliata
 * altrimenti; con la rete "Lontana" nessun evento (si scade il tempo).
 * Stampa i comandi ricevuti (senza chiavi) per controllarli.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "psk.h"
#include "wpa.h"

typedef struct {
    int id, usata;
    char ssid_hex[65];
    char key_mgmt[16], psk[65];
    int priorita, abilitata;
} rete_t;

static rete_t reti[16];
static int n, prossimo_id, attuale = 0;
static char coda[8][256];
static int in_coda;
int wpa_pc_salvataggi;

static const char *RISULTATI =
    "bssid / frequency / signal level / flags / ssid\n"
    "aa:bb:cc:00:00:01\t2437\t-45\t[WPA2-PSK-CCMP][ESS]\tCasaRossi\n"
    "aa:bb:cc:00:00:02\t5180\t-52\t[WPA2-PSK-CCMP][ESS]\tCasaRossi\n"
    "aa:bb:cc:00:00:03\t2412\t-60\t[WPA2-PSK-CCMP][WPA-PSK-TKIP][ESS]\tVodafone-A1B2C3\n"
    "aa:bb:cc:00:00:04\t2462\t-70\t[ESS]\tOspiti\n"
    "aa:bb:cc:00:00:05\t5500\t-58\t[RSN-SAE-CCMP][ESS]\tModerna-WPA3\n"
    "aa:bb:cc:00:00:06\t2412\t-80\t[WPA2-EAP-CCMP][ESS]\tUfficio\n"
    "aa:bb:cc:00:00:07\t2437\t-85\t[WEP][ESS]\tVecchia\n"
    "aa:bb:cc:00:00:08\t2437\t-66\t[WPA2-PSK-CCMP][ESS]\tBar \\\"Al Porto\\\"\n"
    "aa:bb:cc:00:00:09\t2437\t-75\t[WPA2-PSK-CCMP][ESS]\t\n"
    "aa:bb:cc:00:00:0a\t2437\t-62\t[WPA2-PSK+SAE-CCMP][ESS]\tFibra-Casa\n"
    "aa:bb:cc:00:00:0b\t2437\t-90\t[WPA2-PSK-CCMP][ESS]\tLontana\n";

static void hex_di(const char *s, char *out)
{
    for (size_t i = 0; s[i]; i++)
        sprintf(out + 2 * i, "%02x", (unsigned char)s[i]);
}

static void testo_di(const char *hex, char *out)
{
    size_t i;
    for (i = 0; hex[2 * i]; i++) {
        unsigned v;
        sscanf(hex + 2 * i, "%2x", &v);
        out[i] = (char)v;
    }
    out[i] = '\0';
}

static rete_t *trova(int id)
{
    for (int i = 0; i < n; i++)
        if (reti[i].usata && reti[i].id == id)
            return &reti[i];
    return NULL;
}

static rete_t *aggiungi(const char *ssid)
{
    rete_t *r = &reti[n++];
    memset(r, 0, sizeof(*r));
    r->usata = 1;
    r->id = prossimo_id++;
    r->abilitata = 1;
    if (ssid)
        hex_di(ssid, r->ssid_hex);
    return r;
}

static void evento(const char *e)
{
    if (in_coda < 8)
        snprintf(coda[in_coda++], sizeof(coda[0]), "<3>%s", e);
}

int wpa_apri(const char *iface)
{
    (void)iface;
    rete_t *r = aggiungi("CasaRossi");
    strcpy(r->key_mgmt, "WPA-PSK");
    r = aggiungi("Vodafone-A1B2C3");     /* salvata, con una password vecchia */
    strcpy(r->key_mgmt, "WPA-PSK");
    r->priorita = 3;
    return 0;
}

void wpa_chiudi(void)
{
}

static int risposta(char *risp, size_t m, const char *cmd)
{
    int id;
    char campo[32], valore[200], t[64];
    rete_t *r;
    risp[0] = '\0';
    if (!strncmp(cmd, "SET_NETWORK", 11) && strstr(cmd, " psk "))
        printf("wpa: SET_NETWORK ... psk <chiave>\n");
    else if (strstr(cmd, "sae_password"))
        printf("wpa: SET_NETWORK ... sae_password <password>\n");
    else
        printf("wpa: %s\n", cmd);

    if (!strcmp(cmd, "STATUS")) {
        r = trova(attuale);
        if (r) {
            testo_di(r->ssid_hex, t);
            snprintf(risp, m, "bssid=aa:bb:cc:00:00:01\nfreq=2437\nssid=%s\nid=%d\nmode=station\n"
                     "key_mgmt=WPA2-PSK\nwpa_state=COMPLETED\nip_address=192.168.1.50\n", t, r->id);
        } else {
            snprintf(risp, m, "wpa_state=SCANNING\n");
        }
    } else if (!strcmp(cmd, "SCAN_RESULTS")) {
        snprintf(risp, m, "%s", RISULTATI);
    } else if (!strcmp(cmd, "SCAN")) {
        strcpy(risp, "OK");
        evento("CTRL-EVENT-SCAN-RESULTS ");
    } else if (!strcmp(cmd, "LIST_NETWORKS")) {
        size_t l = (size_t)snprintf(risp, m, "network id / ssid / bssid / flags\n");
        for (int i = 0; i < n; i++)
            if (reti[i].usata) {
                testo_di(reti[i].ssid_hex, t);
                l += (size_t)snprintf(risp + l, m - l, "%d\t%s\tany\t%s\n", reti[i].id, t,
                                      reti[i].id == attuale ? "[CURRENT]" : reti[i].abilitata ? "" : "[DISABLED]");
            }
    } else if (!strcmp(cmd, "ADD_NETWORK")) {
        snprintf(risp, m, "%d", aggiungi(NULL)->id);
    } else if (sscanf(cmd, "SET_NETWORK %d %31s %199[^\n]", &id, campo, valore) == 3 && (r = trova(id))) {
        if (!strcmp(campo, "ssid"))
            snprintf(r->ssid_hex, sizeof(r->ssid_hex), "%.64s", valore);
        else if (!strcmp(campo, "key_mgmt"))
            snprintf(r->key_mgmt, sizeof(r->key_mgmt), "%.15s", valore);
        else if (!strcmp(campo, "psk"))
            snprintf(r->psk, sizeof(r->psk), "%.64s", valore);
        else if (!strcmp(campo, "priority"))
            r->priorita = atoi(valore);
        strcpy(risp, "OK");
    } else if (sscanf(cmd, "GET_NETWORK %d priority", &id) == 1 && (r = trova(id))) {
        snprintf(risp, m, "%d", r->priorita);
    } else if (sscanf(cmd, "REMOVE_NETWORK %d", &id) == 1 && (r = trova(id))) {
        r->usata = 0;
        strcpy(risp, "OK");
    } else if (sscanf(cmd, "SELECT_NETWORK %d", &id) == 1 && (r = trova(id))) {
        for (int i = 0; i < n; i++)
            reti[i].abilitata = reti[i].id == id;
        char s[64], giusta[65], e[200];
        uint8_t k[32];
        testo_di(r->ssid_hex, s);
        psk_calcola("password-giusta", (const uint8_t *)s, strlen(s), k);
        for (int i = 0; i < 32; i++)
            sprintf(giusta + 2 * i, "%02x", k[i]);
        if (!strcmp(s, "Lontana")) {
            evento("CTRL-EVENT-NETWORK-NOT-FOUND");
        } else if (!strcmp(r->key_mgmt, "NONE") || !strcmp(r->psk, giusta)) {
            attuale = id;
            snprintf(e, sizeof(e), "CTRL-EVENT-CONNECTED - Connection to aa:bb:cc:00:00:03 completed [id=%d id_str=]", id);
            evento(e);
        } else {
            snprintf(e, sizeof(e), "CTRL-EVENT-SSID-TEMP-DISABLED id=%d ssid=\"%s\" auth_failures=1 duration=10 reason=WRONG_KEY", id, s);
            evento(e);
        }
        strcpy(risp, "OK");
    } else if (!strcmp(cmd, "ENABLE_NETWORK all")) {
        for (int i = 0; i < n; i++)
            reti[i].abilitata = 1;
        strcpy(risp, "OK");
    } else if (!strcmp(cmd, "REASSOCIATE")) {
        strcpy(risp, "OK");
    } else if (!strcmp(cmd, "SAVE_CONFIG")) {
        wpa_pc_salvataggi++;
        strcpy(risp, "OK");
    } else {
        strcpy(risp, "FAIL");
    }
    return (int)strlen(risp);
}

int wpa_comando(char *risp, size_t m, const char *fmt, ...)
{
    char cmd[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(cmd, sizeof(cmd), fmt, ap);
    va_end(ap);
    int l = risposta(risp, m, cmd);
    while (l > 0 && risp[l - 1] == '\n')
        risp[--l] = '\0';
    return l;
}

int wpa_ok(const char *fmt, ...)
{
    char cmd[512], r[64];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(cmd, sizeof(cmd), fmt, ap);
    va_end(ap);
    risposta(r, sizeof(r), cmd);
    return strcmp(r, "OK") ? -1 : 0;
}

int wpa_fd_eventi(void)
{
    return -1;
}

int wpa_pc_in_coda(void)
{
    return in_coda;
}

int wpa_evento(char *buf, size_t m)
{
    if (!in_coda)
        return 0;
    const char *p = strchr(coda[0], '>') + 1;
    snprintf(buf, m, "%s", p);
    memmove(coda[0], coda[1], sizeof(coda[0]) * (size_t)(--in_coda));
    return (int)strlen(buf);
}

/* per pc.cpp: le reti salvate alla fine */
void wpa_pc_stampa(void)
{
    char t[64];
    for (int i = 0; i < n; i++)
        if (reti[i].usata) {
            testo_di(reti[i].ssid_hex, t);
            printf("  rete %d: %-16s %-8s priorita %d%s\n", reti[i].id, t, reti[i].key_mgmt,
                   reti[i].priorita, reti[i].id == attuale ? "  (attuale)" : "");
        }
}

int wpa_pc_attuale(void)
{
    return attuale;
}
