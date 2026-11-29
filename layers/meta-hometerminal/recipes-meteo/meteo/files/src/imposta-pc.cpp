/*
 * meteo-imposta - prova sul PC: la stessa logica e lo stesso
 * disegno della finestra (imposta.cpp), con lo schermo in memoria (Qt
 * "offscreen", niente Wayland) e la rete finta: le risposte vengono da
 * file. Un copione preme i tasti (solo tastiera), salva uno screenshot
 * per passo e controlla il file scritto e la cache del meteo.
 *
 *   meteo-imposta-pc <cartella png> <cartella dati> <risorse> [font]
 *
 * Nella cartella dati: previsioni.json e aria.json (la citta' di
 * partenza, gia' nella cache del meteo), luoghi.json (la risposta della
 * ricerca), previsioni-2.json e aria-2.json (il primo luogo trovato).
 * HOME la sceglie chi lancia la prova (pc/prova-sul-pc): li' finiscono
 * ~/.config/meteo.conf e la cache. E' il binario per la scheda
 * (ARM): si lancia con qemu-arm.
 */
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <cstdio>
#include <cstring>
#include <unistd.h>

#include "conf.h"
#include "disegno.h"
#include "imposta.h"
#include "meteo.h"

#define L 800
#define A 448

static Imposta *imp;
static const char *png, *dati;
static int errori, n_png;
static QString cercato;
static double scaricato_lat;
static int scaricati, chiusa;

static QByteArray leggi(const char *nome)
{
    QFile f(QString::fromLocal8Bit(dati) + QLatin1Char('/') + QLatin1String(nome));
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

static void foto(const char *nome)
{
    QImage img(L, A, QImage::Format_RGB32);
    {
        QPainter p(&img);
        imp->disegna(p, L, A);
    }
    char f[512];
    snprintf(f, sizeof(f), "%s/imposta-%d-%s.png", png, ++n_png, nome);
    img.convertToFormat(QImage::Format_RGB16).save(QString::fromLocal8Bit(f));
    printf("%s\n", f);
}

static void controlla(bool ok, const char *cosa)
{
    printf("%s %s\n", ok ? "OK  " : "NO  ", cosa);
    if (!ok)
        errori++;
}

static void premi(int e)
{
    imp->premi(e);
}

static void scrivi(const char *s)
{
    for (const QChar c : QString::fromUtf8(s))
        imp->tasto(c == QLatin1Char(' ') ? TASTO_SPAZIO : TASTO_NESSUNO, QString(c));
}

int main(int argc, char **argv)
{
    if (argc < 4) {
        fprintf(stderr, "uso: meteo-imposta-pc <cartella png> <cartella dati> <risorse> [font]\n");
        return 2;
    }
    png = argv[1];
    dati = argv[2];
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    ui_inizia(argv[3], argc > 4 ? argv[4] : nullptr);

    /* la cache del meteo, della citta' di partenza (Roma) */
    const QByteArray cache = meteo_cartella_cache().toLocal8Bit();
    conf_scrivi_file((cache + "/previsioni.json").constData(), leggi("previsioni.json").constData(),
                     (size_t)leggi("previsioni.json").size());
    conf_scrivi_file((cache + "/aria.json").constData(), leggi("aria.json").constData(),
                     (size_t)leggi("aria.json").size());
    unlink(conf_utente());

    Imposta i(conf_utente());
    imp = &i;
    i.cerca = [](const QString &nome) {
        cercato = nome;
        imp->luoghi(leggi("luoghi.json"));
    };
    i.scarica = [](double lat, double) {
        scaricato_lat = lat;
        scaricati++;
        imp->previsioni(leggi("previsioni-2.json"), leggi("aria-2.json"));
    };
    i.chiudi = [] { chiusa++; };
    i.inizia();
    foto("inizio");
    controlla(scaricati == 0, "all'inizio l'anteprima viene dalla cache (stesso luogo)");
    controlla(!i.modificata(), "all'inizio niente da salvare");

    /* la citta': si scrive, Invio cerca, Invio sceglie il primo */
    premi(E_CAMPO);
    scrivi("bologna");
    foto("scritto");
    imp->tasto(TASTO_INVIO, QStringLiteral("\r"));
    controlla(cercato == QStringLiteral("bologna"), "Invio nella casella cerca il nome scritto");
    foto("luoghi");
    imp->tasto(TASTO_GIU, QString());
    imp->tasto(TASTO_SU, QString());
    imp->tasto(TASTO_INVIO, QStringLiteral("\r"));
    controlla(!strcmp(i.configurazione().citta, "Bologna"), "scelto Bologna");
    controlla(scaricati == 1 && scaricato_lat > 44 && scaricato_lat < 45,
              "scaricate le previsioni di Bologna per l'anteprima");
    foto("bologna");

    /* i dati: due con il fuoco e Spazio, uno con le frecce */
    premi(E_DATO + DATO_ORE);               /* via le prossime ore */
    premi(E_DATO + DATO_POLLINI);           /* via i pollini */
    imp->tasto(TASTO_SINISTRA, QString());  /* colonna di sinistra: pressione */
    imp->tasto(TASTO_GIU, QString());       /* pioggia */
    imp->tasto(TASTO_SPAZIO, QStringLiteral(" "));
    const unsigned attesi = (DATI_PREDEFINITI & ~(1u << DATO_ORE) & ~(1u << DATO_POLLINI)) | (1u << DATO_PIOGGIA);
    controlla(i.configurazione().dati == attesi, "caselle: ore e pollini tolti, pioggia aggiunta");
    foto("dati");

    premi(E_TEMA_SUCC);
    controlla(!strcmp(i.configurazione().tema, "acqua"), "tema dopo prato: acqua");
    foto("tema");

    /* Esc con modifiche: avvisa e resta; Ctrl+S salva */
    imp->tasto(TASTO_ESC, QString());
    controlla(chiusa == 0 && i.stato().contains(QStringLiteral("non salvate")), "Esc con modifiche avvisa");
    foto("avviso");
    imp->tasto(TASTO_SALVA, QString());
    controlla(!i.modificata(), "Ctrl+S salva");
    foto("salvato");

    conf_t letta;
    conf_predefinita(&letta);
    controlla(conf_leggi(&letta, conf_utente()) == 0, "il file c'e'");
    controlla(!strcmp(letta.citta, "Bologna") && letta.latitudine > 44 && letta.latitudine < 45 &&
                  letta.longitudine > 11 && letta.longitudine < 12,
              "nel file citta' e coordinate di Bologna");
    controlla(letta.dati == attesi && !strcmp(letta.tema, "acqua"), "nel file dati e tema scelti");
    {
        QFile f(QString::fromLocal8Bit(conf_utente()));
        const QByteArray t = f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
        printf("--- %s\n%s---\n", conf_utente(), t.constData());
        controlla(t.contains("latitudine = 44.") && !t.contains("latitudine = 44,"),
                 "numeri con il punto anche con la lingua italiana");
    }
    meteo_t m;
    controlla(meteo_leggi_cache(&m, letta.latitudine, letta.longitudine) == 0,
              "la cache del meteo ora e' di Bologna");

    imp->tasto(TASTO_ESC, QString());
    controlla(chiusa == 1, "Esc senza modifiche chiude");

    printf(errori ? "%d prove NON riuscite\n" : "tutte le prove OK\n", errori);
    return errori ? 1 : 0;
}
