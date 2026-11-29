---
status: draft
last_updated: 2026-11-29
phase: coding
related: [14-servizi-casa/overview.md, 08-rete/context.md, 12-modalita-pc/context.md, 14-servizi-casa/changelog.md]
---


# Contesto — 14-servizi-casa: i server della casa

Ricavato dal manuale (`docs/HomeTerminal-Manuale.pdf`) e completato con le note per Claude in fondo. La fonte che vince resta il codice del layer.

## I server della casa

Recipe `recipes-core/servizi` (finestre, script, demone),
`recipes-pihole/pihole-ftl` e `recipes-pihole/pihole`,
`recipes-connectivity/samba/samba_%.bbappend`. Stato: **provato sul PC**
(finestre con copioni di tasti, script su una radice finta, regole
controllate con `nft -c`, il motore di Pi-hole sotto qemu); non ancora
sulla scheda (prova 19 di [19-verifiche](../19-verifiche/context.md)).

### Lo schema

```
finestra della scrivania (utente, gruppo "servizi")
   │ scrive /etc/servizi/<nome>.conf   (accanto e rinomina, 0664)
   ▼
applica@<nome>.path          systemd guarda il file (PathChanged)
   ▼
applica@<nome>.service       /usr/libexec/servizi/applica <nome>, come root
   │ controlla ogni valore; scrive smb.conf, le regole nft, la configurazione di
   │ Pi-hole, i drop-in di networkd; accende o spegne i servizi (enable/disable)
   ▼
/run/servizi/<nome>.stato    esito=ok|lavoro|errore, messaggio=..., quando=...
   ▲
finestra (inotify): il messaggio in alto a destra
```

- `<nome>` è `fileserver`, `monitor`, `pihole` o `firewall`.
- **All'avvio** ogni `applica@<nome>.service` gira una volta e
  rimette tutto come dicono i file; il firewall **prima della rete**
  (drop-in `50-presto.conf`: `DefaultDependencies=no`,
  `Before=network-pre.target`), così le regole ci sono già quando le
  interfacce si accendono.
- Se il file cambia mentre lo script lavora (salvataggi ravvicinati), lo
  script ricomincia (fino a 5 giri): il `.path` non ripartirebbe finché il
  servizio è in corso.
- Timeout del servizio: 15 minuti (la prima accensione di Pi-hole scarica
  le liste).

### La libreria `pannello`

Le quattro finestre condividono aspetto e comportamento (`pannello.cpp`,
`pannello.h`): Qt6 con solo QtGui, una `QRasterWindow` disegnata con
QPainter, i colori della scrivania. I pezzi interattivi (pulsanti,
caselle, campi, scelte "‹ ›", schede) si **disegnano e si registrano
nello stesso momento**: l'ordine in cui si disegnano è l'ordine di Tab, e
il valore di una casella è quello dell'applicazione (niente stato
doppio). Configurazione, esito (con inotify sulla cartella di `/run`) e il
"copione" per le prove sul PC sono comuni.

**Tasti di tutte e quattro**: Tab e Maiusc+Tab (e le frecce) passano da un
elemento all'altro, Spazio o Invio lo usano, frecce sinistra/destra sulle
scelte "‹ ›", **Ctrl+S** salva, **Esc** esce (con modifiche non salvate
prima avvisa, Esc di nuovo esce). L'elemento con il fuoco ha il bordo e un
colore più chiaro. **L'interruttore** acceso/spento (in alto nel File
server e in Pi-hole, nella scheda Impostazioni del Monitor e Generale del
Firewall) salva subito; il resto con **Salva**.

### Lo script `applica`

`/usr/libexec/servizi/applica <nome>` (sh), il solo pezzo con i
privilegi di root:

