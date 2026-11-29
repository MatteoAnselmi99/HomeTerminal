---
status: draft
last_updated: 2026-11-29
phase: coding
related: [00-panoramica/overview.md, 02-build-e-layer/context.md, 17-trappole/context.md, 18-comandi/context.md, 19-verifiche/context.md]
---

# Indice — wiki del progetto HomeTerminal

Wiki per Claude di **HomeTerminal**, progetto accademico di Linux
embedded costruito con Yocto: una BeagleBone Black **Rev D**
con un display HDMI **Raystar da 7"** (800×480, senza touch) e una
tastiera USB, che all'accensione mostra un menu e diventa, una alla
volta, **stazione meteo**, **stazione giochi** o **PC Linux** (una
scrivania Weston con terminali). In qualunque modalità fa anche da
**server per la casa**: file server aperto, monitor della rete, Pi-hole,
firewall della rete di casa.

Repository git (negli esempi clonato in `~/HomeTerminal`, con
`git clone --recursive`: i layer upstream sono submodule): Yocto **wrynose**,
layer `layers/meta-hometerminal`, distro `hometerminal` (su poky), macchina
`beaglebone-hometerminal`, immagini `hometerminal-image` e `hometerminal-flasher`. Vincoli
che pesano su tutto: **512 MB di RAM, Cortex-A8 a 1 GHz, 32 bit, nessuna
GPU usabile, uscita video a 16 bit**.

Regole operative: [../llm-wiki-rules.md](../llm-wiki-rules.md).

## Gli argomenti

| # | Argomento | Cosa contiene | Stato |
|---|---|---|---|
| [00](00-panoramica/overview.md) | panoramica | vincoli, scelte architetturali e decisioni dell'utente, mappa del sistema, sicurezza, cosa non c'è, glossario | — |
| [01](01-hardware/overview.md) | hardware | scheda Rev D, IT66122, display Raystar, hub, MT7601U, alimentazione, microSD ed eMMC | in uso sulla scheda |
| [02](02-build-e-layer/overview.md) | build e layer | PC di build, layer, `local.conf`, distro, macchina, Qt senza GPU, tutte le recipe, immagini, la regola dei nomi | costruito |
| [03](03-partizioni/overview.md) | partizioni | GPT: MLO e U-Boot grezzi, FAT di boot, rootfs ext4 che si allarga al primo avvio | layout provato sulla scheda |
| [04](04-boot/overview.md) | boot | U-Boot 2025.10, splash "HomeTerminal Boot 1.0", menu Ctrl+C, `boot.scr`, `custom.itb` firmato, bootargs | avvio provato; firma e menu da provare |
| [05](05-kernel/overview.md) | kernel | linux-bb.org 6.12.34, fragment, patch HDMI Rev D, device tree, moduli, messaggi innocui | provato sulla scheda |
| [06](06-filesystem/overview.md) | filesystem | rootfs, file sulla scheda, utenti e gruppi, login, sudo, lingua, zram, cosa sta in RAM, nomi senza il nome del progetto | provato; nomi nuovi costruiti |
| [07](07-init-systemd/overview.md) | init e systemd | servizi attivi e spenti, preset, psplash, udev, logind, aggiungere un servizio | provato sulla scheda |
| [08](08-rete/overview.md) | rete | eth0 statica, wlan0 DHCP, DNS, wait-online, WiFi, SSH, NTP, opkg, porte | provato sulla scheda (opkg no) |
| [09](09-modalita-e-menu/overview.md) | modalità e menu | target, unità del display, codici d'uscita e `dopo`, tty1, `modalita`, il programma `menu` | meccanismo provato sulla scheda; menu Qt sul PC |
| [10](10-meteo/overview.md) | meteo | `meteo`, `meteo-imposta`, Open-Meteo, temi, configurazione, vetro senza GPU | provato sul PC |
| [11](11-giochi/overview.md) | giochi | `giochi` e i quattro giochi, DRM, evdev, ritmo, record | Space Invaders sulla scheda; altri sul PC |
| [12](12-modalita-pc/overview.md) | modalità PC | Weston, patch delle icone, `weston.ini`, foot, `packagegroup-pc`, neovim, ranger | provato sul PC |
| [13](13-wifi-utente/overview.md) | WiFi dell'utente | `~/wifi`, la finestra `reti` (C + Qt, socket di wpa_supplicant) | provato sul PC |
| [14](14-servizi-casa/overview.md) | server della casa | `applica`, file server, monitor, Pi-hole, firewall, i loro file | provato sul PC |
| [15](15-flasher/overview.md) | flasher | `hometerminal-flasher`, `scrivi-emmc`, `onda` | provato dall'utente |
| [16](16-prove-sul-pc/overview.md) | prove sul PC | qemu-arm, limiti, le prove pronte | — |
| [17](17-trappole/overview.md) | trappole | tutti gli errori già fatti o evitati | — |
| [18](18-comandi/overview.md) | comandi | comandi sul PC e sulla scheda, tutti i tasti | — |
| [19](19-verifiche/overview.md) | verifiche | cosa è stato provato, come, e le prove numerate da fare sulla scheda | — |

## Stato al 2026-11-29

