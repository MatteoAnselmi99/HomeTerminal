/*
 * firewall - la BeagleBone come firewall della rete di casa, dalla
 * scrivania:
 *
 *   Generale      acceso o spento; gateway (il traffico della casa passa
 *                 dalla scheda) e DHCP (la scheda da' gli indirizzi, con
 *                 se' come gateway), con le avvertenze
 *   Dispositivi   quali dispositivi restano senza internet (per MAC,
 *                 dall'elenco del monitor di rete o scritto a mano)
 *   Porte         porte bloccate verso internet (gruppi pronti e altre)
 *   Scheda        cosa della scheda stessa si raggiunge dalla rete
 *
 * Salva /etc/servizi/firewall.conf; lo script applica (root)
 * scrive le regole di nftables, l'inoltro e il DHCP di systemd-networkd,
 * e dice com'e' andata in /run/servizi/firewall.stato.
 */
#include <QFontMetrics>
#include <algorithm>

#include "dispositivi.h"
#include "pannello.h"

#define T(s) QStringLiteral(s)

struct Porta {
    const char *id, *nome, *porte;
};
static const Porta PORTE[] = {
    { "dns", "DNS esterni (53): tutti devono usare Pi-hole o il router", "53" },
    { "smtp", "Posta in uscita non cifrata (SMTP, 25)", "25" },
    { "telnet", "Telnet (23)", "23" },
    { "smb", "Condivisioni Windows verso internet (SMB, 445)", "445" },
    { "rdp", "Desktop remoto (RDP, 3389)", "3389" },
    { "torrent", "BitTorrent (6881-6889)", "6881-6889" },
};
static const int N_PORTE = sizeof(PORTE) / sizeof(PORTE[0]);

struct Servizio {
    const char *id, *nome;
};
static const Servizio SERVIZI[] = {
    { "ssh", "SSH (porta 22)" },
    { "fileserver", "File server (Samba, 445)" },
    { "pihole", "Pi-hole (DNS 53, pannello web 80 e 443)" },
    { "ping", "Ping" },
};
static const int N_SERVIZI = sizeof(SERVIZI) / sizeof(SERVIZI[0]);

static const char *const CIFRE = "0123456789";
static const char *const CIFRE_PORTE = "0123456789- ";
static const char *const ESADECIMALI = "0123456789abcdefABCDEF:";

static bool mac_valido(const QString &m)
{
    if (m.size() != 17)
        return false;
    for (int i = 0; i < 17; i++) {
        const QChar c = m[i];
        if (i % 3 == 2 ? c != QLatin1Char(':') : !QString(QLatin1String("0123456789abcdef")).contains(c))
            return false;
    }
    return true;
}

class Firewall : public Pannello {
public:
    Firewall() : Pannello(T("Firewall"))
    {
        carica();
        disp_ = leggi_dispositivi();
        sorveglia(percorso("/run/servizi"));
        sorveglia(percorso("/var/lib/monitor"));
        messaggio_esito(leggi_esito("firewall"));
    }

    void disegna(QPainter &p, int w, int h) override
    {
        testata(p, w, T("Firewall"));
        static const char *const nomi[] = { "Generale", "Dispositivi", "Porte", "Scheda" };
        for (int i = 0; i < 4; i++)
            scheda(p, T("scheda-%1").arg(i), QRect(16 + i * 140, 52, 130, 36), QString::fromUtf8(nomi[i]),
                   scheda_ == i, [this, i] { scheda_ = i; });
        p.fillRect(16, 88, w - 32, 1, QColor::fromRgb(C_SPENTO));
        if (scheda_ == 0)
            generale(p, w, h);
        else if (scheda_ == 1)
            dispositivi(p, w, h);
        else if (scheda_ == 2)
            porte(p, w, h);
        else
            servizi(p, w, h);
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
        if (file.endsWith(T("/firewall.stato")))
            messaggio_esito(leggi_esito("firewall"));
        else if (file.endsWith(T("/dispositivi")))
            disp_ = leggi_dispositivi();
    }

private:
    /* --- Generale ---------------------------------------------------- */

