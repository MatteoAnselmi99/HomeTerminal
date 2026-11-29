/*
 * reti - elenco delle reti WiFi, password, collegamento (vedi
 * app.h). Stesso comportamento di ~/wifi (lo script della modalita'
 * testo), ma in una finestra:
 *
 *   - le reti dalla ricerca di wpa_supplicant, una per nome (il segnale
 *     migliore fra le antenne), dalla piu' forte; le nascoste si saltano;
 *   - Invio su una rete: la password in una casella (per le reti aperte
 *     niente); per una rete gia' salvata, Invio a casella vuota prova
 *     con la password salvata;
 *   - la prova: la rete si aggiunge (o si riusa quella salvata), si
 *     seleziona, si aspetta l'associazione (30 s) e poi l'indirizzo dal
 *     DHCP (20 s). Se va, le copie vecchie con lo stesso nome spariscono,
 *     la rete prende la precedenza sulle altre e si salva su disco
 *     (SAVE_CONFIG). Se non va (password sbagliata, rete che non
 *     risponde, niente DHCP), la rete aggiunta si toglie e si torna a
 *     quella di prima;
 *   - nella configurazione va la chiave (PSK) ricavata dalla password,
 *     non la password; solo le reti solo-WPA3 (SAE) vogliono la password
 *     vera. Reti aziendali (802.1X) e WEP non sono gestite.
 *
 * Tasti: su/giu' scelgono, Invio collega, R cerca di nuovo, Esc esce;
 * nella casella Tab mostra/nasconde la password, Esc torna all'elenco.
 *
 * La logica e' quella della versione LVGL (fino al 2026-10-24), a buffer
 * fissi; cambia solo il disegno, ora con QPainter. Nessuna attesa
 * attiva: i tempi li tengono due QTimer, gli eventi arrivano dai socket
 * (main.cpp).
 */
#include <QFontDatabase>
#include <QFontMetrics>
#include <QPainterPath>
#include <QTimer>
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <unistd.h>

#include "app.h"
extern "C" {
#include "indirizzo.h"
#include "psk.h"
#include "wpa.h"
}

#define MAX_RETI 40
#define ATTESA_ASSOC_MS 30000
#define ATTESA_DHCP_MS 20000
#define RICERCA_OGNI_MS 30000

#define SFONDO 0x0b2238
#define PANNELLO 0x12324f
#define SCELTA 0x0096dc
#define BIANCO 0xffffff
#define GRIGIO 0x8fb0cc
#define SPENTO 0x35546f
#define VERDE 0x5ce08c
#define ROSSO 0xff7070

enum { APERTA, WPA, WPA2, WPA2_WPA3, WPA3, WEP, AZIENDALE };
static const char *const NOMI_SIC[] = { "aperta", "WPA", "WPA2", "WPA2/WPA3", "WPA3", "WEP", "aziendale" };

struct rete_t {
    uint8_t ssid[32];
    int len;
    int segnale;                        /* dBm, il migliore */
    int freq;
    int eap, psk, wpa2, sae, wep;       /* dai flag di tutte le antenne */
    int salvata;                        /* id fra le reti salvate, o -1 */
};

enum { ELENCO, PASSWORD, COLLEGO, ESITO, BLOCCATO };

volatile int app_fine;
std::function<void()> app_ridisegna;
std::function<uint32_t()> app_ms = [] {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
};

static int stato = ELENCO;
static rete_t reti[MAX_RETI];
static int n_reti, scelta, primo;       /* primo: la prima riga visibile */
static char buf[16384];                 /* risposte di wpa_supplicant */

/* stato attuale del supplicant */
static int collegato, cur_id = -1;
static uint8_t cur_ssid[32];
static int cur_len;
static char ip[16];

/* la prova in corso */
static int nid_prova = -1, nuova_prova, fase_dhcp;
static uint32_t inizio_prova;
static rete_t prova;
static char suggerimento[160];          /* il testo sopra la casella */
static int errore_mostrato;

/* cosa si vede: la riga di stato e il pannello in mezzo */
static QString testo_stato;
static QRgb colore_stato = GRIGIO;
static bool pan_visibile, campo_visibile, password_nascosta = true;
static QString pan_titolo, pan_testo, pan_aiuto;
static QRgb pan_colore = BIANCO;
static char campo[101];
static int campo_len;
static QTimer *timer_prova, *timer_ricerca;

static void ridisegna()
{
    if (app_ridisegna)
        app_ridisegna();
}

/* --- testo ------------------------------------------------------------ */

static int esa(char c)
{
    return isdigit((unsigned char)c) ? c - '0' : tolower((unsigned char)c) - 'a' + 10;
}

