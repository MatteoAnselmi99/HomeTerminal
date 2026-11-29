---
status: draft
last_updated: 2026-11-29
phase: coding
related: [12-modalita-pc/overview.md, 09-modalita-e-menu/context.md, 13-wifi-utente/context.md, 14-servizi-casa/context.md, 12-modalita-pc/changelog.md]
---


# Contesto — 12-modalita-pc: la modalità PC

Ricavato dal manuale (`docs/HomeTerminal-Manuale.pdf`) e completato con le note per Claude in fondo. La fonte che vince resta il codice del layer.

## La modalità PC


### Come parte la scrivania

`pc-grafica.service` (recipe `recipes-graphics/pc-grafica`),
modellato su `weston.service` di weston-init:

| Impostazione | Perché |
|---|---|
| `ExecStart=/usr/bin/weston --modules=systemd-notify.so --renderer=pixman` | disegno in CPU; `Type=notify`: pronto quando Weston lo dice |
| `User=utente`, `PAMName=pc-grafica` | entra **da solo**: il file PAM (copia di `weston-autologin`) crea una sessione di logind (seat0, tty1, tipo wayland) che dà a Weston scheda video, tastiera e `/run/user/<uid>` |
| `Environment=LIBSEAT_BACKEND=logind` | Weston usa logind; il demone seatd è spento |
| `TTYPath=/dev/tty1`, `TTYReset`, `TTYVHangup`, `TTYVTDisallocate` | la console del display |
| `Requires=`/`After=dev-dri-card0.device` | la scheda video con i permessi di udev |
| `Conflicts=` e `After=getty@tty1.service` | niente login di testo insieme; il login di riserva deve essersi fermato del tutto prima (fermandosi manda un SIGHUP alla console) |
| `OnFailure=getty@tty1.service` | se Weston non parte, compare il login di testo |
| `Restart=on-success`, `RestartSec=1` | riparte solo se esce pulito. Con `Restart=always` un Weston che non partiva ripartiva per sempre, e `OnFailure` + `Conflicts` facevano alternare login e nero |
| `PartOf=pc.target` | si ferma con la modalità |

Log: `journalctl -u pc-grafica` (e `journalctl -t weston`).

### Weston, configurato

`/etc/xdg/weston/weston.ini`:

