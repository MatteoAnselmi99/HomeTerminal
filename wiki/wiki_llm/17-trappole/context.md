---
status: draft
last_updated: 2026-11-29
phase: coding
related: [17-trappole/overview.md, 02-build-e-layer/context.md, 04-boot/context.md, 07-init-systemd/context.md, 17-trappole/changelog.md]
---


# Contesto — 17-trappole: le trappole

L'elenco completo delle trappole del progetto, con i nomi attuali. Il manuale ne riprende le principali (cap. 7.9).

## Tutte le trappole

Errori già fatti, o evitati per poco, con il motivo e il rimedio. Molti
dal 2026-11-29 non stanno più nei commenti del codice (al massimo 3 per
file, brevi e in inglese): il dettaglio è qui.

### Yocto e immagine

1. **`NO_RECOMMENDATIONS = "1"` butta via tutti gli RRECOMMENDS.**
   Molti pacchetti "ombrello" portano i loro pezzi solo per
   raccomandazione: **util-linux** (ogni programma è un pacchetto,
   `util-linux-lsblk`...), i moduli del kernel (`MACHINE_EXTRA_RRECOMMENDS`:
   prima l'immagine non ne aveva nessuno), il firmware, `systemd-networkd`
   (RRECOMMENDS di systemd), i plugin PAM, `kernel-module-zram` di zram.
   Ciò che serve va **nominato**, e la mancanza non dà errori: si scopre
   sulla scheda. Ogni recipe del layer dichiara negli RDEPENDS ciò che
   usa.

2. **Nomi di pacchetto diversi da quelli della recipe.** `libsqlite3-dev`
   (non `sqlite3-dev`), `libcap-bin` per getcap/setcap (`libcap` è solo
   la libreria), `libgpiod-tools` (non `-cli`), `mosquitto-clients`,
   `terminus-font-consolefonts`, `wireless-regdb-static`,
   `wpa-supplicant-cli`. `bitbake -n hometerminal-image` scopre i nomi
   sbagliati in pochi secondi ("Nothing RPROVIDES").

3. **Packagegroup che nominano pacchetti -dev: non allarch.**
   debian.bbclass rinomina i -dev per architettura (`zlib-dev` →
   `libz-dev`); un packagegroup allarch (il default) che li nomina rompe
   le firme dei task. `PACKAGE_ARCH = "${TUNE_PKGARCH}"`. E i pacchetti
   della macchina (come `kernel-modules`) vanno nell'immagine, non in un
   packagegroup per architettura.

4. **Niente archivi `github.com/.../archive/...` in SRC_URI.** Il QA di
   openembedded-core li rifiuta (`src-uri-bad`): GitHub li rigenera e lo
   sha256 può cambiare. Si usa `git://github.com/...;protocol=https;nobranch=1;tag=<tag>`
   con SRCREV al commit del tag (`git ls-remote <url> "refs/tags/<tag>^{}"`);
   `tag=` fa controllare a bitbake che coincidano. Gli URL `.../raw/...`
   di GitHub non sono toccati dal controllo.

5. **Due `:prepend` dello stesso task non girano nell'ordine scritto.**
   In neovim, `do_configure:prepend` e `do_configure:prepend:class-target`
   sono stati eseguiti in ordine inverso: il `rm -rf` del primo cancellava
   i parser compilati dal secondo ("cannot stat .../parser/*.so"). Un solo
   prepend con la condizione dentro.

6. **Servizi abilitati che arrivano per dipendenza.** links è linkato a
   libgpm, e il pacchetto `gpm` contiene anche `gpm.service`, abilitato,
   che a ogni avvio fallirebbe (manca `/dev/input/mice`: il kernel non ha
   `CONFIG_INPUT_MOUSEDEV`). Spento con `gpm_%.bbappend`. Dopo aver
   aggiunto pacchetti, guardare
   `build/tmp/work/.../hometerminal-image/1.0/rootfs/etc/systemd/system/*.wants/`.

7. **Servizi per dispositivi USB: legarli al device, non al boot.** Lo
   schema di un WiFi saldato (`SYSTEMD_SERVICE = "wpa_supplicant@wlan0.service"`,
   `SYSTEMD_AUTO_ENABLE = "enable"`) va bene per un WiFi saldato sulla
   scheda. Con una chiavetta lo abilita per `multi-user.target`: senza
   chiavetta il boot aspetta 90 s il device `wlan0` (il servizio ha
   `Requires=` su di lui), e una chiavetta inserita dopo non viene mai
   usata. Il link va in
   `/etc/systemd/system/sys-subsystem-net-devices-wlan0.device.wants/`.
   Il `preset-all` dell'immagine gira in `enable-only`: non lo toglie.

8. **`systemd-networkd-wait-online` aspetta tutte le interfacce.** Con
   due interfacce `RequiredForOnline`, se una manca (cavo staccato o
   chiavetta assente) il boot resta fermo 2 minuti prima di
   `network-online.target`. Rimedio: `--any`.

9. **Senza `DNS=` non si risolve niente.** `/etc/resolv.conf` punta al
   file "non stub" di systemd-resolved, che elenca solo i server
   dichiarati, non quelli di riserva compilati in systemd. L'immagine
   originale non ne dichiarava nessuno.

10. **`findmnt -o MAJ:MIN` allinea con spazi in coda** (`"259:2  "`): in
    uno script vanno tolti (`tr -d ' '`), altrimenti il percorso in
    `/sys/dev/block/` non esiste. E come sorgente di `/` findmnt può dire
    `/dev/root`, che non è un device vero: meglio passare da MAJ:MIN.

11. **Immagine `.wic` su memoria più grande: la GPT di riserva sta nel
    posto sbagliato.** È alla fine dei 1,5 GB del `.wic`, non alla fine
    della memoria; finché non la si sposta lo spazio dopo non è usabile.
    parted chiede "Fix/Ignore?" (rispondere Fix), sfdisk ha
    `--relocate gpt-bak-std`. Su una partizione montata parted chiede
    anche "is being used... Yes/No?" (Yes: si allarga solo la fine).

### Kernel, boot, device tree

12. **Revisione della scheda e device tree.** La Rev D ha il chip HDMI
    ITE IT66122 (0x4c) al posto del TDA19988 (0x70). Con
    `am335x-boneblack.dtb` su una Rev D: `tda998x 0-0070: failed to read
    version: -121` a ogni boot e niente HDMI. Quell'errore aveva fatto
    spegnere tutta la grafica del kernel (`no-graphics.cfg`): il problema
    era il device tree. `HOMETERMINAL_DTB_NAME` sceglie quello giusto.

13. **Mai un file chiamato `defconfig`** in `recipes-kernel/linux/files/`:
    `ti-kernel.inc` dichiara `KERNEL_DEFCONFIG ?= "file://defconfig"`, il
    file verrebbe trovato per primo e oscurerebbe `bb.org_defconfig`; il
    kernel partirebbe da allnoconfig e all'avvio darebbe `data abort` con
    il pc sull'header dello zImage. I fragment `.cfg` sono sicuri.

14. **Chiave di firma del FIT**: se cambia vanno ricostruiti **sia**
    U-Boot (che contiene la pubblica) **sia** `custom.itb`. Dal
    2026-10-24 lo fa bitbake da solo: il `.crt` è nei `file-checksums`
    di tutte e due le recipe (senza, nell'hash entrava solo il percorso
    e sstate avrebbe ridato i file con la chiave vecchia).

15. **Script di U-Boot**: niente apostrofi dentro le stringhe fra
    virgolette e niente caratteri non-ASCII (parser hush vecchio:
    "syntax error", "data abort", reset). Controllare `load` prima di
    `source`. `fit_addr_r` va creato e deve essere `kernel_addr_r`
    (0x82000000), non `scriptaddr`. Dettagli in
    [04-boot](../04-boot/context.md).

16. **L'ambiente di U-Boot non viene mai salvato**: "using default
    environment" all'avvio è atteso. Per lo stesso motivo il selettore di
    modalità non potrà passare da `setenv`/`saveenv`.

17bis. **psplash e getty si contendono tty1.** psplash disegna sul "primo
    terminale virtuale libero" (`VT_OPENQRY`), e il kernel considera
    libero un terminale che nessuno ha aperto: a inizio boot è tty1.
    Quando poi parte `getty@tty1` (`TTYReset=yes`) rimette tty1 in modo
    testo e il login compare sopra l'immagine. In più
    `psplash-systemd` chiude la schermata appena il boot è finito, anche
    se è comparsa da un attimo. Rimedio (`splash`): tenere tty1
    aperto mentre psplash parte, e ordinare getty@tty1 dopo la
    schermata.

17ter. **HDMI della Rev D: "purple line".** Colonna colorata a sinistra
    e riga in basso con l'IT66122. tilcdc usa una configurazione
    generica per i bridge che non sono il TDA998x (senza clock
    invertito), e il DE dell'AM335x non è allineato ai dati. Rimedio:
    le patch 0001–0003 del kernel. Nelle patch del forum l'inizio
    verticale di DE usa il *front porch*: funzionava solo con la
    temporizzazione su cui era stato tarato; la guida ITE conta dal
    fronte del sync (sync + *back porch*). Con il Raystar (verticale
    13/3/29) la formula del forum avrebbe sbagliato di 16 righe; quella
    corretta funziona (provato il 2026-10-11). In dmesg il backtrace di
    `tilcdc_fini` a ~2 s e `video NOT stable` non sono difetti: vedi
    [05-kernel](../05-kernel/context.md).

17quater. **Utenti: `allow-root-login` e `empty-root-password`.**
    `allow-root-login` in `EXTRA_IMAGE_FEATURES` non si limita a
    permettere root: toglie il `-w` da `DROPBEAR_EXTRA_ARGS` (in
    `rootfs-postcommands`), annullando il bbappend di dropbear. E con
    `empty-root-password` openembedded-core scrive in `/etc/issue`
    "Type 'root' to login... (no password will be asked)", che compare
    anche sul display: tolto con `ROOTFS_POSTPROCESS_COMMAND:remove`.
    Nell'hash della password in `USERADD_PARAM` ogni `$` va scritto
    `\$`, e senza hash useradd crea un utente senza password.

17sexies. **Grafica: niente GPU, e 16 bit.** L'SGX530 ha un driver TI
    solo per il kernel di TI: con linux-bb.org si disegna con la CPU.
    SDL2/SDL3 (e pygame, raylib) sul display senza desktop disegnano
    solo via EGL/OpenGL, quindi qui non vanno senza un OpenGL emulato.
    LVGL di meta-oe è configurata a 32 bit: sulla BBB l'uscita verso
    l'HDMI ha 16 linee, e con i formati a 32 bit tilcdc passa al modo a
    24 bit; va messa a 16 (RGB565, che la Rev D con wiring "straight"
    accetta).

17quinquies. **`wpa_cli select_network` spegne le altre reti.** Le
    marca `disabled` in memoria: se dopo si fa `save_config` senza
    `enable_network all`, nel file finiscono tutte `disabled=1` e al
    riavvio la chiavetta non si collega più a nessuna. `~/wifi` le
    riaccende prima di salvare e quando una prova fallisce. E
    `wpa_passphrase` scrive "# reading passphrase from stdin" su stderr
    e ripete la password in chiaro nella riga `#psk=`: si tiene solo
    `psk=`.

17septies. **LVGL e immagini fatte sul PC.**
    `lv_color_hex()` è una funzione: nei colori costanti
    (inizializzatori statici) serve `LV_COLOR_MAKE`. Gli header DRM di
    LVGL includono `drm.h`: chi li usa ha bisogno anche di `libdrm` in
    `pkg-config`. In Pillow `Image.radial_gradient` vale 181 sul bordo
    del cerchio, non 255; `paste` con maschera su una tela trasparente
    mescola il colore col nero (aloni grigi); le riduzioni di immagini
    con trasparenza vanno fatte in alfa premoltiplicata (`RGBa`).

17octies. **Display condiviso fra programmi grafici e console.**
    Togliere `getty@tty1` dai `.wants` con un `rm` in
    `ROOTFS_POSTPROCESS_COMMAND` non funziona: il `preset-all`
    dell'immagine (`systemd_handle_machine_id`) gira dopo e lo rimette;
    serve un preset che lo disabiliti (vince la prima regola). E non
    basta nemmeno così: logind avvia da solo
    `autovt@tty1` sulla console attiva quando la trova libera
    (`NAutoVTs`, default 6): serve `NAutoVTs=0`. E un programma che
    disegna con DRM su tty1 lascia alla console la tastiera: i tasti del
    menu arriverebbero anche a una shell rimasta su tty1 (Su + Invio
    rieseguirebbe l'ultimo comando). Rimedio: `KDSKBMODE K_OFF` e
    `KD_GRAPHICS` (`vt.c`), possibili senza root perché il servizio dà
    la console come terminale di controllo (`StandardInput=tty`), e
    `pkill -t tty1` quando il login si ferma. Per cambiare modalità i
    programmi non chiamano systemctl (servirebbe root): escono con un
    codice e `ExecStopPost=+` decide.

17novies. **Prove sul PC dentro `files/`.** Tutto ciò che sta in
    `files/src` entra nei sorgenti della recipe (`file://src/`). Un
    binario o un `.o` compilato per il PC e lasciato lì arriva in `${S}`:
    se ha il nome di un programma del Makefile e una data più recente
    dei sorgenti, `make` non lo ricompila e nell'immagine finisce un
    eseguibile x86. Le prove sul PC scrivono in `build/` (`make pc` di
    giochi in `build/giochi-pc`, `prova-sul-pc` del meteo
    in `build/meteo-pc`).

17decies. **Programmi del display partiti prima di udev.** Il
    2026-10-13, alla prima prova del menu sulla scheda, sullo schermo è
    rimasta l'immagine di psplash. `menu` era vivo, ma in
    `/sys/kernel/debug/dri/0/clients` non c'era nessuno: era partito a
    ~17 s, con udev ancora occupato (moduli, firmware della chiavetta
    fino a ~46 s), quando `/dev/dri/card0` era ancora `root:root 0600`.
    LVGL non dice niente se non apre la scheda (`LV_USE_LOG` spento) e
    con `DEFERRED_TAKEOVER` la console non ridisegna, quindi resta
    l'ultima immagine. `systemctl restart` funzionava. Rimedio: unità
    `dev-dri-card0.device` (regola udev) aspettata dai servizi, e
    `access()` all'avvio dei programmi. Lo stesso problema c'era per le
    tastiere: la scoperta di LVGL apriva `/dev/input/eventN` solo alla
    creazione, prima dei permessi di udev (patch 0001 di lvgl, riprova
    su `IN_ATTRIB`). `giochi` non ne soffre: riprova ogni 2 s.

17undecies. **`BindsTo=` lega in un verso solo.** Un target con
    `BindsTo=servizio` si ferma quando il servizio muore, ma fermare il
    target **non** ferma il servizio. Con i `Conflicts=` fra i target,
    `modalita giochi` (da SSH) fermava `menu.target` e lasciava
    acceso `menu`, ancora padrone della scheda video (DRM
    master): il gioco non poteva impostare lo schermo ed usciva, e il
    meteo restava fermo in `poll()` per un difetto di LVGL (patch 0002).
    Dal menu con Invio funzionava, perché lì il menu esce da sé.
    Rimedio: `PartOf=` del target in ogni servizio, e un `After=` fra i
    servizi per fermare il vecchio prima di avviare il nuovo.

17duodecies. **Il logo del kernel: quattro modi di non vederlo.** (Dal
    2026-10-25 il logo non c'è più, su richiesta dell'utente; resta per
    chi lo rimettesse.)
    (1) Con `CONFIG_LOGO` acceso, `bb.org_defconfig` porta anche
    `CONFIG_LOGO_BEAGLE_CLUT224`, e `logo.c` lo sceglie **dopo** quello
    Linux: vince il cane di BeagleBoard. Va spento. (2) I logo stanno
    nella memoria di init: se fb0 nasce dopo `late_initcall_sync`
    (probe rinviato troppo a lungo) il logo non c'è più, e con il driver
    video a modulo fbcon non lo disegna mai. Qui succedeva per un'altra
    via: tilcdc non trovava il connettore collegato ("Cannot find any
    crtc or sizes") e fb0 nasceva solo all'hotplug del bridge, 50 ms dopo
    "Freeing unused kernel image" (con `quiet` il boot è più rapido e la
    gara si perde). Rimedio: `video=HDMI-A-1:e` nei bootargs. (3) Con
    `DEFERRED_TAKEOVER` fbcon prende lo schermo, e disegna il logo, solo
    alla prima scrittura su un terminale. (4) Un logo più alto dello
    schermo viene scartato in silenzio; il convertitore (`pnmtologo`)
    vuole un PPM **di testo** (P3) con al massimo 224 colori: allora
    800×464 a 224 colori con retinatura.

17terdecies. **Bitbake decomprime da sé i `.gz` di SRC_URI.**
    `file://hometerminal_splash.rgb565.gz` arriverebbe in UNPACKDIR come
    `hometerminal_splash.rgb565`: per U-Boot, che lo include compresso, serve
    `;unpack=0`.

17quattuordecies. **Lo splash di U-Boot c'è solo con il nostro
    U-Boot.** Senza il pulsante S2, se la eMMC ha un suo `MLO`, parte il
    U-Boot della eMMC (dal 2026-10-25 sulla scheda c'è il nostro, scritto
    da `hometerminal-flasher`): niente splash e niente controllo della firma, anche
    se usasse il nostro `boot.scr` (vedi [04-boot](../04-boot/context.md)).
    E il framebuffer di U-Boot va tolto a Linux (`/memreserve/` in
    `ft_board_setup`): l'LCDC continua a leggerlo finché tilcdc non lo
    riprogramma, e senza riserva il kernel ci metterebbe le sue pagine
    (immagine rovinata sul display). Nel codice della scheda,
    `board.h` di am335x va incluso dopo `../common/board_detect.h`.

17quindecies. **`uboot-sign` e `u-boot.img` FIT: firma mai
    controllata.** Il FIT era firmato (`dumpimage -l`: `required`), il
    boot andava, ma sulla scheda `bootm` scriveva solo `Verifying Hash
    Integrity ... OK`, senza `rsa2048:hometerminal-fit-key`: U-Boot controllava
    gli hash e avrebbe avviato anche un FIT non firmato. Con
    `CONFIG_SPL_LOAD_FIT` `u-boot.img` porta un device tree per scheda
    (`CONFIG_OF_LIST`, 11) e `MLO` passa a U-Boot quello scelto da
    `board_fit_config_name_match()`; `uboot-sign` mette la chiave solo
    in `u-boot.dtb` e il `make EXT_DTB=...` con cui rifà `u-boot.img`
    non cambia niente (la regola prende i dtb da `arch/arm/dts/`). Senza
    chiave nel device tree U-Boot non ha niente da pretendere, e non
    dice nulla. Rimedio: la chiave come `.dtsi` incluso in ogni device
    tree (`CONFIG_DEVICE_TREE_INCLUDES`, [04-boot](../04-boot/context.md)).
    Da controllare sul file costruito, non sulla configurazione: i
    device tree dentro `u-boot.img` devono avere
    `/signature/key-hometerminal-fit-key` con `required = "conf"`, e
    `fit_check_sign` deve rifiutare un FIT senza firma.

17sedecies. **Un'immagine 5:3 sul Raystar.** Il pannello è 16:9 con
    800×480 pixel non quadrati: un'immagine va prima ritagliata a 16:9 e
    poi stretta a 800×480, se no a schermo appare allargata del 7% (oggi
    vale per le foto di `crea-foto`). Le scritte si stringono dello
    stesso rapporto (`crea-splash`, `crea-splash-uboot`). E in RGB565 un
    cielo sfumato fa le bande: retino ordinato prima di ridurre i bit
    (con la vecchia foto di U-Boot costava in gzip 470 KB invece di 300;
    lo splash nero di oggi ne pesa 7).

17septdecies. **`quiet` nasconde le tracce dello stack.** Con
    `quiet` la console mostra solo i messaggi fino a "errore": un
    `WARN_ON` (traccia "cut here", livello avviso) sparisce, e resta
    solo l'errore che lo segue. Così "Disabling all crtc's during unload
    failed with -12" sembrava un errore isolato, mentre sotto c'era un
    `WARN_ON` e il kernel "tainted" (`cat /proc/sys/kernel/tainted`).
    Per vederle: `dmesg`, o `setenv optargs loglevel=8; boot` da U-Boot.

17octodecies. **ti-sysc: `-EBUSY` e `-ENXIO` non sono la stessa cosa.**
    `sysc_check_active_timer()` rifiuta i timer del timer di sistema con
    `-EBUSY` ("probe ... failed with error -16" a ogni avvio). Cambiarlo
    in `-ENXIO` per zittirlo sembra innocuo, ma `sysc_probe()` con
    `-ENXIO` segna il modulo "reserved" e va avanti a popolare i figli:
    un comportamento diverso, su timer già in uso. Lasciato com'è.

17novodecies. **`console=${console}` di U-Boot è `ttyO0`.** Il nome
    del vecchio driver omap-serial: il kernel 6.12 (8250_omap) lo cambia
    in `ttyS0` con un avviso a ogni avvio. In `boot.cmd` si scrive
    `console=ttyS0,115200n8`.

### neovim, ranger, Python

17. **LuaJIT non si costruisce per ARM a 32 bit su questo PC**: vuole
    `gcc -m32` e manca la multilib. Riguarda neovim (che usa PUC Lua 5.1)
    e **sysbench** (escluso). Rimedio se servisse: `sudo apt install
    gcc-multilib`.

18. **neovim si cross-compila in due metà**: `neovim-native` fornisce
    interprete Lua, `nlua0` e `nvim` per l'host (generatori e helptags).
    Aggiornando neovim vanno riallineati versioni, SRCREV e sha256 delle
    dipendenze a `cmake.deps/deps.txt`, e tree-sitter alla versione
    dichiarata.

19. **CMake nella build native non vede la glibc dell'host.** Il
    toolchain file di cmake.bbclass confina le ricerche al sysroot native
    (`CMAKE_FIND_ROOT_PATH_MODE_* ONLY`): `FindIconv` non trova `iconv.h`,
    `FindLua` non trova `libm`. Si passano a mano.

20. **`-DVAR=valore` su una variabile di `find_library` diventa un
    percorso.** Senza tipo, CMake la tratta come FILEPATH e la rende
    assoluta rispetto alla cartella di build (`<build>/-lm`), e ninja
    cerca quel file. Serve `-DLUA_MATH_LIBRARY:STRING=-lm`.

21. **Bytecode di PUC Lua non portabile**: quello prodotto sull'host
    (x86_64, size_t a 64 bit) non vale su ARM 32 bit. Per neovim della
    scheda `COMPILE_LUA=OFF`.

22. **`.desktop` con `MimeType` → QA `mime-xdg`.** Su un'immagine senza
    desktop si toglie il file invece di ereditare `mime-xdg`.

23. **ranger e `distutils`**: il suo `setup.py` importa distutils, che non
    esiste da Python 3.12. Installazione a mano. I moduli Python usati
    vanno tradotti nei pacchetti di `python3-manifest.json`
    (mimetypes → `python3-netclient`, shlex → `python3-shell`, hashlib →
    `python3-crypt`...).

24. **`.pyc` e date del rootfs**: openembedded-core riscrive le date dei
    file nel rootfs, e un `.pyc` validato sulla data verrebbe considerato
    vecchio. `--invalidation-mode checked-hash`.

24bis. **`python3 -O` e i `.pyc`**: con `-O` Python cerca i
    `.opt-1.pyc`, non i `.pyc`. Lo shebang di ranger era
    `#!/usr/bin/python -O`: nell'immagine non ci sono `.opt-1.pyc` (né di
    ranger né della libreria standard), quindi a ogni avvio ricompilava
    tutto, impiegando secondi e stampando il `SyntaxWarning: 'return' in
    a 'finally' block`. `utente` non può scrivere in `/usr`, quindi
    succedeva ogni volta. Il `-O` è stato tolto (ranger non lo usa). Se
    un SyntaxWarning compare a runtime, è il segno che il bytecode non
    viene usato.

24ter. **weechat e gli header di Python del PC.** Il plugin Python di
    weechat usa FindPython di CMake, che cerca in entrambi i sysroot:
    con python3-native presente prende `recipe-sysroot-native/usr/include/python3.14`
    e la compilazione si ferma su "LONG_BIT definition appears wrong for
    platform". Visto ricostruendo dopo l'aggiunta di `pam`. Rimedio:
    `-DPython_INCLUDE_DIR` agli header della scheda (bbappend in
    `recipes-networking/weechat`).

### Weston (modalità PC grafica)

24quater. **Weston vuole `pam`** fra le DISTRO_FEATURES quando l'init è
    systemd (`required-distro-features.inc`): senza, la recipe viene
    saltata ("Nothing PROVIDES 'weston'"). Con `pam` cambiano login,
    sudo, su, dropbear: root sul display resta escluso da
    `pam_securetty` (c'è nel `login` di shadow), e la password vuota di
    root sulla seriale vale perché `allow-empty-password` (local.conf)
    trasforma `nullok_secure` in `nullok`: il `pam_unix` di upstream non
    conosce `nullok_secure` e rifiuterebbe le password vuote.

24quinquies. **meta-ti sceglie `mesa-pvr`** per EGL/GLES/GBM
    (`ti33x.inc`, con `?=`), pensato per il driver SGX del kernel di TI.
    Weston dipende comunque da `virtual/egl`: nella machine
    `PREFERRED_PROVIDER_virtual/*` = `mesa` (Mesa normale, solo
    softpipe). Senza `gallium-llvm` (non c'è per ARM di default) niente
    LLVM; tolta anche la feature `vulkan`, che porterebbe glslang e il
    loader.

24sexies. **`weston-init` si costruisce anche se non entra.** È una
    raccomandazione di weston: con `NO_RECOMMENDATIONS` non va
    nell'immagine, ma bitbake la costruisce, e con x11 nella distro
    chiede `weston-xwayland`, che senza Xwayland in weston non esiste
    ("Nothing RPROVIDES 'weston-xwayland'"). Bbappend che toglie
    `xwayland`; il nome è `weston-init.bbappend`, senza `_%` (la recipe
    non ha versione).

24septies. **Weston come servizio**: nelle unità di sistema `%U` è
    l'utente del gestore (root, 0), non quello di `User=`: niente
    percorsi in `/run/user/%U`. `[autolaunch]` lancia il programma
    **senza argomenti** (serve uno script per `weston-terminal
    --maximized`), e `weston-terminal` apre la shell senza argomenti,
    quindi non di login: senza lo script `shell` (`bash -l`) gli alias
    di `/etc/profile.d` (come `menu`) non ci sarebbero.

24octies. **Un preset non spegne ciò che una recipe accende.** Il
    `preset-all` dell'immagine gira in modo *enable-only*: una riga
    `disable` impedisce di abilitare un servizio che nessuno abilita da
    sé (getty@tty1), ma non spegne uno che la recipe abilita nel suo
    postinst (`SYSTEMD_AUTO_ENABLE`). Così `seatd.service`, arrivato con
    libseat, restava attivo: va spento nella recipe (bbappend con
    `SYSTEMD_AUTO_ENABLE = "disable"`). Dopo ogni pacchetto nuovo,
    guardare i `.wants` del rootfs.

24novies. **Sorgenti fuori da S e QA buildpaths.** `reti`
    scarica LVGL accanto a `src/` (`${UNPACKDIR}/lvgl`): i percorsi di
    quei file non sono coperti da `DEBUG_PREFIX_MAP` (che rimappa S e B)
    e restano nelle informazioni di debug ("contains reference to
    TMPDIR [buildpaths]"). Rimedio: `DEBUG_PREFIX_MAP:append` con un
    `-ffile-prefix-map` anche per quella cartella.

24decies. **Il socket di controllo di wpa_supplicant è di root.** Con
    `ctrl_interface=/run/wpa_supplicant` solo root può parlarci (per
    questo `~/wifi` passa da sudo). Una finestra della scrivania non può
    girare con sudo: `GROUP=netdev` nella riga e l'utente nel gruppo. E
    quando wpa_supplicant salva, riscrive il file con un file nuovo: con
    la maschera di default sarebbe leggibile da tutti, quindi
    `UMask=0077` al servizio.

24undecies. **Weston sulla Rev D vuole RGB565.** Di default Weston
    chiede a DRM un buffer XRGB8888; tilcdc con `blue-and-red-wiring =
    "straight"` non lo accetta: "failed to create kms fb: Invalid
    argument", "Could not enable any output", Weston esce. `gbm-format=rgb565`
    in `[core]` di weston.ini (vale anche con pixman). E in Weston 15 la
    shell si scrive `shell=desktop` (aggiunge da sé `-shell.so`):
    `desktop-shell` cercava `desktop-shell-shell.so`.

24duodecies. **`Restart=always` + `OnFailure=` + `Conflicts=`: schermo
    che lampeggia.** Weston che non parte veniva riavviato ogni 2 s
    (260 volte in 10 minuti, carico a 4); a ogni fallimento `OnFailure`
    apriva il login di testo e il riavvio successivo lo richiudeva
    (`Conflicts=`). Sul display: login, nero con il cursore, login...
    `Restart=on-success`. E `After=getty@tty1.service`: fermandosi, il
    login fa un vhangup della console e, senza ordine fra i due, il
    SIGHUP arrivava a Weston appena partito. Il risultato "protocol" di
    systemd con `Type=notify` vuol dire "uscito prima di dirsi pronto":
    il motivo vero è nel log del programma (`journalctl -t weston`).

24terdecies. **`/etc/shells` e usrmerge.** Con usrmerge `/etc/shells`
    elenca `/usr/bin/bash`, non `/bin/bash`; con `-s /bin/bash` dropbear
    rifiutava utente ("User 'utente' has invalid shell, rejected",
    l'SSH non entrava più). Le shell degli utenti con
    `${base_bindir}/bash`. Il login sulla seriale non controlla
    `/etc/shells`, per questo root entrava lo stesso.

24quattuordecies. **LVGL ferma ma sveglia 30 volte al secondo.** Il
    driver Wayland crea quattro dispositivi di input letti ogni 33 ms;
    il cursore lampeggiante di una casella di testo è un'animazione
    infinita, e il timer delle animazioni gira ogni 33 ms anche a
    casella nascosta. Il tema mette il suo lampeggio nello stato
    FOCUSED, che vince sullo stile normale. In `reti`: input "a
    eventi" (tastiera letta dopo ogni evento, timer solo a tasto
    premuto) e cursore fisso anche per `LV_STATE_FOCUSED`. Misurato
    sulla scheda: da circa 30 risvegli al secondo a uno ogni 2-3 s.

### Qt6 (menu, meteo, reti, dal 2026-10-24)

24quindecies. **Qt in C++ e il parallelismo di bitbake: memoria
    esaurita.** Senza limiti in `local.conf` bitbake fa 24 lavori insieme,
    ognuno con 24 compilatori, e un compilatore C++ di Qt (qtdeclarative)
    arriva a 1–2 GB: il 2026-10-25 il PC (31 GB) ha finito la memoria e il
    kernel ha chiuso Claude. Rimedio in `build/conf/local.conf`:
    `BB_NUMBER_THREADS = "8"`, `PARALLEL_MAKE = "-j 12"` e `-j 8` per le
    recipe di Qt.

24sexdecies. **SIGTERM e Qt su linuxfb: `_exit(1)`.** Il gestore dei
    segnali della piattaforma linuxfb (`QFbVtHandler`) a SIGINT e SIGTERM
    rimette la console e chiama `_exit(1)`: per systemd "exit-code", e
    `dopo` avvierebbe la modalità PC a ogni cambio di modalità.
    Rimedio (`schermo.cpp`): `QT_QPA_NO_SIGNAL_HANDLER=1`, segnali
    bloccati prima di creare l'applicazione e letti da `signalfd`, uscita
    con 0 (provato sul PC sotto qemu-arm: per misurare il codice del
    programma serve `timeout --preserve-status`, senza `timeout` dà 124).

24septdecies. **In Qt 6.12 il client Wayland è in qtbase.** Il plugin
    `wayland`, `libQt6WaylandClient` e `xdg-shell` sono in `qtbase` e
    `qtbase-plugins`; `qtwayland` contiene solo il compositor (e tira
    dentro qtdeclarative). Per `reti` basta `qtbase`.

24octodecies. **I plugin di Qt non arrivano da soli.** Con
    `NO_RECOMMENDATIONS` le librerie arrivano dai link, i plugin no:
    senza `qtbase-plugins` niente piattaforma (linuxfb, wayland,
    offscreen), niente TLS per https. Le recipe lo nominano in
    `RDEPENDS`.

24novodecies. **Menu e meteo su `/dev/fb0`, non su DRM.** Con linuxfb
    Qt scrive nel framebuffer di tilcdc e non diventa padrone della
    scheda video: i servizi aspettano `dev-fb0.device` (regola udev con
    `TAG+="systemd"` anche per `graphics/fb*`), non `dev-dri-card0`. I
    giochi e Weston restano su DRM e aspettano card0.

### hometerminal-flasher (scrittura della eMMC, dal 2026-10-25)

24vicies. **La microSD del flasher riparte da sola.** Dopo la scrittura
    nella eMMC c'è il nostro MLO (dal 2026-11-23 carica U-Boot prima dalla
    microSD; prima lo faceva il nostro U-Boot, che cerca prima la
    microSD): se la microSD del flasher è ancora dentro, al prossimo
    avvio la eMMC si riscrive da capo (senza nemmeno premere S2). È anche
    il modo voluto per riscrivere una scheda già scritta. Per questo a fine
    lavoro la scheda si spegne e lo schermo dice di togliere la microSD.
    Dal 2026-10-25 la scrittura **parte subito**, senza i 10 s in cui si
    poteva togliere l'alimentazione (chiesto dall'utente): una microSD del
    flasher dimenticata dentro riscrive la eMMC senza preavviso.

24unvicies. **bmaptool e i `.xz`: serve il programma `xz`.** bmaptool
    non decomprime da sé: lancia `xz -d -c`, e la sua recipe non lo porta.
    E l'avanzamento ("…% copied") lo mostra solo se stdout e stderr sono
    un terminale: dal servizio, `StandardOutput=tty` e
    `StandardError=tty` su tty1.

24duovicies. **Recipe e immagine con lo stesso nome non possono stare
    insieme.** L'immagine si chiama `hometerminal-flasher`, il pacchetto con lo
    script `scrivi-emmc`.

### Scrivania con il mouse (dal 2026-10-25; il mouse tolto il 2026-10-26)

24trevicies. **weston-terminal non passa il mouse ai programmi.** Seleziona,
    incolla e scorre, ma non conosce il "mouse reporting" degli xterm
    (`CSI ? 1000 h` e seguenti): in ranger, htop, mc, nvim i clic non
    arrivano. Per questo il terminale è foot.

24quattuorvicies. **foot 1.28 vuole `[colors-dark]`**, non più
    `[colors]`; e la sua voce di terminfo "foot" la porta anche ncurses:
    terminfo di foot spento e `TERM=xterm-256color`.

24quinvicies. **Senza `[launcher]` il pannello di Weston ne mette uno da
    sé**, per `weston-terminal`: in `weston.ini` c'è il nostro, per foot.

24sexvicies. **Lo sfondo di Weston con un colore solo è un "pixel
    unico"**, senza disegno: per le icone la patch passa al disegno con
    cairo quando ci sono `[desktop-launcher]`, e tiene in memoria
    l'immagine del fondo (a ogni spostamento della scelta lo sfondo si
    ridisegna).

24septvicies. **La cache del meteo e la città.** Dopo un cambio di
    città le previsioni in `~/.cache/meteo` sono dell'altra: il
    meteo le mostrerebbe con il nome nuovo finché la rete non risponde.
    Ora meteo e menu confrontano le coordinate della risposta (entro un
    decimo di grado: Open-Meteo risponde con il punto della sua griglia),
    e `meteo-imposta` al salvataggio sostituisce o toglie la
    cache.

24octovicies. **Le note nei riquadri stretti.** Con sette o otto
    dettagli i riquadri di cielo sono larghi 110 px e "da NE · raffiche
    8" va a capo male: ogni nota ha una versione corta, usata quando la
    lunga non ci sta (`nota_in` in `temi.cpp`).

### Ambiente e lingua

25. **Virgola decimale**: con `LC_NUMERIC=it_IT.UTF-8` `printf '%.1f'
    3.5` in bash fallisce ("numero non valido"). `LC_NUMERIC=C.UTF-8`.
    Vale anche per i programmi Qt: `QGuiApplication` chiama
    `setlocale(LC_ALL, "")`, e in italiano `atof("41.8919")` dà 42 e
    `printf("%.4f")` scrive la virgola. `/etc/locale.conf` mette
    `LC_NUMERIC=C.UTF-8`, ma `conf.cpp` non ci conta: legge e scrive i
    numeri con `uselocale` sulla lingua "C" (dal 2026-10-25).

25bis. **glibc e `LOCPATH`**: con `LOCPATH` glibc non usa
    `locale-archive`, cerca le cartelle delle lingue una per una; con
    l'archivio del rootfs l'italiano non si carica (Qt dice "Detected
    locale C"). Per provare in italiano sotto qemu: `-L` sul rootfs di
    `hometerminal-image`, dove l'archivio sta in `/usr/lib/locale`
    (`pc/prova-sul-pc` di meteo).

26. **Messaggi di glibc in inglese**: `glibc-locale-it` in questa build è
    vuoto; "No such file or directory" resta in inglese anche in
    italiano. Limite noto, non risolto.

27. **SSH via dropbear non riceve `/etc/locale.conf`** da systemd: il
    profilo della shell lo carica se `LANG` è vuota.

### Verifiche sotto emulazione

28. **qemu-arm in modalità utente non vede i terminali** (glibc 2.43 usa
    `TCGETS2`, 0x802c542a, non tradotto): ogni TUI crede di non avere un
    terminale. Link assoluti che puntano al PC, file non rediretti,
    sottoprocessi ARM lanciati senza qemu: vedi
    [19-verifiche](../19-verifiche/context.md). Non sono difetti dell'immagine.

### Hardware

29. **Display o hub alimentati dalla USB della BBB**: la porta dà al
    massimo 500 mA (TPS2051, non regolabile). Il display ne vuole ~2,4 A,
    chiavetta + tastiera stanno al limite. Alimentatori separati, hub
    alimentato.

30. **Connettore a 40 poli del display**: è per Raspberry Pi, non va
    collegato alla BeagleBone.

31. **Chiavette WiFi: si sceglie il chip, non il modello** (es. TL-WN722N
    v1 è Atheros, v2/v3 Realtek). La MT7601U è solo 2,4 GHz.

### Server della casa (servizi, Pi-hole, Samba; dal 2026-10-25)

32. **`echo` di dash e le barre rovesciate.** Nello script `applica`,
    `echo "... \\192.168.1.50\condivisa"` stampava fino a `\c`, che per
    `echo` di dash vuol dire "fine dell'uscita": il resto spariva. Per i
    messaggi con percorsi di Windows solo `printf '%s'`.

33. **FTL 6.8 vuole mbedTLS 4.** `mbedtls_x509write_crt_pem` a 3
    argomenti; meta-networking ha mbedTLS 3.6 (5 argomenti). TLS spento
    (`-DUSE_MBED_TLS=OFF`): il pannello di Pi-hole va solo in http; le
    porte 443 di FTL sono "facoltative" (`443os`) e non si aprono.

34. **FTL e la sua impronta.** Dopo la compilazione CMake aggiunge al
    binario il suo sha256 (con `xxd`, che non è fra gli strumenti
    dell'host: uno script Python nella patch 0001; il Python in linea nel
    comando si rompe sulle virgolette di ninja). Poi lo strip di bitbake
    toglie i byte in coda, impronta compresa: FTL all'avvio scrive solo
    "Binary integrity check not possible" nel suo log. Non è un errore.

35. **FTL e il percorso della build.** `SOURCE_ROOT` (per accorciare i
    nomi dei file nelle tracce di un crash) era la cartella dei sorgenti:
    QA `buildpaths`. Patch 0002: `FTL_SOURCE_ROOT`, nella recipe il
    percorso di `-ffile-prefix-map` (`/usr/src/debug/...`).

36. **Samba senza LDAP, avahi e cups**: configure vuole `--without-ads`
    (Active Directory) e `--disable-iprint`; `vfs_snapper` vuole dbus
    (`!vfs_snapper` fra i moduli); `idmap_ad`/`idmap_adex` via. E
    Kerberos MIT deve restare: senza, Samba costruisce il suo Heimdal, i
    cui strumenti (`compile_et`) in compilazione incrociata non partono.

37. **Gli script di Pi-hole vogliono il loro repository in
    `/etc/.pihole`** (schemi del database, migrazioni: `gravity.sh` li
    legge da lì, perché l'installatore lo clona lì). La recipe lo
    installa, oltre agli script in `/opt/pihole`.

38. **Pi-hole e systemd-resolved sulla porta 53.** resolved tiene
    `127.0.0.53` e `127.0.0.54`; FTL con l'indirizzo jolly non partirebbe.
    `dns.listeningMode = BIND` con `dns.interface = eth0`: FTL si lega agli
    indirizzi di eth0 e a 127.0.0.1, resolved resta il DNS della scheda.
    E l'NTP di FTL (client che cambia l'ora, server sulla 123) va spento:
    l'ora la tiene timesyncd.

39. **Provare pihole-FTL sul PC.** dnsmasq dentro FTL, se crede di essere
    root, vuole scrivere `/var/run/dnsmasq.pid` e cambiare gruppo: in un
    namespace (`unshare -r`) fallisce, sulla scheda (utente `pihole`)
    salta da sé. Funziona come utente normale con il prefisso di qemu
    (`-L`) che contiene `etc/pihole`, porte alte (5300, 8380); ma qemu
    reindirizza solo i file che esistono già nel prefisso, quindi i
    database nuovi non si creano (errori solo della prova). In un
    namespace di mount con `/etc` finta, qemu stesso vuole
    `/etc/ld.so.cache` del PC.

40. **Il firewall come gateway sulla stessa rete.** Con una porta sola,
    i dispositivi usano la scheda come gateway e lei li passa al router
    con il suo indirizzo (masquerade: le risposte tornano da lei). Vanno
    spenti gli "ICMP redirect" (`send_redirects=0`), se no il kernel dice
    ai dispositivi di andare dritti al router. Il DHCP del router va
    spento (due DHCP si contendono i dispositivi), l'IPv6 del router
    salta il firewall, i telefoni con il MAC casuale lo cambiano.

41. **Un heredoc dentro un heredoc con lo stesso delimitatore**
    (`<<'EOF'` per Python e `EOF` nel testo da sostituire): la shell ha
    chiuso il primo al primo `EOF` ed eseguito il resto come comandi.
    Per scrivere file con heredoc dentro, un delimitatore diverso
    (`PYEOF`, `XEOF`) o lo strumento di modifica.

### Scrivania solo tastiera e menu di U-Boot (dal 2026-10-26)

42. **I programmi lanciati dalla scrivania ereditavano `WAYLAND_SOCKET`.**
    Weston fa partire `weston-desktop-shell` con `WAYLAND_SOCKET=<fd>`;
    libwayland toglie la variabile solo quando il client si collega. La
    patch delle icone copiava l'ambiente (`custom_env_init_from_environ`)
    prima di `display_create()`: ogni programma aperto da un'icona
    provava quel descrittore, chiuso, e non si collegava (foot e le
    finestre Qt non sarebbero partiti). Le icone si leggono dopo il
    collegamento, come fanno i `[launcher]` del pannello. Visto solo con
    la prova della scrivania sul PC.

43. **In Weston, chiusa l'ultima finestra, la tastiera non è di nessuno.**
    La shell la dà solo alle finestre: lo sfondo non riceveva mai le
    frecce. La patch 0002 la dà allo sfondo quando il focus resta vuoto,
    da una callback "idle" (chi toglie il focus spesso lo dà subito a
    un'altra finestra). E **anche con un grab attivo**: la finestra chiusa
    con Maiusc+Esc sparisce mentre il grab della scorciatoia aspetta
    ancora il rilascio di Esc; con la condizione "niente grab" la
    tastiera restava a nessuno.

44. **Alt+F4 sullo sfondo chiudeva `weston-desktop-shell`.** In
    toytoolkit Alt+F4 chiama `window_close()`, che senza un gestore di
    chiusura esce dal programma: con la tastiera sullo sfondo, sfondo e
    pannello sparivano. Lo sfondo ha un gestore che non fa niente.

45. **La ripetizione dei tasti di toytoolkit** richiama il gestore con lo
    stesso `time` della pressione: Ctrl+Invio tenuto premuto avrebbe
    aperto lo stesso programma dieci volte. Si apre solo se `time` è
    diverso dall'ultimo.

46. **Provare Weston sul PC.** La recipe è senza backend headless e senza
    test: `prova-scrivania` ne costruisce un altro dagli stessi sorgenti.
    Il plugin di test (`--modules=test-plugin.so`, la tastiera finta)
    fuori dalla suite di Weston usa dati che non ci sono e cade
    (`maybe_breakpoint`, `bind_test`): `plugin-di-test-da-solo.patch`,
    solo per la prova. Il socket Wayland vuole un percorso corto (108
    byte con `sun_path`): niente `XDG_RUNTIME_DIR` nella cartella di
    lavoro lunga. I figli ARM di Weston (la scrivania, i programmi delle
    icone) partono da uno script del PC che fa `exec qemu-arm`: qemu-user
    passa gli `exec` all'host, senza binfmt. Il gdb per ARM è
    `bitbake gdb-cross-arm` (vuole le librerie native della sua cartella
    di lavoro in `LD_LIBRARY_PATH`), con `qemu-arm -g <porta>`.

47. **Togliere il mouse senza togliere le tastiere.** La regola udev mette
    `LIBINPUT_IGNORE_DEVICE=1` solo ai puntatori che non sono anche
    tastiere; a una tastiera con il touchpad nello stesso dispositivo
    toglie `ID_INPUT_MOUSE`/`TOUCHPAD` (ignorarla toglierebbe la
    tastiera). Una tastiera con la rotella (`REL_WHEEL`) per libinput
    resta anche un puntatore: Weston avrebbe un puntatore, che però non
    si muove.

48. **Tastiera USB in U-Boot con MUSB.** Con il polling normale
    (`SYS_USB_EVENT_POLL`) `submit_int_msg` di MUSB ignora "non bloccante"
    e aspetta il pacchetto fino al timeout (1 s): ogni lettura della
    console si fermerebbe. Ci vuole `SYS_USB_EVENT_POLL_VIA_INT_QUEUE`
    (come sunxi, anche lui MUSB). Per le frecce `USB_KEYBOARD_FN_KEYS`.
    La mappa è americana.

49. **L'ambiente di U-Boot da file (`board/ti/am335x/am335x.env`)** passa
    dal preprocessore C: commenti `/* */` (un `#` all'inizio di riga è
    una direttiva), niente apostrofi. Le righe rientrate si attaccano
    alla variabile con uno spazio: i punti e virgola fra i comandi vanno
    scritti.

50. **`bootmenu`**: `BOOTMENU_DISABLE_UBOOT_CONSOLE` vale solo con
    `AUTOBOOT_MENU_SHOW` (nel frammento non entra, senza errori); la voce
    finale "0. Exit" la aggiunge sempre, ed è quella che sceglie Esc: la
    patch 0002 la chiama "Riga di comando di U-Boot". Le voci sono
    numerate da 1.

51. **Il display di U-Boot non deve cancellare lo splash.** La classe
    video pulisce lo schermo quando apre il dispositivo; senza
    `SYS_CONSOLE_IS_IN_ENV` U-Boot apre tutti i dispositivi video
    all'avvio della console, prima ancora dello splash. Con la console
    nell'ambiente (`stdout=serial`) `hometerminal_video` si apre solo quando il
    menu mette `vidconsole` in `stdout`.

52. **`bootdelay=-2` e `sleep`.** Il conto alla rovescia di U-Boot si
    ferma con qualunque tasto (un tasto a caso sulla tastiera USB
    lascerebbe il prompt sulla seriale, invisibile): niente conto, e nel
    bootcmd `if sleep 2`, che si interrompe solo con Ctrl+C (`ctrlc()`
    scarta gli altri tasti). Un tasto qualsiasi sulla seriale non ferma
    più l'avvio: ci vuole Ctrl+C.

### Nomi senza il nome del progetto sulla scheda (dal 2026-11-23)

53. **I nomi sulla scheda non contengono il nome del progetto.** Il nome di una
    recipe è il nome del pacchetto, che finisce in
    `/var/lib/opkg/info/<pacchetto>.*` e nei preset
    `98-<pacchetto>.preset`: per un pacchetto senza il nome del progetto va
    rinominato il file `.bb`, non basta `PKG:` (il preset prende il nome
    di prima).
54. **`base-feeds.conf` si scrive dopo `ROOTFS_POSTPROCESS_COMMAND`.**
    `rootfs.py` chiama `_insert_feed_uris()` dopo i comandi di
    post-elaborazione: per correggerlo serve `IMAGE_PREPROCESS_COMMAND`.
55. **Modificare una recipe mentre bitbake gira** dà "the basehash value
    changed ... The metadata is not deterministic": non è un difetto
    della recipe, basta rilanciare la build (e non toccare il layer
    finché la build non è finita).

### MLO che sceglie la microSD (dal 2026-11-23)

56. **MLO che prova prima la microSD esegue i dati di una microSD
    qualunque, se `SPL_RAW_IMAGE_SUPPORT` è acceso.** Con quell'opzione
    (accesa in `am335x_evm_defconfig`) un'immagine senza intestazione
    FIT né mkimage è presa per un `u-boot.bin` e MLO ci salta dentro:
    una microSD delle foto, con dati qualsiasi a 384 KiB, bloccherebbe
    l'avvio finché resta dentro. Spenta (`microsd-prima.cfg`), MLO
    prova la FAT, non trova `u-boot.img` e passa alla eMMC. Il nostro
    `u-boot.img` è un FIT e non ne ha bisogno. MLO è quasi pieno
    (`CONFIG_SPL_MAX_SIZE` 0x1b000, prima 136 byte liberi): per far posto
    spento anche `SPL_OS_BOOT` (Falcon, mai usato); dopo, circa 7 KB
    liberi. Un'aggiunta a MLO va controllata con la misura di
    `spl/u-boot-spl.bin`.

### Repository pubblico (dal 2026-11-29)

57. **Segreti e dati personali in un repository pubblico.** Un commit
    pubblicato resta nella storia anche se il file si cancella dopo.
    Le chiavi stanno in `crypto/`, la password dell'utente, il feed e la
    rete in `build/conf/personale.conf`, le credenziali WiFi in
    `crypto/wifi/`, le foto personali in `foto/`: tutti fuori da git. Il `.gitignore` è un **elenco di permessi** (`/*`
    escluso, poi `!` solo per ciò che va pubblicato), così un file nuovo
    nella radice o in `build/conf/` resta fuori finché non lo si nomina.
    Prima di ogni commit: `git status` e `git diff --cached --stat`; con
    `crea-foto` i PNG personali finiscono in
    `recipes-graphics/foto/files/immagini/`, che è nel layer: non vanno
    nei commit.
