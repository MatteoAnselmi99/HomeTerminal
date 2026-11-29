---
status: draft
last_updated: 2026-11-29
phase: coding
related: [00-panoramica/context.md, 00-panoramica/changelog.md, 01-hardware/overview.md, 19-verifiche/context.md]
---

# 00-panoramica — il progetto HomeTerminal

BeagleBone Black **Rev D** con un display HDMI **Raystar da 7"** (800×480,
senza touch) e una tastiera USB. All'accensione un menu sceglie, una alla
volta, fra **stazione meteo**, **stazione giochi** e **PC Linux** (una
scrivania Weston). In ogni modalità la scheda fa anche da **server per la
casa** (file server, monitor della rete, Pi-hole, firewall), acceso dalle
finestre della scrivania.

| | |
|---|---|
| Stato | avvio, display, utente, SSH e WiFi **provati sulla scheda**; menu, meteo, giochi, scrivania nelle versioni attuali e server **provati sul PC**; menu di U-Boot e firma del FIT da provare. Dettagli in [19-verifiche](../19-verifiche/context.md) |
| Progetto | **HomeTerminal**, progetto accademico in un repository git pubblico (negli esempi `~/HomeTerminal`); Yocto wrynose, layer `meta-hometerminal`, distro `hometerminal`, macchina `beaglebone-hometerminal`; licenza MIT |
| Immagini | `hometerminal-image` (il sistema), `hometerminal-flasher` (la microSD che lo scrive nella eMMC) |
| Build | `bitbake hometerminal-flasher`, sempre; l'utente scrive la microSD e prova |
| Vincoli | 512 MB di RAM, Cortex-A8 a 1 GHz, 32 bit, nessuna GPU usabile, uscita video a 16 bit |

## In breve

- Una sola immagine con tutte le modalità; una modalità è un **target
  systemd**; i programmi del display comunicano la scelta con il codice
  d'uscita.
- Avvio verificato: FIT firmato RSA-2048 (`custom.itb`), chiave pubblica
  in U-Boot.
- Grafica tutta in CPU: Qt6 (QtGui, QPainter) per menu, meteo e finestre;
  C su DRM per i giochi; Weston con pixman per la scrivania.
- Solo tastiera; italiano con i numeri con il punto.
- Programmi vicini alle syscall; `NO_RECOMMENDATIONS`; segreti fuori dal
  layer.
- Dal 2026-11-23 **nessun nome sulla scheda contiene il nome del progetto**.

## Vedi

- [context.md](context.md): vincoli, scelte architetturali con il
  perché, mappa del sistema, sicurezza, cosa non c'è, glossario.
- [changelog.md](changelog.md): la storia del progetto per tappe.
- Il manuale (`docs/HomeTerminal-Manuale.pdf`), Parte I.
