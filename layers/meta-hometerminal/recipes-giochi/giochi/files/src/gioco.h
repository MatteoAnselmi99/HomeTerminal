/*
 * giochi - un gioco della stazione, visto dal programma che li
 * contiene tutti (giochi.c): la scelta del gioco, il ritmo e i tasti sono
 * suoi, il gioco fa solo i suoi passi e disegna.
 *
 * Il ritmo e' fisso: passo() viene chiamato 60 volte al secondo, qualunque
 * sia il refresh del display (il Raystar va a circa 66 Hz); disegna() una
 * volta per fotogramma mostrato. Esc lo gestisce giochi.c: chiama esci() e
 * torna alla scelta (o al menu delle modalita').
 */
#ifndef GIOCO_H
#define GIOCO_H

#include "schermo.h"
#include "tastiera.h"

typedef struct {
    const char *nome;       /* sullo schermo, maiuscolo */
    const char *id;         /* <id> (il collegamento), <id>.record, "giochi <id>" */
    const char *riga;       /* una riga per la scelta del gioco */
    void (*entra)(void);    /* aperto: schermata del titolo, tutto da ridisegnare */
    void (*passo)(const tasti_t *t);
    void (*disegna)(tela_t *t);     /* tutto lo schermo, in tutti e due i buffer */
    void (*esci)(void);     /* chiuso (Esc, segnale): salva il record */
    int (*record)(void);    /* per la scelta, anche a gioco chiuso */
    void (*icona)(tela_t *t, int x, int y);     /* 64x64 per la scelta */
    const char *nome_record;    /* nella scelta al posto di "RECORD" (NULL: RECORD) */
} gioco_t;

extern const gioco_t gioco_invaders, gioco_tetris, gioco_pacman, gioco_pong;

/* "MENU" se il gioco e' stato aperto da solo (invaders...) ed Esc
 * torna al menu delle modalita', "GIOCHI" se Esc torna alla scelta */
const char *esc_porta_a(void);

#endif
