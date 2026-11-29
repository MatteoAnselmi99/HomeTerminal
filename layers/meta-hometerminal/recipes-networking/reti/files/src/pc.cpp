/*
 * reti - prova sul PC: il disegno in memoria (Qt "offscreen",
 * niente Wayland), wpa_supplicant e l'indirizzo finti (wpa-pc.c, qui
 * sotto), i tasti li preme un copione e l'orologio e' finto (i 30 s
 * d'attesa passano subito). Salva uno screenshot per ogni passo e
 * controlla le reti salvate alla fine.
 *
 *   reti-pc <cartella per gli screenshot> [cartella dei font]
 *
 * E' il binario per la scheda (ARM): si lancia con qemu-arm
 * (pc/prova-sul-pc della recipe).
 */
#include <QGuiApplication>
#include <QImage>
#include <cstdio>
#include <cstring>

#include "app.h"
extern "C" {
#include "indirizzo.h"
int wpa_pc_in_coda(void);
void wpa_pc_stampa(void);
int wpa_pc_attuale(void);
extern int wpa_pc_salvataggi;
}

#define L 800
#define A 448

static uint32_t ms;
static const char *cartella;
static int errori;

/* --- indirizzo finto --------------------------------------------------- */

extern "C" {
int ind_apri(void) { return -1; }
int ind_fd(void) { return -1; }
void ind_chiudi(void) {}
void ind_svuota(void) {}
void ind_attuale(const char *iface, char *buf, size_t n)
{
    (void)iface;
    snprintf(buf, n, "%s", wpa_pc_attuale() == 0 ? "192.168.1.50" : "192.168.1.77");
}
}

/* --- schermo in memoria ------------------------------------------------ */

static void salva(const char *nome)
{
    QImage img(L, A, QImage::Format_RGB32);
    {
        QPainter p(&img);
        app_disegna(p, L, A);
    }
    char f[512];
    snprintf(f, sizeof(f), "%s/reti-%s.png", cartella, nome);
    img.convertToFormat(QImage::Format_RGB16).save(QString::fromLocal8Bit(f));
}

/* il tempo che passa: gli eventi del supplicant finto e il passo della
 * prova ogni 500 ms, come i timer veri */
static void avanza(uint32_t quanto)
{
    for (uint32_t t = 0; t < quanto; t += 10) {
        ms += 10;
        if (wpa_pc_in_coda())
            app_eventi_wpa();
        if (app_prova_in_corso() && ms % 500 == 0)
            app_tic_prova();
    }
}

static void tasti(const char *s)
{
    for (; *s; s++)
        app_tasto((uint32_t)(unsigned char)*s);
    avanza(50);
}

static void tasto(uint32_t k)
{
    app_tasto(k);
    avanza(50);
}

static void verifica(int cond, const char *cosa)
{
    printf("%s %s\n", cond ? "OK  " : "NO  ", cosa);
    errori += !cond;
}

int main(int argc, char **argv)
{
    cartella = argc > 1 ? argv[1] : ".";
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    app_carica_font(argc > 2 ? argv[2] : nullptr);
    app_ms = [] { return ms; };

    app_inizia();
    avanza(300);
    salva("1-elenco");

    /* Vodafone (salvata, terza per segnale): password sbagliata */
    tasto(TASTO_GIU);
    tasto(TASTO_GIU);
    salva("2-scelta");
    tasto(TASTO_INVIO);
    tasti("corta");
    tasto(TASTO_INVIO);
    salva("3-password-corta");
    for (int i = 0; i < 5; i++)
        tasto(TASTO_CANCELLA);
    tasti("sbagliata1");
    salva("4-password");
    tasto(TASTO_INVIO);
    avanza(600);
    salva("5-sbagliata");
    verifica(wpa_pc_attuale() == 0, "password sbagliata: si resta su CasaRossi");
    tasto(TASTO_INVIO);

    /* stessa rete, password giusta */
    tasto(TASTO_INVIO);
    tasti("password-giusta");
    tasto(TASTO_TAB);                   /* mostra la password */
    salva("6-mostrata");
    tasto(TASTO_INVIO);
    avanza(1500);
    salva("7-riuscita");
    verifica(wpa_pc_attuale() != 0, "password giusta: collegato alla rete nuova");
    verifica(wpa_pc_salvataggi == 1, "rete salvata su disco una volta");
    tasto(TASTO_INVIO);
    avanza(300);
    salva("8-elenco-dopo");

    /* rete WEP (Vecchia, la penultima): non gestita. La scelta resta su
     * Vodafone (terza) anche dopo l'aggiornamento dell'elenco. */
    for (int i = 0; i < 5; i++)
        tasto(TASTO_GIU);
    tasto(TASTO_INVIO);
    salva("9-non-gestita");
    verifica(wpa_pc_attuale() != 0, "rete WEP: nessun tentativo");
    tasto(TASTO_ESC);

    /* la rete lontana (l'ultima): nessuna risposta, dopo 30 s si torna
     * alla rete di prima */
    int prima = wpa_pc_attuale();
    tasto(TASTO_GIU);
    tasto(TASTO_INVIO);
    tasti("password-giusta");
    tasto(TASTO_INVIO);
    avanza(2000);
    salva("10-collego");
    avanza(30000);
    salva("11-scaduta");
    verifica(wpa_pc_attuale() == prima, "rete che non risponde: dopo 30 s resta quella di prima");
    tasto(TASTO_ESC);

    tasto(TASTO_ESC);
    verifica(app_fine == 1, "Esc sull'elenco chiude");
    app_esci();
    printf("reti alla fine:\n");
    wpa_pc_stampa();
    return errori ? 1 : 0;
}