/* SSID come lo scrive wpa_supplicant (\xNN, \\, \", \e, \n, \r, \t) ->
 * byte */
static int decodifica(const char *s, uint8_t *out, int max)
{
    int n = 0;
    while (*s && n < max) {
        if (s[0] == '\\' && s[1]) {
            char c = s[1];
            if (c == 'x' && isxdigit((unsigned char)s[2]) && isxdigit((unsigned char)s[3])) {
                out[n++] = (uint8_t)(esa(s[2]) << 4 | esa(s[3]));
                s += 4;
                continue;
            }
            const char *da = "\\\"enrt", *a = "\\\"\x1b\n\r\t";
            const char *p = strchr(da, c);
            if (p) {
                out[n++] = (uint8_t)a[p - da];
                s += 2;
                continue;
            }
        }
        out[n++] = (uint8_t)*s++;
    }
    return n;
}

/* byte -> testo da mostrare (UTF-8; i caratteri di controllo come "?") */
static QString testo_ssid(const uint8_t *s, int len)
{
    char t[33];
    int n = len < 32 ? len : 32;
    for (int i = 0; i < n; i++)
        t[i] = s[i] < 32 || s[i] == 127 ? '?' : (char)s[i];
    t[n] = '\0';
    return QString::fromUtf8(t);
}

static void esadecimale(const uint8_t *s, int len, char *out)
{
    static const char c[] = "0123456789abcdef";
    for (int i = 0; i < len; i++) {
        out[2 * i] = c[s[i] >> 4];
        out[2 * i + 1] = c[s[i] & 15];
    }
    out[2 * len] = '\0';
}

static int stessa(const uint8_t *a, int la, const uint8_t *b, int lb)
{
    return la == lb && !memcmp(a, b, (size_t)la);
}

static int sicurezza(const rete_t *r)
{
    if (r->eap) return AZIENDALE;
    if (r->psk) return r->sae ? WPA2_WPA3 : r->wpa2 ? WPA2 : WPA;
    if (r->sae) return WPA3;
    if (r->wep) return WEP;
    return APERTA;
}

/* "campo<TAB>campo..." -> puntatori ai campi (la riga viene spezzata) */
static int campi(char *riga, char **c, int max)
{
    int n = 0;
    while (n < max) {
        c[n++] = riga;
        riga = strchr(riga, '\t');
        if (!riga)
            break;
        *riga++ = '\0';
    }
    return n;
}

/* --- dati da wpa_supplicant ------------------------------------------- */

static void leggi_stato()
{
    char *r, *s;
    collegato = 0;
    cur_id = -1;
    cur_len = 0;
    if (wpa_comando(buf, sizeof(buf), "STATUS") < 0)
        return;
    for (r = strtok_r(buf, "\n", &s); r; r = strtok_r(nullptr, "\n", &s)) {
        if (!strncmp(r, "wpa_state=", 10))
            collegato = !strcmp(r + 10, "COMPLETED");
        else if (!strncmp(r, "id=", 3))
            cur_id = atoi(r + 3);
        else if (!strncmp(r, "ssid=", 5))
            cur_len = decodifica(r + 5, cur_ssid, 32);
    }
    ind_attuale(IFACE, ip, sizeof(ip));
}

/* segna su reti[] quali sono gia' salvate */
static void leggi_salvate()
{
    char *r, *s, *c[4];
    uint8_t ss[32];
    for (int i = 0; i < n_reti; i++)
        reti[i].salvata = -1;
    if (wpa_comando(buf, sizeof(buf), "LIST_NETWORKS") < 0)
        return;
    for (r = strtok_r(buf, "\n", &s); r; r = strtok_r(nullptr, "\n", &s)) {
        if (!isdigit((unsigned char)r[0]) || campi(r, c, 4) < 2)
            continue;               /* l'intestazione */
        int l = decodifica(c[1], ss, 32);
        for (int i = 0; i < n_reti; i++)
            if (stessa(reti[i].ssid, reti[i].len, ss, l))
                reti[i].salvata = atoi(c[0]);
    }
}

static int per_segnale(const void *a, const void *b)
{
    return ((const rete_t *)b)->segnale - ((const rete_t *)a)->segnale;
}

