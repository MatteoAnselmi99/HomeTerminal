/* meteo: the weather dashboard on /dev/fb0; Esc goes back to the menu,
 * left/right switch theme. */

#include <QDateTime>
#include <QFile>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QTimer>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <unistd.h>

#include "conf.h"
#include "meteo.h"
#include "rete.h"
#include "schermo.h"
#include "temi.h"

#define ESCI_AL_MENU 10

class Meteo : public Schermo {
public:
    conf_t conf;
    int tema = 0;
    meteo_t dati = {};
    Rete *rete = nullptr;

    void disegna(QPainter &p) override
    {
        stato();
        temi[tema].disegna(p, *temi[tema].stile, &dati, &conf);
    }

protected:
    void keyPressEvent(QKeyEvent *e) override
    {
        if (e->key() == Qt::Key_Escape) {
            QCoreApplication::exit(ESCI_AL_MENU);
        } else if (e->key() == Qt::Key_Right || e->key() == Qt::Key_Left) {
            tema = (tema + (e->key() == Qt::Key_Right ? 1 : n_temi - 1)) % n_temi;
            update();
        }
    }

private:
    void stato()
    {
        if (!rete)
            return;
        const QString a = ui_ora(rete->ultimo_ok), z = ui_ora(rete->prossimo);
        if (!rete->ultimo_ok)
            ui_stato_imposta(QStringLiteral("%1 · riprovo alle %2")
                                 .arg(rete->errore ? QStringLiteral("Nessuna connessione")
                                                   : QStringLiteral("In attesa dei dati"), z));
        else if (rete->errore)
            ui_stato_imposta(QStringLiteral("Senza rete · dati delle %1 · riprovo %2").arg(a, z));
        else
            ui_stato_imposta(QStringLiteral("Aggiornato alle %1 · prossimo %2").arg(a, z));
    }
};

static void elenca_temi()
{
    for (int i = 0; i < n_temi; i++)
        printf("%-8s %s\n", temi[i].nome, temi[i].descrizione);
}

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
    const char *configurazione = nullptr, *risorse = nullptr, *font = nullptr;
    const char *tema_arg = nullptr, *uscita = nullptr, *cartella = ".";
    int o;
    while ((o = getopt(argc, argv, "t:c:r:f:lo:d:T:")) != -1) {
        switch (o) {
        case 't': tema_arg = optarg; break;
        case 'c': configurazione = optarg; break;
        case 'r': risorse = optarg; break;
        case 'f': font = optarg; break;
        case 'o': uscita = optarg; break;
        case 'd': cartella = optarg; break;
        case 'T': {
            struct tm tm = {};
            if (strptime(optarg, "%Y-%m-%dT%H:%M", &tm)) {
                tm.tm_isdst = -1;
                ui_finto_adesso(mktime(&tm));
            }
            break;
        }
        case 'l': elenca_temi(); return 0;
        default:
            fprintf(stderr, "uso: meteo [-t tema] [-c conf] [-r risorse] [-f font] [-l]\n");
            return 2;
        }
    }
    if (schermo_prepara(uscita != nullptr) != 0)
        return 1;
    QGuiApplication app(argc, argv);

    Meteo m;
    conf_carica(&m.conf, configurazione);
    const char *nome = tema_arg ? tema_arg : m.conf.tema;
    if (tema_cerca(nome) < 0) {
        fprintf(stderr, "meteo: tema sconosciuto: %s (temi: meteo -l)\n", nome);
        if (tema_arg)
            return 2;
    } else {
        m.tema = tema_cerca(nome);
    }
    ui_inizia(risorse, font);

    if (uscita) {
        meteo_leggi(&m.dati, leggi_file(cartella, "previsioni.json"), leggi_file(cartella, "aria.json"));
        const time_t ora = ui_adesso();
        const QString a = ui_ora(ora), z = ui_ora(ora + (m.dati.valido ? 1800 : 60));
        ui_stato_imposta(m.dati.valido ? QStringLiteral("Aggiornato alle %1 · prossimo %2").arg(a, z)
                                       : QStringLiteral("Nessuna connessione · riprovo alle %1").arg(z));
        if (!m.salva(uscita)) {
            fprintf(stderr, "meteo: non riesco a scrivere %s\n", uscita);
            return 1;
        }
        return 0;
    }

    schermo_segnali();
    Rete rete(m.conf.latitudine, m.conf.longitudine, meteo_cartella_cache(),
              conf_ha(&m.conf, DATO_ARIA) || conf_ha(&m.conf, DATO_POLLINI));
    m.rete = &rete;
    rete.nuovi = [&m](const QByteArray &prev, const QByteArray &aria) {
        meteo_t nuovi;
        if (meteo_leggi(&nuovi, prev, aria) == 0)
            m.dati = nuovi;
    };
    rete.cambiato = [&m] { m.update(); };
    rete.avvia();

    QTimer minuto;
    minuto.setSingleShot(true);
    QObject::connect(&minuto, &QTimer::timeout, [&] {
        m.update();
        minuto.start(ms_al_minuto());
    });
    minuto.start(ms_al_minuto());

    m.showFullScreen();
    return app.exec();
}