- `[core]`: `shell=desktop` (Weston 15 aggiunge da sé `-shell.so`),
  **`gbm-format=rgb565`** (l'uscita della Rev D non accetta XRGB8888),
  `require-input=false` (la tastiera può arrivare dall'hub dopo),
  `idle-time=0` (lo schermo non si spegne);
- `[shell]`: sfondo il mare del menu (`sfondo-oceano.png`), pannello in
  alto con l'orologio, `locking=false`, **tutte le animazioni spente**;
- `[keyboard]`: `keymap_layout=it`;
- un `[launcher]` nel pannello (senza, Weston ne metterebbe uno suo per
  `weston-terminal`; senza mouse non si usa);
- dodici sezioni **`[desktop-launcher]`**: le icone.

La recipe di Weston (`weston_%.bbappend`) toglie `egl`, `vulkan`,
`wayland`, `xwayland`, `x11`, `screenshare`, `shell-fullscreen`,
`shell-ivi`; fra i client semplici solo `shm`.

### Le patch a Weston

| Patch | Dove | Cosa fa |
|---|---|---|
| `0001-desktop-shell-desktop-icons-on-the-background.patch` | il client `weston-desktop-shell` | disegna le sezioni `[desktop-launcher]` come icone sullo sfondo (64 px con il nome sotto, in colonne dall'alto a sinistra, celle 104×100); le **frecce** scelgono, **Inizio** e **Fine** vanno alla prima e all'ultima, il tasto di apertura lancia il programma come i launcher del pannello, una volta sola anche tenendolo premuto. Tiene in memoria l'immagine del fondo (spostare la scelta ridisegna lo sfondo). Legge le icone **dopo** il collegamento a Weston: prima, l'ambiente conteneva ancora il `WAYLAND_SOCKET` della scrivania e nessun programma lanciato sarebbe partito. Alt+F4 sullo sfondo non chiude più la scrivania |
| `0002-desktop-shell-keyboard-focus-on-the-background-Shift-Esc.patch` | il plugin `desktop-shell.so` | quando nessuna finestra ha la tastiera (all'avvio, chiusa l'ultima finestra, tastiera ricollegata, ritorno da un'altra console) la dà allo **sfondo**, così le frecce arrivano alle icone; se la finestra che l'aveva è ancora lì, la ridà a lei. Aggiunge **Maiusc+Esc**: chiede alla finestra attiva di chiudersi (come la X della barra) |

**Il tasto di apertura.** Le icone si aprono con **Invio**, anche con Ctrl
(Ctrl+Invio). Fino all'immagine del 2026-10-26 serviva Ctrl+Invio; la
patch è stata cambiata la sera stessa ed è nelle immagini dal
2026-11-23.

### Le icone

In colonne di quattro, nell'ordine di `weston.ini`:

| Colonna 1 | Colonna 2 | Colonna 3 |
|---|---|---|
| Terminale | Reti WiFi | Pi-hole |
| File | Meteo | Firewall |
| Editor | File server | Foto |
| Sistema | Monitor | Menu |

| Icona | Apre |
|---|---|
| Terminale | foot con la shell |
| File | ranger, in foot |
| Editor | nvim, in foot |
| Sistema | htop, in foot |
| Reti WiFi | `reti` ([13-wifi-utente](../13-wifi-utente/context.md)) |
| Meteo | `meteo-imposta` ([10-meteo](../10-meteo/context.md)) |
| File server | `file-server` ([14-servizi-casa](../14-servizi-casa/context.md)) |
| Monitor | `monitor` |
| Pi-hole | `custom-pihole` |
| Firewall | `firewall` |
| Foto | `foto` (questa pagina) |
| Menu | `modalita menu` in foot: chiede la password di `utente`, poi torna al menu |

I programmi da terminale li apre `/usr/libexec/pc-grafica/apri`:
`foot --maximized /bin/bash -l -c <programma>`, cioè una shell di login
(lingua, alias come `menu` e `wifi`) con dentro il programma; chiuso il
programma si chiude la finestra. Le icone le disegna
`files/icone/crea-icone` (Pillow, nello stile del menu). Per aggiungerne
una: una sezione in più in `weston.ini` e un PNG da 64 px.

Chiudere: **Esc** chiude le sette finestre grafiche (Reti WiFi, Meteo,
Foto e le quattro dei servizi; con modifiche non salvate prima avvisano). Nei
terminali Esc resta ai programmi (nvim, ranger, htop lo usano): lì si
chiude con **Maiusc+Esc**, che chiude qualunque finestra. Chiusa la
finestra la tastiera torna alle icone, con la scelta dov'era.

### Il terminale: foot

foot 1.28 (recipe `recipes-graphics/foot`, con le sue librerie fcft e
tllist, da codeberg) al posto di weston-terminal: più leggero, colori
veri. `/etc/xdg/foot/foot.ini`: DejaVu Sans Mono a 15 px (circa 88
colonne per 24 righe), `TERM=xterm-256color` (la voce "foot" di terminfo
non è installata), 5000 righe di scrollback, **cursore fisso** (uno che
lampeggia ridisegnerebbe la finestra due volte al secondo), sfondo
`#0b2238`, lo stesso blu della scrivania e delle finestre. La prima volta
il terminale ci mette un po' di più: fontconfig crea la cache dei
caratteri in `~/.cache/fontconfig`.

### Gli strumenti da terminale

`packagegroup-pc` (con `PACKAGE_ARCH = "${TUNE_PKGARCH}"`, non
`allarch`, perché nomina pacchetti `-dev` che vengono rinominati per
architettura), diviso in sotto-pacchetti:

| Sotto-pacchetto | Contenuto |
|---|---|
| `-shell` | bash con completamento, coreutils, findutils, grep, sed, gawk, diffutils, patch, which, file, less, tree, ncdu, tmux, **neovim**, **ranger**, nano, mc, man-db, man-pages, bc, jq, tar, gzip, bzip2, xz, zstd, zip, unzip, rsync, pv, inotify-tools, dialog, figlet, terminfo completo, tzdata, e i pezzi di util-linux (cal, column, hexdump, more, rename, script, setterm, uuidgen, whereis, getopt, flock, logger...) |
| `-processi` | procps (ps, top, free, vmstat, pgrep, watch...), psmisc (killall, pstree, fuser), htop, btop, iotop, lsof, strace, sysstat (iostat, mpstat, pidstat, sar), time, cronie, at, e util-linux (kill, renice, taskset, chrt, ionice, nsenter, unshare, lscpu, dmesg...) |
| `-memoria` | zram, zramctl, swapon/swapoff, mkswap, lsmem, fincore |
| `-permessi` | shadow (useradd, usermod, passwd...), sudo, acl, attr, libcap-bin (getcap, setcap, capsh), lslogins, setpriv, last |
| `-dischi` | e2fsprogs (con resize2fs, tune2fs), dosfstools, parted, lsblk, findmnt, blkid, fdisk, sfdisk, cfdisk, wipefs, losetup, mountpoint, fstrim, partx, eject, lsusb |
| `-rete` | iproute2 (ip, ss, bridge), iputils (ping, tracepath, arping), net-tools, ethtool, dig, host, nslookup, traceroute, mtr, tcpdump, nftables, curl, wget, netcat-openbsd, socat, iperf3, openssh-sftp-server, iftop, bmon, vnstat, nmap e ncat, wireguard-tools, mosquitto-clients |
| `-internet` | links (browser testuale), irssi, weechat (IRC) |
| `-sviluppo` | gcc, g++, binutils, make, autoconf, automake, libtool, pkgconfig, gettext, header e librerie di glibc, libgcc, libstdc++, libatomic, gdb, valgrind, cmake, git |
| `-librerie` | header e librerie: zlib, bzip2, xz, zstd, openssl, curl, ncurses, readline, sqlite3 (anche la CLI), json-c, cJSON, libyaml, libxml2, expat, pcre2, libffi, gmp, libevent, libuv, libusb1, libgpiod (con gpioinfo, gpioset...), i2c-tools, libcap, libuuid, libsystemd, alsa-lib, LVGL con libdrm e libevdev |
| `-python` | Python 3.14 con la libreria standard completa, pip, requests, python3-dev (per compilare estensioni con pip) |
| `-elettronica` | picocom, tio (terminali seriali), evtest |
| `-collaudo` | stress-ng, memtester, smartmontools (il demone smartd spento) |

Fuori dal packagegroup: tutti i moduli del kernel, le pagine man di ogni
pacchetto, opkg, le traduzioni italiane. util-linux è elencato
**programma per programma** perché il pacchetto `util-linux` li
"raccomanda" soltanto.

### neovim e ranger: recipe scritte da zero

**neovim 0.12.6** (`recipes-support/neovim`) non esiste in nessun layer
upstream. È la recipe più complessa del layer:

- **PUC Lua 5.1 invece di LuaJIT**: LuaJIT per un bersaglio a 32 bit va
  costruito con un compilatore host a 32 bit, e sul PC manca la multilib.
  Si perdono la velocità del JIT e i plugin che usano `ffi` o `jit`.
- Lua 5.1.5, lpeg, luv, lua-compat-5.3 e i parser **tree-sitter** (c,
  lua, vim, vimdoc, query, markdown) sono compilati **dentro** la recipe,
  come fa upstream, alle versioni di `cmake.deps/deps.txt`. Senza i
  parser `:help` e i file Lua e markdown si aprono con un errore.
- **Due metà**: durante la build neovim esegue codice suo (generatori Lua,
  il modulo `nlua0`, `nvim` per i tag dell'help), che compilato per ARM
  non girerebbe sul PC. Li fornisce `neovim-native`, la stessa recipe per
  l'host; la build ARM li passa a CMake con le variabili per il
  cross-compile (`LUA_PRG`, `NLUA0_HOST_PRG`, `NVIM_HOST_PRG`...).
- Per la scheda `COMPILE_LUA=OFF`: il bytecode di Lua prodotto sull'host a
  64 bit non vale su ARM a 32 bit.
- Recipe di supporto: `tree-sitter` 0.26.13 (solo la libreria C) e
  `unibilium` 2.1.2 (libreria statica).

**ranger 1.9.4** (`recipes-extended/ranger`): il suo `setup.py` importa
`distutils`, che non esiste da Python 3.12; la recipe copia a mano ciò che
installerebbe, corregge lo shebang (via anche un `-O` che faceva
ricompilare tutto a ogni avvio) e **precompila il bytecode** con
`--invalidation-mode checked-hash` (validato sul contenuto, non sulla data
che il rootfs riscrive): senza, al primo avvio Python compilerebbe 80
moduli, impiegando secondi. ranger usa nvim come editor, `file` per i tipi,
`less` come pager, `scope.sh` per le anteprime.

### Le foto: `foto`

Recipe `recipes-graphics/foto/foto_1.0.bb` (dal 2026-11-23), icona
**Foto** della scrivania.

- **Il programma** `/usr/bin/foto`: Qt6 con solo QtGui, una
  `QRasterWindow` client Wayland a tutto schermo disegnata con QPainter,
  come le altre finestre; SIGINT e SIGTERM da un `signalfd`. Mostra i
  file di `/usr/share/foto/` in ordine di nome, uno alla volta, centrati
  su fondo nero e senza ingrandirli, con il numero in basso a destra. In
  memoria solo la foto che si guarda; fermo, non usa CPU (nessun timer).
- **Le foto** sono già pronte per il display: le prepara sul PC
  `files/crea-foto` (Pillow) dalla cartella `foto/` della radice del
  progetto (gli originali non si toccano; `foto/` resta fuori da git) in
  `files/immagini/foto-NN.png`: raddrizzate
  secondo l'EXIF, ridotte per stare in 800×480 **tenendo conto dei pixel
  non quadrati** del Raystar (una foto con le proporzioni A va larga
  A × 0,179/0,193 volte l'altezza in pixel), ai colori esatti di RGB565
  con il retino ordinato di `crea-risorse` (Weston tronca a 16 bit e il
  retino arriva intatto). PNG e non JPEG, che rovinerebbe il retino. Nel
  repository ci sono cinque **immagini d'esempio** (gli sfondi generati
  del meteo, circa 800 KB in tutto): le foto personali non vanno nei
  commit di un repository pubblico.
- **Opzioni**: `-d cartella` (un'altra cartella); per le prove
  `-o file.png -n numero` disegna la foto numero n in un PNG, con la
  piattaforma "offscreen".

## Per Claude: dove mettere le mani

| Cosa | Dove |
|---|---|
| un'icona | una sezione `[desktop-launcher]` in `recipes-graphics/pc-grafica/files/weston.ini` e un PNG da 64 px (da `files/icone/crea-icone`) |
| un programma da terminale per un'icona | `files/apri` |
| il servizio di Weston, la sessione | `files/pc-grafica.service`, `files/pc-grafica.pam` |
| il terminale | `files/foot.ini`; recipe `recipes-graphics/foot/` |
| icone e tastiera sullo sfondo, Maiusc+Esc | patch 0001 (client `weston-desktop-shell`) e 0002 (plugin della shell) in `recipes-graphics/wayland/files/` |
| gli strumenti | `recipes-core/packagegroups/packagegroup-pc.bb` |
| profilo, alias | `recipes-core/pc-config/files/pc.sh` |
| la prova | `recipes-graphics/wayland/files/pc/prova-scrivania` (dopo `bitbake weston` e `hometerminal-image`) |
| le foto | metterle in `foto/` del progetto, lanciare `recipes-graphics/foto/files/crea-foto`, poi la build; il visore è `recipes-graphics/foto/files/src/foto.cpp` |

Le patch a Weston si provano con `prova-scrivania` prima della scheda:
ha trovato due bug che sulla scheda non si sarebbero capiti.
