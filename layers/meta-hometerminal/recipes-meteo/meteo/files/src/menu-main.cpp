/*
 * menu - il menu delle modalita' all'avvio, sul display (Qt6).
 *
 * Tre voci: Meteo, Giochi, PC. Frecce per scegliere, Invio per avviare.
 * Nessun tempo limite: finche' non si preme un tasto il menu resta.
 * Stesso stile della dashboard meteo (pannelli di vetro, fondi, font):
 * lo schema "lista" nello stile "oceano", scelto dall'utente il
 * 2026-10-12 (gli altri schemi provati allora sono nella versione LVGL,
 * in archivio/lvgl-2026-10-24).
 *
 * Sulla scheda (lo lancia il servizio menu):
 *   menu [-r risorse] [-f font]
 * Invio su una voce esce con il codice 20 + voce (20 meteo, 21 giochi,
 * 22 pc): il servizio avvia quella modalita'. Ctrl-C o SIGTERM escono
 * con 0 (nessuna scelta). Esc non fa niente: il menu e' la casa.
 *
 * Sul PC (pc/prova-sul-pc) salva lo schermo in un PNG:
 *   menu -o menu.png [-s voce] [-d cartella dati meteo] [-T ora]
 */
#include <QDateTime>
#include <QFile>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QTimer>
#include <arpa/inet.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <unistd.h>

#include "conf.h"
#include "disegno.h"
#include "meteo.h"
#include "schermo.h"

/* uscita 20 + voce: il servizio sa quale modalita' avviare */
#define CODICE_MODO 20

struct modo_t {
    const char *id;
    const char *nome;
    const char *descrizione;
};

static const modo_t modi[] = {
    { "meteo", "Meteo", "Previsioni, aria e pollini" },
    { "giochi", "Giochi", "Invaders, Tetris, Pac-Man, Pong" },
    { "pc", "PC", "Terminale grafico: ranger, nvim, gcc" },
};
#define N_MODI ((int)(sizeof(modi) / sizeof(modi[0])))

/* oceano: mare aperto, vetro blu profondo, testo bianco */
static const Tema oceano = {
    "oceano", 0xffffff, 0xcdeeff, 0x7ff3ff, 0x2a9fd6, 0x003b5c, 100, 80, 0xbff6ff, 170, 90,
};
/* la voce scelta: alone e bordo turchese, una luce sul vetro */
static const Alone scelta = { 0x7ff3ff, 40, 3, 45 };
static const int RAGGIO = 22;

/* il riquadro delle voci, l'unico da ridisegnare quando si cambia voce */
static const QRect VOCI(300, 0, UI_L - 300, UI_A);

#define T(s) QStringLiteral(s)

/* "Cavo · 192.168.1.50", "WiFi · ..." o "Rete non collegata" */
static QString leggi_rete()
{
    struct ifaddrs *tutte, *i;
    char cavo[INET_ADDRSTRLEN] = "", wifi[INET_ADDRSTRLEN] = "";
    if (getifaddrs(&tutte) == 0) {
        for (i = tutte; i; i = i->ifa_next) {
            if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET || !(i->ifa_flags & IFF_UP))
                continue;
            auto *a = (struct sockaddr_in *)i->ifa_addr;
            if (!strcmp(i->ifa_name, "eth0"))
                inet_ntop(AF_INET, &a->sin_addr, cavo, sizeof(cavo));
            else if (!strcmp(i->ifa_name, "wlan0"))
                inet_ntop(AF_INET, &a->sin_addr, wifi, sizeof(wifi));
        }
        freeifaddrs(tutte);
    }
    if (cavo[0])
        return T("Cavo · ") + QLatin1String(cavo);
    if (wifi[0])
        return T("WiFi · ") + QLatin1String(wifi);
    return T("Rete non collegata");
}

class Menu : public Schermo {
public:
    conf_t conf;
    meteo_t meteo = {};         /* ultimi dati salvati dal meteo, se ci sono */
    int voce = 0;
    QString rete = T("Rete non collegata");