- legge una **copia** del file di configurazione e **controlla tutto**:
  numeri negli intervalli, indirizzi IPv4, MAC (`xx:xx:xx:xx:xx:xx`), nomi
  della condivisione (lettere, cifre, `-`, `_`, al massimo 24), porte e
  intervalli di porte, password senza `"` né `\`; un valore sbagliato dà
  `errore` con il motivo e non tocca niente;
- sostituisce un file generato **solo se è diverso** (e allora riavvia il
  servizio);
- legge indirizzo, rete e router dal file di eth0
  (`10-lan.network`), non da `ip addr`: all'avvio il firewall parte
  prima della rete;
- scrive l'esito in `/run/servizi/<nome>.stato` (scritto accanto e
  rinominato);
- **prova sul PC**: con `HOMETERMINAL_RADICE=/tmp/r` lavora sotto quella radice
  e stampa i comandi invece di darli (`PROVA: systemctl ...`).

Una trappola evitata: `echo` di dash interpreta `\c` come "fine
dell'uscita", e i percorsi di Windows (`\\192.168.1.50\condivisa`)
venivano tagliati: per quei messaggi solo `printf '%s'`.

### File server (Samba)

- Una cartella, **`/srv/condivisa`** sulla eMMC (di `utente`, 0775),
  condivisa **senza password**: Samba come ospite (`map to guest = Bad
  User`, `guest ok`, `guest only`), i file arrivano come `utente` (`force
  user`, `force group`; maschere 0664 e 0775), quindi si trovano anche da
  ranger nella modalità PC.
- `smb.conf` generato da `applica`: `workgroup = WORKGROUP`, `server
  string = HomeTerminal (BeagleBone)`, server autonomo, **solo SMB2 e SMB3**
  (`server min protocol = SMB2`), **niente NetBIOS** (`disable netbios`,
  niente nmbd: la scheda non compare da sola in "Rete" di Windows, ci si
  entra con l'indirizzo), porta 445, niente stampanti, log nel journal.
- Dalla finestra (**File server**): acceso/spento, il nome della
  condivisione, se chi entra può scrivere. Mostra gli indirizzi
  (`\\192.168.1.50\condivisa` per Windows, `smb://192.168.1.50/condivisa`
  per Mac, Linux, telefoni) e lo spazio libero.
- Samba (4.23, da meta-networking) è costruito senza stampa (cups), LDAP,
  avahi, Active Directory e iprint; Kerberos MIT resta (senza, Samba
  costruirebbe Heimdal, i cui strumenti in compilazione incrociata non
  partono). `smbd` è spento all'avvio finché la finestra non lo accende.

### Monitor di rete

**I dispositivi: `monitord`** (C, solo syscall):

- ogni N minuti manda una **richiesta ARP** a ogni indirizzo della rete di
  eth0 (o del WiFi) e raccoglie le risposte per 3 secondi, insieme alle
  richieste ARP degli altri; chi risponde è presente (reti più grandi di
  /22: solo la /24 della scheda);
- un dispositivo **mai visto prima** è **nuovo**: una riga nel journal e il
  segno arancio nella finestra finché non si preme "Segna come visti"; la
  prima scansione fa da punto di partenza;
- i nomi dal DNS inverso (il router o resolved), al massimo 16 per giro; i
  produttori dal file di nmap (`/usr/share/nmap/nmap-mac-prefixes`);
- socket `AF_PACKET` (serve `CAP_NET_RAW`), `timerfd`, `signalfd`,
  `inotify`, `poll`; niente thread;
- gira come utente **`monitor`** con la sola `CAP_NET_RAW`,
  `NoNewPrivileges`, `ProtectSystem=strict`, `ProtectHome`, `PrivateTmp`;
- file: `/var/lib/monitor/dispositivi` (uno per riga, separati da
  tab: mac, ip, primo, ultimo, presente, nuovo, nome),
  `/run/monitor/stato`, `/run/monitor/richiesta` (la
  finestra ci scrive "scansiona" o "visti").