**Il progetto è pubblicato come HomeTerminal** (repository git pubblico):
nomi generici in tutto il layer (`meta-hometerminal`, distro
`hometerminal`, macchina `beaglebone-hometerminal`, immagini
`hometerminal-image` e `hometerminal-flasher`, variabili `HOMETERMINAL_*`,
utente `utente`, città predefinita del meteo Roma), immagini di avvio nere
con "HomeTerminal Boot 1.0" (U-Boot) e "HomeTerminal System 1.0"
(psplash), foto d'esempio senza persone, recipe del progetto con licenza
MIT, percorsi della build relativi e impostazioni personali in
`build/conf/personale.conf` (fuori da git, come `crypto/`). Costruito con
`bitbake hometerminal-flasher`; il resto del software è quello del
2026-11-23 (foto, menu di U-Boot che rimette `boot_targets` e `optargs`,
MLO che prova prima la microSD).

**Sulla scheda** c'è ancora un'immagine precedente: l'ultima prova
riportata dall'utente è del 2026-10-25 (il flasher). Quanto costruito
dopo si vede sulla scheda solo quando l'utente scrive il flasher nuovo.

| Parte | Stato |
|---|---|
| Avvio dalla eMMC, display senza "purple line", psplash | provato sulla scheda |
| Utente `utente`, root solo dalla seriale, SSH a chiave | provato sulla scheda |
| WiFi: firmware, associazione, DHCP | provato sulla scheda |
| Flasher | provato dall'utente; riscrittura senza S2 (MLO del 2026-11-23): prova 21 |
| Firma del FIT controllata da U-Boot | provato sul PC; sulla scheda prova 17 |
| Menu di avvio di U-Boot (Ctrl+C) | costruito; prova 20 |
| Menu, meteo, giochi, scrivania, `reti`, server, foto (versioni attuali) | provati sul PC; le foto: prova 13quater |

## Il punto più importante da sapere

La maggior parte del software attuale è **provata sul PC, non sulla
scheda**: i binari ARM girano sotto qemu, ma display, tastiera USB,
U-Boot, WiFi vero ed eMMC si vedono solo sulla BeagleBone, e la scheda la
scrive e la accende l'utente. Le prove da fare sono numerate in
[19-verifiche](19-verifiche/context.md); quando l'utente riporta un
esito, va aggiornato lo stato qui, nell'overview dell'argomento e nel
manuale (cap. 22).

## Nomi da conoscere

| Cosa | Nome |
|---|---|
| build | `. ~/HomeTerminal/build/init-build-env`, poi `bitbake hometerminal-flasher` |
| risultati | `build/deploy-ti/images/beaglebone-hometerminal/` |
| rootfs costruito | `build/tmp/work/beaglebone_hometerminal-poky-linux-gnueabi/hometerminal-image/1.0/rootfs` |
| programmi del display | `/usr/bin/menu`, `/usr/bin/meteo`, `/usr/bin/giochi` |
| finestre della scrivania | `/usr/bin/reti`, `meteo-imposta`, `file-server`, `monitor`, `custom-pihole`, `firewall` |
| modalità | `menu.target`, `meteo.target`, `giochi.target`, `pc.target`; comando `modalita` |
| configurazioni | `/etc/meteo.conf`, `~/.config/meteo.conf`, `/etc/servizi/*.conf` |
| FIT sulla FAT | `custom.itb` (chiave `hometerminal-fit-key`) |
| utente | `utente` (sudo); root solo dalla seriale |
| indirizzi | scheda `192.168.1.50`, router `192.168.1.1`, PC `192.168.1.4` (DHCP) |

## Da dove partire

1. [../CLAUDE.md](../CLAUDE.md) e [../llm-wiki-rules.md](../llm-wiki-rules.md).
2. Il `README.md` del repository (struttura, build, segreti) e, se c'è,
   il `CLAUDE.md` della radice della copia di lavoro (fuori da git).
3. Questo indice, poi l'`overview.md` dell'argomento su cui si lavora.
4. Prima di toccare il codice, [17-trappole](17-trappole/context.md).

## Dove stanno i file

```
~/HomeTerminal/
├── README.md, LICENSE            presentazione del progetto, licenza MIT
├── docs/HomeTerminal-Manuale.pdf il manuale: architettura, componenti, tutorial
├── wiki/                         questa wiki (solo .md)
│   ├── CLAUDE.md, llm-wiki-rules.md
│   └── wiki_llm/_index.md e NN-argomento/{overview,context,changelog}.md
├── layers/meta-hometerminal/     il layer del progetto
├── layers/...                    i layer upstream (submodule git)
├── build/conf/                   local.conf (HOMETERMINAL_*), bblayers.conf (percorsi
│                                 relativi), personale.conf e site.conf (fuori da git)
├── build/init-build-env, serve-feed
├── build/deploy-ti/images/beaglebone-hometerminal/   le immagini (fuori da git)
└── crypto/                       chiave di firma, chiave SSH, credenziali WiFi
                                  (fuori da git: istruzioni in crypto/LEGGIMI.md)
```

Il manuale e la wiki vanno tenuti d'accordo: quando cambia qualcosa si
aggiornano tutti e due.