    void generale(QPainter &p, int w, int h)
    {
        (void)h;
        interruttore(p, T("acceso"), QRect(16, 100, w / 2, 36), acceso_ ? T("Firewall acceso") : T("Firewall spento"),
                     acceso_, [this](bool v) {
                         acceso_ = v;
                         salva();
                     });
        casella(p, T("gateway"), QRect(16, 146, w - 32, 32),
                T("Gateway della rete di casa: i dispositivi escono verso internet passando dalla scheda"), gateway_,
                [this](bool v) { gateway_ = v; }, acceso_);
        casella(p, T("dhcp"), QRect(16, 182, 330, 32), T("La scheda dà gli indirizzi (DHCP)"), dhcp_,
                [this](bool v) { dhcp_ = v; }, acceso_ && gateway_);
        /* "da 192.168.1.[100] a 192.168.1.[199]" */
        QString rete = indirizzo("eth0");
        rete = rete.left(rete.lastIndexOf(QLatin1Char('.')) + 1);
        const QFont &fr = pfont('R', 15);
        const int lr = QFontMetrics(fr).horizontalAdvance(rete);
        int x = 356;
        scrivi(p, QRect(x, 180, 30 + lr, 36), T("da ") + rete, fr, C_GRIGIO);
        x += 30 + lr;
        campo(p, T("da"), QRect(x, 180, 60, 36), &da_, T("100"), {}, 3, CIFRE);
        x += 70;
        scrivi(p, QRect(x, 180, 22 + lr, 36), T("a ") + rete, fr, C_GRIGIO);
        x += 22 + lr;
        campo(p, T("a"), QRect(x, 180, 60, 36), &a_, T("199"), {}, 3, CIFRE);

        QString avviso;
        if (acceso_ && gateway_ && dhcp_)
            avviso = T("Spegni il DHCP del router: due DHCP sulla stessa rete si pestano i piedi. Se la scheda si "
                       "spegne, la casa resta senza internet finché non riaccendi il DHCP del router. ");
        else if (acceso_ && gateway_)
            avviso = T("Senza il DHCP della scheda i dispositivi devono avere 192.168.1.50 come gateway: dal DHCP "
                       "del router, se lo permette, o a mano. ");
        if (acceso_ && gateway_)
            avviso += T("Il traffico passa due volte dalla porta Ethernet della scheda, a 100 Mbit/s: verso "
                        "internet al massimo 80-90 Mbit/s. L'IPv6 del router non passa di qui: se il router lo "
                        "dà, i dispositivi possono uscire senza firewall.");
        if (!acceso_)
            avviso = T("Spento: nessuna regola sulla scheda e niente gateway, la rete di casa va come senza la "
                       "BeagleBone. Acceso, la scheda accetta dalla rete solo i servizi della scheda Scheda e, con "
                       "il gateway, filtra il traffico della casa (Dispositivi, Porte).");
        testo_a_capo(p, QRect(16, 232, w - 32, 150), avviso, pfont('R', 13), acceso_ && gateway_ ? C_ARANCIO : C_GRIGIO);
    }

    /* --- Dispositivi -------------------------------------------------- */