static void leggi_risultati()
{
    char *r, *s, *c[5];
    uint8_t ss[32];
    uint8_t prima[32];
    int lprima = n_reti > 0 ? reti[scelta].len : 0;
    if (n_reti > 0)
        memcpy(prima, reti[scelta].ssid, (size_t)lprima);
    n_reti = 0;
    if (wpa_comando(buf, sizeof(buf), "SCAN_RESULTS") < 0)
        return;
    for (r = strtok_r(buf, "\n", &s); r; r = strtok_r(nullptr, "\n", &s)) {
        if (campi(r, c, 5) < 5 || !isdigit((unsigned char)c[1][0]))
            continue;               /* intestazione o riga strana */
        int l = decodifica(c[4], ss, 32), k;
        int nulli = 1;
        for (k = 0; k < l; k++)
            nulli &= ss[k] == 0;
        if (l == 0 || nulli)
            continue;               /* rete nascosta */
        for (k = 0; k < n_reti && !stessa(reti[k].ssid, reti[k].len, ss, l); k++)
            ;
        if (k == n_reti) {
            if (n_reti == MAX_RETI)
                continue;
            memset(&reti[k], 0, sizeof(reti[k]));
            memcpy(reti[k].ssid, ss, (size_t)l);
            reti[k].len = l;
            reti[k].segnale = -1000;
            n_reti++;
        }
        rete_t *t = &reti[k];
        int dbm = atoi(c[2]);
        if (dbm > t->segnale) {
            t->segnale = dbm;
            t->freq = atoi(c[1]);
        }
        t->eap |= strstr(c[3], "EAP") != nullptr;
        t->psk |= strstr(c[3], "PSK") != nullptr;
        t->wpa2 |= strstr(c[3], "WPA2-PSK") || strstr(c[3], "RSN-PSK");
        t->sae |= strstr(c[3], "SAE") != nullptr;
        t->wep |= strstr(c[3], "WEP") != nullptr;
    }
    qsort(reti, (size_t)n_reti, sizeof(reti[0]), per_segnale);
    leggi_salvate();
    scelta = 0;                     /* resta sulla rete scelta, se c'e' ancora */
    for (int i = 0; i < n_reti; i++)
        if (stessa(reti[i].ssid, reti[i].len, prima, lprima))
            scelta = i;
}

/* --- cosa si vede ----------------------------------------------------- */

static int qualita(int dbm)
{
    int q = 2 * (dbm + 100);
    return q < 0 ? 0 : q > 100 ? 100 : q;
}

static int e_attuale(const rete_t *r)
{
    return collegato && stessa(r->ssid, r->len, cur_ssid, cur_len);
}

static void mostra_stato()
{
    if (stato == COLLEGO)
        testo_stato = QStringLiteral("Mi collego...");
    else if (collegato)
        testo_stato = QStringLiteral("Collegato a %1  %2")
                          .arg(testo_ssid(cur_ssid, cur_len),
                               ip[0] ? QString::fromLatin1(ip) : QStringLiteral("(nessun indirizzo)"));
    else
        testo_stato = QStringLiteral("Non collegato");
    colore_stato = collegato ? VERDE : GRIGIO;
    ridisegna();
}

static void aggiorna()
{
    leggi_stato();
    leggi_risultati();
    mostra_stato();
}

static void mostra_pannello(const QString &titolo, const QString &testo, bool con_campo,
                            const QString &tasti)
{
    pan_titolo = titolo;
    pan_testo = testo;
    pan_colore = BIANCO;
    pan_aiuto = tasti;
    campo_visibile = con_campo;
    campo_len = 0;
    password_nascosta = true;
    pan_visibile = true;
    ridisegna();
}

static void nascondi_pannello()
{
    pan_visibile = false;
    memset(campo, 0, sizeof(campo));
    campo_len = 0;
    ridisegna();
}

static void esito(int bene, const QString &titolo, const QString &testo)
{
    stato = ESITO;
    mostra_pannello(titolo, testo, false, QStringLiteral("Invio o Esc: torna all'elenco"));
    pan_colore = bene ? VERDE : ROSSO;
    mostra_stato();
}

static void torna_elenco()
{
    stato = ELENCO;
    nascondi_pannello();
    aggiorna();
}

/* --- la prova --------------------------------------------------------- */

/* se c'e' una prova in corso: via la rete aggiunta, riaccese le altre
 * (SELECT_NETWORK le spegne), di nuovo sulla rete di prima */
static void ripristina()
{
    if (nid_prova < 0)
        return;
    if (nuova_prova)
        wpa_ok("REMOVE_NETWORK %d", nid_prova);
    wpa_ok("ENABLE_NETWORK all");
    wpa_ok("REASSOCIATE");
    nid_prova = -1;
    nuova_prova = 0;
}

static void ferma_timer_prova()
{
    if (timer_prova)
        timer_prova->stop();
}

static void fallita(const char *motivo)
{
    ferma_timer_prova();
    ripristina();
    leggi_stato();
    esito(0, testo_ssid(prova.ssid, prova.len),
          QStringLiteral("Non riuscito: %1.\nResta la rete di prima.").arg(QString::fromUtf8(motivo)));
}

/* riuscita: via le copie vecchie con lo stesso nome, la precedenza su
 * tutte le altre, riaccese le altre, e su disco */