    void disegna(QPainter &p) override
    {
        const Tema &t = oceano;
        ui_sfondo(p, t);
        {
            Pannello pan(p, t, 10, 10, 290, 460, RAGGIO);
            ui_testo(p, T("HomeTerminal System 1.0"), ui_font('M', 20), t.testo, 20, 16);
            ui_testo(p, ui_orologio('O'), ui_font('L', 84), t.testo, 0, 56, 290, CENTRO);
            ui_testo(p, ui_orologio('D'), ui_font('R', 17), t.testo2, 0, 156, 290, CENTRO);
            if (meteo.valido) {
                ui_icona(p, meteo.codice, meteo.giorno, 64, 30, 204);
                ui_testo(p, ui_gradi(meteo.temp), ui_font('L', 44), t.testo, 104, 204);
                ui_testo(p, QString::fromUtf8(meteo_descrizione(meteo.codice)), ui_font('R', 15),
                         t.testo2, 108, 256, 170, SINISTRA);
            }
            ui_testo(p, QString::fromUtf8(conf.citta), ui_font('M', 16), t.accento, 30, 286, 240,
                     SINISTRA);
            ui_testo(p, T("Rete"), ui_font('R', 13), t.testo2, 30, 350);
            ui_testo(p, rete, ui_font('M', 15), t.testo, 30, 368, 240, SINISTRA);
            ui_testo(p, T("Frecce: scegli  ·  Invio: avvia"), ui_font('R', 13), t.testo2, 0, 430,
                     290, CENTRO);
        }
        for (int i = 0; i < N_MODI; i++) {
            Pannello pan(p, t, 310, 10 + i * 157, 480, 146, RAGGIO, i == voce ? &scelta : nullptr);
            ui_immagine(p, T("menu-%1-96").arg(QLatin1String(modi[i].id)), 24, 25);
            ui_testo(p, QString::fromUtf8(modi[i].nome), ui_font('M', 32), t.testo, 140, 30);
            ui_testo(p, QString::fromUtf8(modi[i].descrizione), ui_font('R', 16), t.testo2, 140, 78,
                     320, SINISTRA);
        }
    }

protected:
    void keyPressEvent(QKeyEvent *e) override
    {
        switch (e->key()) {
        case Qt::Key_Up:
        case Qt::Key_Left:
            voce = (voce + N_MODI - 1) % N_MODI;
            update(VOCI);
            break;
        case Qt::Key_Down:
        case Qt::Key_Right:
            voce = (voce + 1) % N_MODI;
            update(VOCI);
            break;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            QCoreApplication::exit(CODICE_MODO + voce);
            break;
        }
    }
};

static QByteArray leggi_file(const char *cartella, const char *nome)
{
    QFile f(QString::fromLocal8Bit(cartella) + QLatin1Char('/') + QLatin1String(nome));
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
}

static int ms_al_minuto()
{
    return (int)(60000 - QDateTime::currentMSecsSinceEpoch() % 60000) + 50;
}

int main(int argc, char **argv)
{
    const char *risorse = nullptr, *font = nullptr, *uscita = nullptr, *cartella = nullptr;
    int voce = 0, o;
    while ((o = getopt(argc, argv, "r:f:o:s:d:T:")) != -1) {
        switch (o) {
        case 'r': risorse = optarg; break;
        case 'f': font = optarg; break;
        case 'o': uscita = optarg; break;
        case 's': voce = atoi(optarg) % N_MODI; break;
        case 'd': cartella = optarg; break;
        case 'T': {
            struct tm tm = {};
            if (strptime(optarg, "%Y-%m-%dT%H:%M", &tm)) {
                tm.tm_isdst = -1;
                ui_finto_adesso(mktime(&tm));
            }
            break;
        }
        default:
            fprintf(stderr, "uso: menu [-r risorse] [-f font]\n");
            return 2;
        }
    }
    if (schermo_prepara(uscita != nullptr) != 0)
        return 1;
    QGuiApplication app(argc, argv);

    Menu m;
    conf_carica(&m.conf, nullptr);
    m.voce = voce;
    ui_inizia(risorse, font);

    if (uscita) {
        /* --- sul PC: dati meteo da una cartella, lo schermo in un file */
        if (cartella)
            meteo_leggi(&m.meteo, leggi_file(cartella, "previsioni.json"),
                        leggi_file(cartella, "aria.json"));
        m.rete = T("Cavo · 192.168.1.50");
        if (!m.salva(uscita)) {
            fprintf(stderr, "menu: non riesco a scrivere %s\n", uscita);
            return 1;
        }
        return 0;
    }

    /* --- sulla scheda */
    schermo_segnali();
    meteo_leggi_cache(&m.meteo, m.conf.latitudine, m.conf.longitudine);
    m.rete = leggi_rete();

    /* la rete ogni 5 s (getifaddrs: pochi microsecondi), l'orologio al
     * cambio di minuto; si ridisegna solo se qualcosa e' cambiato */
    QTimer rete, minuto;
    QObject::connect(&rete, &QTimer::timeout, [&m] {
        const QString r = leggi_rete();
        if (r != m.rete) {
            m.rete = r;
            m.update(QRect(0, 0, 300, UI_A));
        }
    });
    rete.start(5000);
    minuto.setSingleShot(true);
    QObject::connect(&minuto, &QTimer::timeout, [&] {
        m.update();
        minuto.start(ms_al_minuto());
    });
    minuto.start(ms_al_minuto());

    m.showFullScreen();
    return app.exec();
}