    void dispositivi(QPainter &p, int w, int h)
    {
        scrivi(p, QRect(16, 96, w - 32, 22),
               gateway_ && acceso_ ? T("Spunta i dispositivi da lasciare senza internet (per indirizzo MAC):")
                                   : T("Vale solo con il firewall acceso e il gateway (scheda Generale)."),
               pfont('R', 14), gateway_ && acceso_ ? C_GRIGIO : C_ARANCIO);
        /* l'elenco: i dispositivi del monitor, poi i bloccati che il
         * monitor non conosce */
        QVector<QPair<QString, QString>> voci;          /* mac, descrizione */
        for (const Dispositivo &d : disp_) {
            const QString prod = produttore(d.mac);
            const bool ha_nome = !d.nome.isEmpty() && d.nome != QLatin1String("-");
            QString n = ha_nome ? d.nome : prod.isEmpty() ? T("sconosciuto") : prod;
            voci.append({ d.mac, T("%1 · %2 · %3").arg(n, d.ip, d.mac) });
        }
        for (const QString &m : bloccati_)
            if (std::none_of(voci.begin(), voci.end(), [&m](const QPair<QString, QString> &v) { return v.first == m; }))
                voci.append({ m, T("%1 (non visto dal monitor)").arg(m) });
        const int passo = 30, y0 = 122, righe = std::max(1, (h - 110 - y0) / passo);
        primo_ = std::max(0, std::min(primo_, (int)voci.size() - righe));
        if (voci.isEmpty())
            scrivi(p, QRect(16, y0, w - 32, passo), T("Nessun dispositivo: accendi il Monitor di rete, o scrivi il MAC qui sotto"),
                   pfont('R', 14), C_SEGNAPOSTO);
        for (int i = 0; i < righe && primo_ + i < voci.size(); i++) {
            const QString mac = voci[primo_ + i].first;
            casella(p, T("blocca-") + mac, QRect(16, y0 + i * passo, w - 32, passo), voci[primo_ + i].second,
                    bloccati_.contains(mac), [this, mac](bool v) {
                        if (v)
                            bloccati_.append(mac);
                        else
                            bloccati_.removeAll(mac);
                    });
        }
        if (voci.size() > righe) {
            pulsante(p, T("su"), QRect(w - 116, h - 100, 48, 32), T("Su"), [this] { primo_ = std::max(0, primo_ - 3); });
            pulsante(p, T("giu"), QRect(w - 64, h - 100, 48, 32), T("Giù"), [this] { primo_ += 3; });
        }
        campo(p, T("nuovo-mac"), QRect(16, h - 100, 220, 32), &nuovo_mac_, T("aa:bb:cc:dd:ee:ff"), [this] { aggiungi_mac(); },
              17, ESADECIMALI);
        pulsante(p, T("aggiungi"), QRect(246, h - 100, 100, 32), T("Aggiungi"), [this] { aggiungi_mac(); });
        scrivi(p, QRect(356, h - 100, w - 490, 32), T("I telefoni con il MAC casuale lo cambiano per ogni rete"),
               pfont('R', 12), C_GRIGIO);
    }

    void aggiungi_mac()
    {
        const QString m = nuovo_mac_.toLower();
        if (!mac_valido(m)) {
            messaggio(T("MAC non valido: sei coppie di cifre esadecimali separate da due punti"), C_ARANCIO);
            return;
        }
        if (!bloccati_.contains(m))
            bloccati_.append(m);
        nuovo_mac_.clear();
        messaggio(T("%1 aggiunto: Salva per applicare").arg(m), C_GRIGIO);
    }

    /* --- Porte -------------------------------------------------------- */

    void porte(QPainter &p, int w, int h)
    {
        (void)h;
        scrivi(p, QRect(16, 96, w - 32, 22),
               gateway_ && acceso_ ? T("Porte bloccate per tutta la casa verso internet:")
                                   : T("Vale solo con il firewall acceso e il gateway (scheda Generale)."),
               pfont('R', 14), gateway_ && acceso_ ? C_GRIGIO : C_ARANCIO);
        for (int i = 0; i < N_PORTE; i++)
            casella(p, QString::fromLatin1(PORTE[i].id), QRect(16, 122 + i * 32, w - 32, 30),
                    QString::fromUtf8(PORTE[i].nome), porta_[i], [this, i](bool v) { porta_[i] = v; });
        const int y = 122 + N_PORTE * 32 + 10;
        scrivi(p, QRect(16, y, 260, 36), T("Altre porte (es. 8080 5000-5100)"), pfont('R', 14), C_GRIGIO);
        campo(p, T("altre"), QRect(280, y, w - 296, 36), &altre_, T("nessuna"), {}, 80, CIFRE_PORTE);
    }

    /* --- Scheda --------------------------------------------------------- */

    void servizi(QPainter &p, int w, int h)
    {
        (void)h;
        scrivi(p, QRect(16, 96, w - 32, 22), T("Della scheda stessa, dalla rete si raggiunge solo:"), pfont('R', 14),
               C_GRIGIO);
        for (int i = 0; i < N_SERVIZI; i++)
            casella(p, QString::fromLatin1(SERVIZI[i].id), QRect(16, 122 + i * 34, w - 32, 32),
                    QString::fromUtf8(SERVIZI[i].nome), servizio_[i], [this, i](bool v) { servizio_[i] = v; });
        QString nota = T("Il resto (porte di prova, servizi accesi senza volerlo) resta chiuso, e i tentativi "
                         "finiscono nel journal (journalctl -k | grep firewall). Le risposte a ciò che la scheda "
                         "chiede passano sempre.");
        if (!servizio_[0])
            nota = T("Senza SSH alla scheda si entra solo dal display o dalla seriale. ") + nota;
        testo_a_capo(p, QRect(16, 122 + N_SERVIZI * 34 + 12, w - 32, 90), nota, pfont('R', 13),
                     servizio_[0] ? C_GRIGIO : C_ARANCIO);
    }