static int salva(int nid)
{
    char *r, *s, *c[4];
    int ids[64], n = 0, max = 0;
    uint8_t ss[32];
    if (wpa_comando(buf, sizeof(buf), "LIST_NETWORKS") < 0)
        return -1;
    for (r = strtok_r(buf, "\n", &s); r && n < 64; r = strtok_r(nullptr, "\n", &s)) {
        if (!isdigit((unsigned char)r[0]) || campi(r, c, 4) < 2)
            continue;
        int id = atoi(c[0]), l = decodifica(c[1], ss, 32);
        if (id == nid)
            continue;
        ids[n++] = stessa(ss, l, prova.ssid, prova.len) ? -1 - id : id;
    }
    for (int i = 0; i < n; i++) {
        char p[24];
        if (ids[i] < 0) {
            wpa_ok("REMOVE_NETWORK %d", -1 - ids[i]);
        } else if (wpa_comando(p, sizeof(p), "GET_NETWORK %d priority", ids[i]) > 0 &&
                   isdigit((unsigned char)p[0]) && atoi(p) > max) {
            max = atoi(p);
        }
    }
    if (wpa_ok("SET_NETWORK %d priority %d", nid, max + 1) || wpa_ok("ENABLE_NETWORK all"))
        return -1;
    return wpa_ok("SAVE_CONFIG");
}

static void riuscita()
{
    ferma_timer_prova();
    int salvata = salva(nid_prova) == 0;
    nid_prova = -1;
    nuova_prova = 0;
    leggi_stato();
    esito(1, testo_ssid(prova.ssid, prova.len),
          QStringLiteral("Collegato, indirizzo %1.\n%2")
              .arg(QString::fromLatin1(ip),
                   salvata ? QStringLiteral("Rete salvata: si ricollega anche ai prossimi avvii.")
                           : QStringLiteral("Attenzione: la rete non si e' potuta salvare.")));
}

static void controlla_indirizzo()
{
    if (stato != COLLEGO || !fase_dhcp)
        return;
    ind_attuale(IFACE, ip, sizeof(ip));
    if (ip[0])
        riuscita();
}

void app_tic_prova()
{
    static const char *const punti[4] = { "", ".", "..", "..." };
    uint32_t passati = app_ms() - inizio_prova;
    if (!fase_dhcp && passati > ATTESA_ASSOC_MS) {
        fallita("la rete non risponde (troppo lontana?)");
        return;
    }
    if (fase_dhcp && passati > ATTESA_DHCP_MS) {
        fallita("nessun indirizzo dal DHCP");
        return;
    }
    pan_testo = QStringLiteral("%1%2")
                    .arg(fase_dhcp ? QStringLiteral("Associato, aspetto l'indirizzo")
                                   : QStringLiteral("Mi collego"),
                         QLatin1String(punti[passati / 500 % 4]));
    ridisegna();
}

bool app_prova_in_corso()
{
    return stato == COLLEGO;
}

static void prova_rete(int nid, int nuova)
{
    nid_prova = nid;
    nuova_prova = nuova;
    if (wpa_ok("SELECT_NETWORK %d", nid)) {
        fallita("wpa_supplicant non accetta la rete");
        return;
    }
    stato = COLLEGO;
    fase_dhcp = 0;
    inizio_prova = app_ms();
    mostra_pannello(testo_ssid(prova.ssid, prova.len), QStringLiteral("Mi collego"), false,
                    QStringLiteral("Esc: annulla"));
    mostra_stato();
    if (timer_prova)
        timer_prova->start(500);
}

/* una rete nuova fra quelle del supplicant; il suo id o -1 */
static int nuova_rete(int sic, const char *password)
{
    char r[32], hex[65];
    if (wpa_comando(r, sizeof(r), "ADD_NETWORK") <= 0 || !isdigit((unsigned char)r[0]))
        return -1;
    int nid = atoi(r), ok;
    esadecimale(prova.ssid, prova.len, hex);
    ok = !wpa_ok("SET_NETWORK %d ssid %s", nid, hex);
    if (ok && sic == APERTA) {
        ok = !wpa_ok("SET_NETWORK %d key_mgmt NONE", nid);
    } else if (ok && sic == WPA3) {
        ok = !wpa_ok("SET_NETWORK %d key_mgmt SAE", nid) &&
             !wpa_ok("SET_NETWORK %d sae_password \"%s\"", nid, password) &&
             !wpa_ok("SET_NETWORK %d ieee80211w 2", nid);
    } else if (ok) {                /* WPA, WPA2, WPA2/WPA3: il PSK va bene per tutte */
        uint8_t k[32];
        if (strlen(password) == 64) {           /* gia' una chiave esadecimale */
            memcpy(hex, password, 65);
        } else {
            psk_calcola(password, prova.ssid, (size_t)prova.len, k);
            esadecimale(k, 32, hex);
            memset(k, 0, sizeof(k));
        }
        ok = !wpa_ok("SET_NETWORK %d key_mgmt WPA-PSK", nid) &&
             !wpa_ok("SET_NETWORK %d psk %s", nid, hex);
        memset(hex, 0, sizeof(hex));
    }
    if (!ok) {
        wpa_ok("REMOVE_NETWORK %d", nid);
        return -1;
    }
    return nid;
}

