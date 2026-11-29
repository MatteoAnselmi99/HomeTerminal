/*
 * file-server - il file server aperto della stazione, dalla
 * scrivania: accende e spegne la condivisione Samba di /srv/condivisa,
 * senza password, e ne sceglie il nome e se si puo' scrivere.
 *
 * Salva /etc/servizi/fileserver.conf; lo script applica (root,
 * lanciato da applica@fileserver.path) scrive smb.conf, accende o
 * spegne smbd e dice com'e' andata in /run/servizi/fileserver.stato,
 * che qui si guarda con inotify. L'interruttore salva subito; il resto
 * con Salva (o Ctrl+S).
 */
#include <QDir>
#include <sys/statvfs.h>

#include "pannello.h"

#define T(s) QStringLiteral(s)

static const char *const LETTERE = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_";

class FileServer : public Pannello {
public:
    FileServer() : Pannello(T("File server"))
    {
        carica();
        sorveglia(percorso("/run/servizi"));
        messaggio_esito(leggi_esito("fileserver"));
    }

    void disegna(QPainter &p, int w, int h) override
    {
        testata(p, w, T("File server"));
        int y = 58;
        interruttore(p, T("acceso"), QRect(16, y, w / 2, 36),
                     acceso_ ? T("Condivisione accesa") : T("Condivisione spenta"), acceso_, [this](bool v) {
                         acceso_ = v;
                         salva();
                     });

        /* gli indirizzi da usare */
        y += 50;
        const QString ip = indirizzo("eth0"), n = nome_.isEmpty() ? T("condivisa") : nome_;
        riquadro(p, QRect(16, y, w - 32, 70), C_PANNELLO, 8);
        const int mezza = (w - 32) / 2;
        scrivi(p, QRect(30, y + 8, mezza - 20, 20), T("Da Windows (Esplora file, barra dell'indirizzo)"),
               pfont('R', 13), C_GRIGIO);
        scrivi(p, QRect(30, y + 30, mezza - 20, 28), ip.isEmpty() ? T("(eth0 senza indirizzo)") : T("\\\\%1\\%2").arg(ip, n),
               pfont('M', 18), acceso_ ? C_BIANCO : C_SEGNAPOSTO);
        scrivi(p, QRect(30 + mezza, y + 8, mezza - 30, 20), T("Da Mac, Linux, telefoni"), pfont('R', 13), C_GRIGIO);
        scrivi(p, QRect(30 + mezza, y + 30, mezza - 30, 28), ip.isEmpty() ? QString() : T("smb://%1/%2").arg(ip, n),
               pfont('M', 18), acceso_ ? C_BIANCO : C_SEGNAPOSTO);

        /* nome e permessi */
        y += 86;
        scrivi(p, QRect(16, y, 300, 20), T("Nome della condivisione"), pfont('R', 14), C_GRIGIO);
        campo(p, T("nome"), QRect(16, y + 22, 300, 36), &nome_, T("condivisa"), [this] { salva(); }, 24, LETTERE);
        casella(p, T("scrittura"), QRect(340, y + 22, w - 356, 36), T("Chi entra può anche scrivere e cancellare"),
                scrittura_, [this](bool v) { scrittura_ = v; });

        /* la cartella */
        y += 72;
        struct statvfs s;
        QString spazio;
        const QByteArray srv = percorso("/srv").toLocal8Bit();
        if (statvfs(srv.constData(), &s) == 0)
            spazio = T(" · liberi %1 su %2").arg(byte_leggibili((double)s.f_bavail * s.f_frsize),
                                                   byte_leggibili((double)s.f_blocks * s.f_frsize));
        const int elementi = QDir(percorso("/srv/condivisa")).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).size();
        scrivi(p, QRect(16, y, w - 32, 22),
               T("Cartella /srv/condivisa sulla eMMC%1 · %2 elementi").arg(spazio).arg(elementi), pfont('R', 14),
               C_GRIGIO);

        /* le avvertenze */
        y += 30;
        testo_a_capo(p, QRect(16, y, w - 32, h - y - 60),
                     T("Senza password: chiunque sia sulla rete di casa vede i file, e se lo permetti li cambia. "
                       "I file arrivano come utente utente: li trovi anche con File (ranger) in /srv/condivisa. "
                       "Windows 11 di solito rifiuta le cartelle senza password: sul PC va permesso l'accesso "
                       "guest (Criteri di gruppo, «accessi guest non sicuri») e tolta la firma SMB obbligatoria. "
                       "Mac, Linux e telefoni entrano senza fare niente."),
                     pfont('R', 13), C_GRIGIO);

        scrivi(p, QRect(16, h - 48, w - 280, 36), T("Tab: passa · Spazio: scegli · Ctrl+S: salva · Esc: esci"),
               pfont('R', 13), C_GRIGIO);
        pulsante(p, T("salva"), QRect(w - 246, h - 48, 110, 36), T("Salva"), [this] { salva(); },
                 modificata() ? PRIMARIO : NORMALE);
        pulsante(p, T("chiudi"), QRect(w - 126, h - 48, 110, 36), T("Chiudi"),
                 [this] { chiedi_chiusura(modificata()); });
    }

    bool tasto_libero(int k) override
    {
        if (k == T_SALVA) {
            salva();
            return true;
        }
        if (k == T_ESC) {
            chiedi_chiusura(modificata());
            return true;
        }
        return false;
    }

    void cambiato(const QString &file) override
    {
        if (file.endsWith(T("/fileserver.stato")))
            messaggio_esito(leggi_esito("fileserver"));
    }

private:
    void carica()
    {
        acceso_ = conf_.si("acceso");
        nome_ = conf_.val("nome", T("condivisa"));
        scrittura_ = conf_.val("scrittura", T("si")) == QLatin1String("si");
    }

    bool modificata() const
    {
        return acceso_ != conf_.si("acceso") || nome_ != conf_.val("nome", T("condivisa")) ||
               scrittura_ != (conf_.val("scrittura", T("si")) == QLatin1String("si"));
    }

    void salva()
    {
        if (nome_.isEmpty()) {
            messaggio(T("Il nome della condivisione non può essere vuoto"), C_ARANCIO);
            return;
        }
        conf_.imposta_si("acceso", acceso_);
        conf_.imposta("nome", nome_);
        conf_.imposta_si("scrittura", scrittura_);
        const QString e = conf_.salva();
        if (!e.isEmpty())
            messaggio(T("Non riesco a salvare %1: %2").arg(conf_.file(), e), C_ROSSO);
        else
            messaggio(T("Salvato, applico..."), C_GRIGIO);
    }

    Conf conf_{ "fileserver" };
    bool acceso_ = false, scrittura_ = true;
    QString nome_;
};

int main(int argc, char **argv)
{
    return pannello_main(argc, argv, "file-server", [] { return new FileServer; });
}