    /* --- configurazione ------------------------------------------------- */

    void carica()
    {
        acceso_ = conf_.si("acceso");
        gateway_ = conf_.si("gateway");
        dhcp_ = conf_.si("dhcp");
        da_ = conf_.val("dhcp_da", T("100"));
        a_ = conf_.val("dhcp_a", T("199"));
        bloccati_ = conf_.val("bloccati").split(QLatin1Char(' '), Qt::SkipEmptyParts);
        QStringList altre;
        for (int i = 0; i < N_PORTE; i++)
            porta_[i] = false;
        for (const QString &x : conf_.val("porte").split(QLatin1Char(' '), Qt::SkipEmptyParts)) {
            bool preset = false;
            for (int i = 0; i < N_PORTE; i++)
                if (x == QLatin1String(PORTE[i].porte))
                    porta_[i] = preset = true;
            if (!preset)
                altre << x;
        }
        altre_ = altre.join(QLatin1Char(' '));
        const QStringList s = conf_.val("servizi", T("ssh fileserver pihole ping")).split(QLatin1Char(' '), Qt::SkipEmptyParts);
        for (int i = 0; i < N_SERVIZI; i++)
            servizio_[i] = s.contains(QLatin1String(SERVIZI[i].id));
    }

    QString porte_scelte() const
    {
        QStringList v;
        for (int i = 0; i < N_PORTE; i++)
            if (porta_[i])
                v << QLatin1String(PORTE[i].porte);
        v << altre_.split(QLatin1Char(' '), Qt::SkipEmptyParts);
        return v.join(QLatin1Char(' '));
    }

    QString servizi_scelti() const
    {
        QStringList v;
        for (int i = 0; i < N_SERVIZI; i++)
            if (servizio_[i])
                v << QLatin1String(SERVIZI[i].id);
        return v.join(QLatin1Char(' '));
    }

    bool modificata() const
    {
        return acceso_ != conf_.si("acceso") || gateway_ != conf_.si("gateway") || dhcp_ != conf_.si("dhcp") ||
               da_ != conf_.val("dhcp_da", T("100")) || a_ != conf_.val("dhcp_a", T("199")) ||
               bloccati_.join(QLatin1Char(' ')) != conf_.val("bloccati") || porte_scelte() != conf_.val("porte") ||
               servizi_scelti() != conf_.val("servizi", T("ssh fileserver pihole ping"));
    }

    void salva()
    {
        const int da = da_.toInt(), a = a_.toInt();
        if (da < 2 || a > 254 || da > a) {
            messaggio(T("Indirizzi del DHCP non validi: da 2 a 254, il primo non dopo l'ultimo"), C_ARANCIO);
            scheda_ = 0;
            return;
        }
        conf_.imposta_si("acceso", acceso_);
        conf_.imposta_si("gateway", gateway_);
        conf_.imposta_si("dhcp", dhcp_);
        conf_.imposta("dhcp_da", da_);
        conf_.imposta("dhcp_a", a_);
        conf_.imposta("bloccati", bloccati_.join(QLatin1Char(' ')));
        conf_.imposta("porte", porte_scelte());
        conf_.imposta("servizi", servizi_scelti());
        const QString e = conf_.salva();
        if (!e.isEmpty())
            messaggio(T("Non riesco a salvare %1: %2").arg(conf_.file(), e), C_ROSSO);
        else
            messaggio(T("Salvato, applico..."), C_GRIGIO);
    }

    Conf conf_{ "firewall" };
    bool acceso_ = false, gateway_ = false, dhcp_ = false;
    QString da_, a_, altre_, nuovo_mac_;
    QStringList bloccati_;
    bool porta_[N_PORTE];
    bool servizio_[N_SERVIZI];
    int scheda_ = 0, primo_ = 0;
    QVector<Dispositivo> disp_;
};

int main(int argc, char **argv)
{
    return pannello_main(argc, argv, "firewall", [] { return new Firewall; });
}