static int password_valida(int sic, const char *p, const char **errore)
{
    size_t n = strlen(p);
    if (sic == WPA3) {
        *errore = "Scrivi la password.";
        return n > 0;
    }
    int esadec = n == 64;
    for (size_t i = 0; esadec && i < n; i++)
        esadec = isxdigit((unsigned char)p[i]);
    *errore = "La password WPA va da 8 a 63 caratteri.";
    return esadec || (n >= 8 && n <= 63);
}

static void conferma_password()
{
    const char *errore;
    int sic = sicurezza(&prova);
    campo[campo_len] = '\0';
    if (!campo[0] && prova.salvata >= 0) {      /* vuota: quella salvata */
        nascondi_pannello();
        prova_rete(prova.salvata, 0);
        return;
    }
    if (!password_valida(sic, campo, &errore)) {
        pan_testo = QString::fromUtf8(errore);
        pan_colore = ROSSO;
        errore_mostrato = 1;
        ridisegna();
        return;
    }
    int nid = nuova_rete(sic, campo);
    nascondi_pannello();                         /* svuota anche la casella */
    if (nid < 0) {
        fallita("wpa_supplicant non accetta la configurazione");
        return;
    }
    prova_rete(nid, 1);
}

static void scegli()
{
    if (n_reti == 0)
        return;
    prova = reti[scelta];
    int sic = sicurezza(&prova);
    const QString nome = testo_ssid(prova.ssid, prova.len);
    if (sic == AZIENDALE || sic == WEP) {
        esito(0, nome, sic == WEP ? QStringLiteral("Le reti WEP (protezione superata) non sono gestite.")
                                  : QStringLiteral("Le reti aziendali (802.1X) non sono gestite."));
        return;
    }
    if (e_attuale(&prova) && sic == APERTA) {
        esito(1, nome, QStringLiteral("Sei gia' collegato a questa rete."));
        return;
    }
    if (sic == APERTA) {
        int nid = prova.salvata >= 0 ? prova.salvata : nuova_rete(APERTA, "");
        if (nid < 0)
            fallita("wpa_supplicant non accetta la configurazione");
        else
            prova_rete(nid, prova.salvata < 0);
        return;
    }
    stato = PASSWORD;
    errore_mostrato = 0;
    if (e_attuale(&prova))
        snprintf(suggerimento, sizeof(suggerimento), "Sei gia' collegato: scrivi la nuova password per cambiarla.");
    else if (prova.salvata >= 0)
        snprintf(suggerimento, sizeof(suggerimento), "Rete salvata: lascia vuoto per usare la password salvata.");
    else
        snprintf(suggerimento, sizeof(suggerimento), "Rete %s: scrivi la password.", NOMI_SIC[sic]);
    mostra_pannello(nome, QString::fromUtf8(suggerimento), true,
                    QStringLiteral("Invio: collega   Tab: mostra/nascondi   Esc: indietro"));
}

static void cerca()
{
    wpa_ok("SCAN");                 /* OK, o FAIL-BUSY se ne sta gia' facendo una */
}

/* --- tasti ------------------------------------------------------------ */

void app_tasto(uint32_t k)
{
    switch (stato) {
    case ELENCO:
        if ((k == TASTO_SU || k == TASTO_SINISTRA || k == TASTO_GIU || k == TASTO_DESTRA) && n_reti) {
            scelta = (scelta + (k == TASTO_SU || k == TASTO_SINISTRA ? n_reti - 1 : 1)) % n_reti;
            ridisegna();
        } else if (k == TASTO_INVIO) {
            scegli();
        } else if (k == 'r' || k == 'R') {
            cerca();
        } else if (k == TASTO_ESC) {
            app_fine = 1;
        }
        break;
    case PASSWORD:
        if (errore_mostrato && ((k >= 32 && k <= 126) || k == TASTO_CANCELLA)) {
            pan_testo = QString::fromUtf8(suggerimento);    /* si riscrive: via l'errore */
            pan_colore = BIANCO;
            errore_mostrato = 0;
        }
        if (k >= 32 && k <= 126) {
            if (campo_len < (int)sizeof(campo) - 1)
                campo[campo_len++] = (char)k;
        } else if (k == TASTO_CANCELLA) {
            if (campo_len > 0)
                campo[--campo_len] = '\0';
        } else if (k == TASTO_TAB) {
            password_nascosta = !password_nascosta;
        } else if (k == TASTO_INVIO) {
            conferma_password();
            return;
        } else if (k == TASTO_ESC) {
            stato = ELENCO;
            nascondi_pannello();
            return;
        }
        ridisegna();
        break;
    case COLLEGO:
        if (k == TASTO_ESC) {
            ferma_timer_prova();
            ripristina();
            torna_elenco();
        }
        break;
    case ESITO:
        if (k == TASTO_INVIO || k == TASTO_ESC)
            torna_elenco();
        break;
    case BLOCCATO:
        if (k == TASTO_ESC || k == TASTO_INVIO)
            app_fine = 1;
        break;
    }
}