**Il traffico**: eth0 e WiFi **adesso** (da `/proc/net/dev`, ogni secondo
con la scheda della finestra aperta), oggi, questo mese e gli ultimi 30
giorni dal database di **vnStat** (`/var/lib/vnstat/vnstat.db`, letto con
SQLite), sempre acceso. Il traffico **per dispositivo** non c'è (scelta
del 2026-10-25): la scheda vede solo il proprio.

**La finestra** (**Monitor**): tre schede, Dispositivi (nome, produttore,
indirizzo, MAC, quando è stato visto, i nuovi in evidenza; "Scansiona
adesso", "Segna come visti"), Traffico, Impostazioni (acceso/spento,
interfaccia eth0 o wlan0, ogni 1, 5, 15 o 60 minuti).

### Pi-hole

- **Pi-hole 6** vero, compilato dai sorgenti: **FTL 6.8** (il motore:
  dnsmasq con il blocco, database, pannello web e API), script **6.5**,
  pannello web **6.6.1**.
- `pihole-ftl_6.8.bb`: da git, CMake; `DEPENDS` nettle, gmp, libidn2,
  libunistring; dbus, readline, conntrack, nftset e TLS spenti (FTL 6.8
  vuole mbedTLS 4, nei layer c'è la 3.6). Due patch a CMake: uno script
  Python al posto di `xxd` per l'impronta aggiunta al binario, niente
  `setcap`/verifica all'installazione; `FTL_SOURCE_ROOT` per non mettere
  il percorso della build nel binario. Lo strip di bitbake toglie comunque
  l'impronta: all'avvio FTL scrive "Binary integrity check not possible",
  che non è un errore.
- `pihole_6.5.bb` (`allarch`): installa come l'installatore ufficiale: il
  repository in `/etc/.pihole` (schemi del database e migrazioni, che
  `gravity.sh` legge da lì), gli script in `/opt/pihole`, `pihole` in
  `/usr/local/bin` (e un link in `/usr/bin`), `pihole-FTL.service` spento
  all'avvio, il pannello in `/var/www/html/admin`, la lista predefinita
  (**StevenBlack**) in `/etc/pihole/adlists.list`, cron (liste ogni
  domenica, log ogni notte) e logrotate. Utente e gruppo `pihole`.
- **Configurazione** (da `applica`, con `pihole-FTL --config`): i DNS a cui
  chiedere (`dns.upstreams`), `dns.listeningMode = BIND` con `dns.interface
  = eth0` (risponde sugli indirizzi di eth0 e su 127.0.0.1;
  **`127.0.0.53` resta di systemd-resolved**, che resta il DNS della
  scheda), **NTP di FTL spento** (l'ora la tiene timesyncd), la password
  del pannello (solo se cambiata: se ne tiene l'impronta). La prima volta
  scarica le liste (`pihole -g`).
- **La finestra** (**Pi-hole**): acceso/spento; blocco sospeso per 5
  minuti, 30 minuti, 1 ora, o "Riattiva"; le statistiche di oggi
  (richieste, bloccate, domini nelle liste, dispositivi), rilette ogni 10
  secondi con la finestra aperta; "Aggiorna le liste"; il DNS a cui
  Pi-hole chiede (Cloudflare 1.1.1.1, Quad9 9.9.9.9, Google 8.8.8.8, il
  router di casa); la password del pannello web (vuota: senza). Parla con
  l'API di Pi-hole (`http://127.0.0.1/api`, con QtNetwork; con la password
  prima `/api/auth`, poi la sessione nell'intestazione `X-FTL-SID`).
- Il **pannello web** di Pi-hole: `http://192.168.1.50/admin`, solo http.
- **Per usarlo in tutta la casa** i dispositivi devono avere la scheda come
  DNS: nel router il DNS 192.168.1.50, oppure il DHCP del firewall, che lo
  annuncia da sé. Chi ha un DNS suo, o usa l'IPv6 del router, lo salta.

### Firewall della rete di casa

**L'idea**: la scheda ha una sola porta Ethernet, quindi fa da **gateway
sulla stessa rete**: i dispositivi mandano il traffico verso internet alla
scheda (192.168.1.50) invece che al router; lei lo filtra e lo passa al
router con il proprio indirizzo (masquerade), così anche le risposte
tornano da lei.

```
 dispositivo ──▶ BeagleBone (192.168.1.50) ──▶ router (192.168.1.1) ──▶ internet
   (gateway e DNS          filtro nftables,           vede solo la scheda
    dati dal DHCP          masquerade
    della scheda)
```

**Le regole**: una tabella nftables sola, `inet hometerminal`, scritta in
`/var/lib/servizi/firewall.nft`, controllata con `nft -c` e
caricata tutta insieme (si cancella e si ricrea in un colpo):

| Catena | Hook | Contenuto |
|---|---|---|
| `ingresso` | input, policy **drop** | `lo`; connessioni stabilite; via le invalide; ICMPv6 (senza, IPv6 non funziona); le risposte DHCP per il WiFi della scheda (udp 68); i **servizi scelti** (SSH 22; file server 445; Pi-hole 53 udp/tcp, 80, 443; ping, limitato a 10 al secondo); con il DHCP acceso, udp 67 su eth0; il resto finisce nel log del kernel (al massimo 6 righe al minuto, prefisso `firewall, ingresso bloccato:`) |
| `inoltro` (solo con il gateway) | forward, policy **drop** | connessioni stabilite; via le invalide; i **dispositivi bloccati** (insieme `bloccati` di indirizzi MAC); le **porte bloccate** (TCP rifiutate con reset, UDP scartate); poi il traffico della rete di casa da eth0 a eth0 |
| `uscita_nat` (solo con il gateway) | postrouting NAT | masquerade verso il router per ciò che viene dalla rete di casa (non dalla scheda) e va fuori dalla rete |

Con il gateway acceso inoltre: `net.ipv4.ip_forward=1`, niente "ICMP
redirect" (`send_redirects=0`, se no il kernel direbbe ai dispositivi di
andare dritti al router, saltando il firewall), e un drop-in di networkd
per eth0 con `IPv4Forwarding=yes` (networkd 259 gestisce l'inoltro per
interfaccia e potrebbe rimetterlo a zero).

**Il DHCP della scheda** (facoltativo, con il gateway): un drop-in
`50-firewall.conf` per eth0 con `DHCPServer=yes`: indirizzi da .100
a .199 (configurabili), la scheda come gateway, come DNS la scheda se
Pi-hole è acceso o il router se no, lease di un'ora. Un drop-in per il
WiFi della scheda (`UseGateway=no`) evita che `wlan0` prenda come gateway
la scheda stessa. Se Pi-hole si accende o si spegne, `applica` riapplica
il firewall (il DNS annunciato cambia).

**La finestra** (**Firewall**), quattro schede:

| Scheda | Cosa si sceglie |
|---|---|
| Generale | acceso/spento; "Gateway della rete di casa"; "La scheda dà gli indirizzi (DHCP)", con l'intervallo; gli avvisi sotto |
| Dispositivi | quali dispositivi restano senza internet, per MAC (dall'elenco del monitor, o scritto a mano); l'elenco si scorre con i pulsanti Su e Giù |
| Porte | porte bloccate verso internet per tutta la casa: DNS esterni (53, così tutti usano Pi-hole o il router), SMTP (25), Telnet (23), SMB (445), RDP (3389), BitTorrent (6881–6889), e altre a mano |
| Scheda | cosa della scheda si raggiunge dalla rete: SSH, file server, Pi-hole, ping (vale anche senza gateway: è la protezione della scheda) |

**Limiti, da sapere prima di accendere gateway e DHCP**:

- con il DHCP della scheda, **quello del router va spento** (due DHCP sulla
  stessa rete si contendono i dispositivi); senza il DHCP della scheda, i
  dispositivi devono avere 192.168.1.50 come gateway dal router (se lo
  permette) o a mano;
- se la scheda si spegne, la casa resta senza internet finché non si
  riaccende il DHCP del router;
- il traffico passa **due volte** dalla porta a 100 Mbit/s: verso internet
  al massimo 80–90 Mbit/s;
- l'**IPv6 del router non passa dalla scheda**: se il router lo dà, i
  dispositivi possono uscire senza firewall e senza Pi-hole;
- i port forwarding del router verso un dispositivo della casa non
  funzionano più per quel dispositivo;
- i telefoni con il MAC casuale lo cambiano per ogni rete: il blocco per
  MAC va rifatto.

### File e cartelle

| Percorso | Modo, proprietario | Cosa |
|---|---|---|
| `/etc/servizi/` | 2775, root:servizi | le configurazioni scritte dalle finestre (`fileserver.conf`, `monitor.conf`, `firewall.conf` 0664; `pihole.conf` 0660 per la password) |
| `/run/servizi/` | 0755, root | gli esiti (`<nome>.stato`) |
| `/run/monitor/` | 0775, monitor:servizi | stato e richieste del monitor |
| `/var/lib/servizi/` | 0700, root | ciò che `applica` genera (`firewall.nft`, l'impronta della password di Pi-hole) |
| `/var/lib/monitor/` | 0755 | l'archivio dei dispositivi |
| `/srv/condivisa/` | 0775, utente | la cartella condivisa |
| `/etc/samba/smb.conf` | generato | da `applica`: le modifiche a mano si perdono |
| `/etc/pihole/` | pihole | configurazione e database di Pi-hole |
| `/etc/systemd/network/10-lan.network.d/50-firewall.conf` | generato | inoltro e DHCP su eth0 |

I valori di partenza (tutto spento, condivisione `condivisa` scrivibile,
monitor su eth0 ogni 5 minuti, Pi-hole verso Cloudflare, firewall con SSH,
file server, Pi-hole e ping ammessi) sono in `files/conf/` della recipe.

## Diagramma: dalla finestra al servizio

```mermaid
sequenceDiagram
    participant F as finestra (utente, gruppo servizi)
    participant C as /etc/servizi/nome.conf
    participant P as applica@nome.path
    participant A as applica nome (root)
    participant SV as smbd, pihole-FTL, monitord, nft
    participant ST as /run/servizi/nome.stato
    F->>C: scrive accanto e rinomina
    C-->>P: PathChanged
    P->>A: avvia applica@nome.service
    A->>A: controlla ogni valore, se no esito errore
    A->>SV: file generati, enable e start, o disable
    A->>ST: esito ok, lavoro o errore, messaggio
    ST-->>F: inotify: il messaggio in alto a destra
```

## Per Claude: aggiungere o cambiare un server

1. La configurazione di partenza in `files/conf/<nome>.conf` (tutto
   spento), installata in `/etc/servizi/` (gruppo `servizi`, 0664).
2. La finestra in `files/src/<nome>.cpp` sulla libreria `pannello`
   (disegno e registrazione dei pezzi insieme, solo tastiera), un
   eseguibile in `CMakeLists.txt` con un nome senza il nome del progetto.
3. In `files/applica`: una funzione `applica_<nome>` che **controlla ogni
   valore** prima di usarlo, scrive i file generati solo se cambiano,
   accende o spegne il servizio (`servizio <unità> acceso|spento`) e
   chiude con `stato ok|errore`; il nome nel `case` finale.
4. In `servizi_1.0.bb`: `SYSTEMD_SERVICE` per `applica@<nome>.service` e
   `.path`, `CONFFILES`, gli `RDEPENDS` di ciò che lo script usa.
5. L'icona in `weston.ini`.
6. La prova: un copione in `files/pc/copioni/` e
   `HOMETERMINAL_RADICE=/tmp/r sh files/applica <nome>`.

Regole: le finestre non usano sudo né programmi esterni; tutto ciò che
vuole root lo fa `applica`. Il DHCP del router lo spegne l'utente. Per i
messaggi con percorsi di Windows `printf '%s'`, non `echo` (dash).