/* --- eventi ----------------------------------------------------------- */

static int numero_dopo(const char *s, const char *chiave)
{
    const char *p = strstr(s, chiave);
    return p ? atoi(p + strlen(chiave)) : -1;
}

void app_eventi_wpa()
{
    char e[512];
    int nuovi_risultati = 0, cambio = 0;
    while (wpa_evento(e, sizeof(e)) > 0) {
        if (!strncmp(e, "CTRL-EVENT-SCAN-RESULTS", 23))
            nuovi_risultati = 1;
        else if (!strncmp(e, "CTRL-EVENT-CONNECTED", 20) || !strncmp(e, "CTRL-EVENT-DISCONNECTED", 23))
            cambio = 1;
        if (stato != COLLEGO)
            continue;
        if (!strncmp(e, "CTRL-EVENT-CONNECTED", 20) && numero_dopo(e, "[id=") == nid_prova && !fase_dhcp) {
            fase_dhcp = 1;
            inizio_prova = app_ms();
            controlla_indirizzo();
        } else if (!strncmp(e, "CTRL-EVENT-SSID-TEMP-DISABLED", 29) && numero_dopo(e, "id=") == nid_prova) {
            fallita(strstr(e, "reason=WRONG_KEY") ? "password sbagliata"
                                                  : "la rete rifiuta la connessione");
        }
    }
    if (stato == ELENCO && nuovi_risultati) {
        leggi_stato();
        leggi_risultati();
        mostra_stato();
    } else if (stato == ELENCO && cambio) {
        leggi_stato();
        leggi_salvate();
        mostra_stato();
    }
}

void app_indirizzo()
{
    ind_svuota();
    if (stato == COLLEGO) {
        controlla_indirizzo();
    } else {
        ind_attuale(IFACE, ip, sizeof(ip));
        mostra_stato();
    }
}

int app_fd_wpa()
{
    return wpa_fd_eventi();
}

int app_fd_indirizzo()
{
    return ind_fd();
}

/* --- disegno ---------------------------------------------------------- */

static QString famiglia = QStringLiteral("Roboto");

static QFont font(int px, bool medio = false)
{
    QFont f(famiglia);
    f.setPixelSize(px);
    f.setWeight(medio ? QFont::Medium : QFont::Normal);
    return f;
}

static QColor c(QRgb x)
{
    return QColor::fromRgb(x);
}

/* il simbolo del WiFi: un punto e tre archi */
static void simbolo_wifi(QPainter &p, int x, int y, int lato, QRgb colore)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(c(colore), lato / 9.0, Qt::SolidLine, Qt::RoundCap));
    const QPointF centro(x + lato / 2.0, y + lato * 0.85);
    for (int i = 1; i <= 3; i++) {
        qreal r = lato * 0.27 * i;
        p.drawArc(QRectF(centro.x() - r, centro.y() - r, 2 * r, 2 * r), 45 * 16, 90 * 16);
    }
    p.setPen(Qt::NoPen);
    p.setBrush(c(colore));
    p.drawEllipse(centro, lato / 12.0, lato / 12.0);
    p.restore();
}

/* il segno di spunta davanti alla rete attuale */
static void spunta(QPainter &p, int x, int y, QRgb colore)
{
    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(c(colore), 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPolyline(QPolygonF({ QPointF(x, y + 8), QPointF(x + 5, y + 13), QPointF(x + 14, y + 2) }));
    p.restore();
}

static void riga_rete(QPainter &p, int i, int x, int y, int w)
{
    const rete_t *r = &reti[i];
    const QFont f = font(16);
    const QFontMetrics fm(f);
    if (i == scelta) {
        /* la scelta; piu' spenta mentre il pannello e' sopra */
        p.save();
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(c(pan_visibile ? SPENTO : SCELTA));
        p.drawRoundedRect(QRectF(x, y, w, 40), 6, 6);
        p.restore();
    }

    /* quattro tacche di segnale */
    int accese = (qualita(r->segnale) + 24) / 25;
    for (int b = 0; b < 4; b++)
        p.fillRect(x + 10 + b * 7, y + 10 + 15 - 5 * b, 4, 5 + 5 * b, c(b < accese ? BIANCO : SPENTO));

    const QString banda = r->freq < 3000 ? QStringLiteral("2,4 GHz")
                          : r->freq < 5925 ? QStringLiteral("5 GHz")
                                           : QStringLiteral("6 GHz");
    const QString info = QStringLiteral("%1%2   %3   %4%")
                             .arg(r->salvata >= 0 ? QStringLiteral("salvata   ") : QString(),
                                  QLatin1String(NOMI_SIC[sicurezza(r)]), banda)
                             .arg(qualita(r->segnale), 3);
    const int li = fm.horizontalAdvance(info);
    p.setFont(f);
    p.setPen(c(GRIGIO));
    p.drawText(QRect(x + w - 10 - li, y, li, 40), Qt::AlignVCenter | Qt::AlignLeft, info);

    int xn = x + 10 + 26 + 12;
    const bool att = e_attuale(r);
    if (att) {
        spunta(p, xn, y + 12, VERDE);
        xn += 22;
    }
    const int ln = x + w - 10 - li - 12 - xn;
    p.setPen(c(att ? VERDE : BIANCO));
    p.drawText(QRect(xn, y, ln, 40), Qt::AlignVCenter | Qt::AlignLeft,
               fm.elidedText(testo_ssid(r->ssid, r->len), Qt::ElideRight, ln));
}

static void pannello(QPainter &p, int w, int h)
{
    const int pw = 600, pad = 20, gap = 14, iw = pw - 2 * pad, hc = 40;
    const QFont ft = font(20, true), fn = font(16);
    const QFontMetrics mt(ft), mn(fn);
    const QRect rt = mn.boundingRect(QRect(0, 0, iw, 1000), Qt::TextWordWrap, pan_testo);
    const int ph = pad + mt.height() + gap + rt.height() + gap + (campo_visibile ? hc + gap : 0) +
                   mn.height() + pad;
    const int px = (w - pw) / 2, py = (h - ph) / 2;

    p.save();
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(c(SCELTA), 2));
    p.setBrush(c(PANNELLO));
    p.drawRoundedRect(QRectF(px + 1, py + 1, pw - 2, ph - 2), 10, 10);
    p.restore();

    int y = py + pad;
    p.setFont(ft);
    p.setPen(c(BIANCO));
    p.drawText(QRect(px + pad, y, iw, mt.height()), Qt::AlignLeft | Qt::AlignTop,
               mt.elidedText(pan_titolo, Qt::ElideRight, iw));
    y += mt.height() + gap;
    p.setFont(fn);
    p.setPen(c(pan_colore));
    p.drawText(QRect(px + pad, y, iw, rt.height()), Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap,
               pan_testo);
    y += rt.height() + gap;
    if (campo_visibile) {
        p.save();
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(c(SCELTA), 2));
        p.setBrush(c(SFONDO));
        p.drawRoundedRect(QRectF(px + pad + 1, y + 1, iw - 2, hc - 2), 6, 6);
        p.restore();
        /* la password a pallini, o in chiaro con Tab; il cursore e' fisso
         * (un lampeggio sveglierebbe il programma due volte al secondo) */
        campo[campo_len] = '\0';
        const QString t = password_nascosta ? QString(campo_len, QChar(0x2022)) : QString::fromLatin1(campo);
        const int spazio = iw - 24, lt = mn.horizontalAdvance(t);
        int xt = px + pad + 12;
        if (lt > spazio)
            xt -= lt - spazio;          /* si vede la fine, dove si scrive */
        p.save();
        p.setClipRect(px + pad + 4, y, iw - 8, hc);
        p.setPen(c(BIANCO));
        p.drawText(QRect(xt, y, lt + 4, hc), Qt::AlignVCenter | Qt::AlignLeft, t);
        p.fillRect(xt + lt + 1, y + (hc - mn.height()) / 2, 2, mn.height(), c(BIANCO));
        p.restore();
        y += hc + gap;
    }
    p.setFont(fn);
    p.setPen(c(GRIGIO));
    p.drawText(QRect(px + pad, y, iw, mn.height()), Qt::AlignLeft | Qt::AlignTop, pan_aiuto);
}

void app_disegna(QPainter &p, int w, int h)
{
    const int pad = 12;
    p.fillRect(0, 0, w, h, c(SFONDO));

    /* la barra: titolo a sinistra, stato a destra */
    const QFont ft = font(28, true), fn = font(16);
    const QFontMetrics mt(ft), mn(fn);
    const int hb = mt.height();
    simbolo_wifi(p, pad, pad + (hb - 26) / 2, 26, BIANCO);
    p.setFont(ft);
    p.setPen(c(BIANCO));
    const QString titolo = QStringLiteral("Reti WiFi");
    p.drawText(QRect(pad + 36, pad, 400, hb), Qt::AlignLeft | Qt::AlignVCenter, titolo);
    const int ls = w - 2 * pad - 36 - mt.horizontalAdvance(titolo) - 24;
    p.setFont(fn);
    p.setPen(c(colore_stato));
    p.drawText(QRect(w - pad - ls, pad, ls, hb), Qt::AlignRight | Qt::AlignVCenter,
               mn.elidedText(testo_stato, Qt::ElideRight, ls));

    /* l'aiuto in basso */
    const int ya = h - pad - mn.height();
    p.setPen(c(GRIGIO));
    p.drawText(QRect(pad, ya, w - 2 * pad, mn.height()), Qt::AlignHCenter | Qt::AlignTop,
               QStringLiteral("Su/Giu: scegli    Invio: collega    R: cerca di nuovo    Esc: esci"));

    /* l'elenco, che scorre per tenere visibile la rete scelta */
    const int y0 = pad + hb + 8, y1 = ya - 8, passo = 44;
    const int visibili = std::max(1, (y1 - y0 + 4) / passo);
    if (n_reti == 0 && stato != BLOCCATO) {
        p.setPen(c(GRIGIO));
        p.drawText(QRect(pad, y0, w - 2 * pad, 40), Qt::AlignLeft | Qt::AlignVCenter,
                   QStringLiteral("Cerco le reti..."));
    }
    if (scelta < primo)
        primo = scelta;
    if (scelta >= primo + visibili)
        primo = scelta - visibili + 1;
    if (primo > std::max(0, n_reti - visibili))
        primo = std::max(0, n_reti - visibili);
    for (int i = primo; i < n_reti && i < primo + visibili; i++)
        riga_rete(p, i, pad, y0 + (i - primo) * passo, w - 2 * pad);

    if (pan_visibile)
        pannello(p, w, h);
}

/* --- inizio e fine ---------------------------------------------------- */

static void bloccato(const QString &testo)
{
    stato = BLOCCATO;
    mostra_pannello(QStringLiteral("Reti WiFi"), testo, false, QStringLiteral("Esc: chiudi"));
    pan_colore = ROSSO;
}

void app_carica_font(const char *cartella)
{
    const QString f = QString::fromLocal8Bit(cartella ? cartella : "/usr/share/fonts/truetype");
    for (const char *peso : { "Regular", "Medium" }) {
        int id = QFontDatabase::addApplicationFont(f + QStringLiteral("/Roboto-") + QLatin1String(peso) +
                                                   QStringLiteral(".ttf"));
        if (id < 0)
            fprintf(stderr, "reti: font Roboto-%s non trovato in %s\n", peso,
                    f.toLocal8Bit().constData());
        else if (!QFontDatabase::applicationFontFamilies(id).isEmpty())
            famiglia = QFontDatabase::applicationFontFamilies(id).first();
    }
}

void app_inizia()
{
    timer_prova = new QTimer;
    QObject::connect(timer_prova, &QTimer::timeout, [] { app_tic_prova(); });
    timer_ricerca = new QTimer;
    QObject::connect(timer_ricerca, &QTimer::timeout, [] {
        if (stato == ELENCO)
            cerca();
    });

    ind_apri();
#ifndef HOMETERMINAL_PC
    if (access("/sys/class/net/" IFACE, F_OK) != 0) {
        bloccato(QStringLiteral("Chiavetta WiFi non trovata (" IFACE " non c'e'): inseriscila, meglio "
                                "sull'hub alimentato, e riapri."));
        return;
    }
#endif
    int e = wpa_apri(IFACE);
    if (e == -EACCES || e == -EPERM) {
        bloccato(QStringLiteral("Permesso negato sul controllo del WiFi: l'utente deve essere nel gruppo "
                                "netdev (vale dal prossimo login)."));
        return;
    }
    if (e < 0) {
        bloccato(QStringLiteral("wpa_supplicant non risponde (%1): guarda il servizio "
                                "wpa_supplicant@" IFACE ".").arg(QString::fromLocal8Bit(strerror(-e))));
        return;
    }
    aggiorna();
    cerca();
    timer_ricerca->start(RICERCA_OGNI_MS);
}

void app_esci()
{
    ferma_timer_prova();
    ripristina();
    wpa_chiudi();
    ind_chiudi();
}
