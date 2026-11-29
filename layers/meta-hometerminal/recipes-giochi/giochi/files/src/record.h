/*
 * giochi - il record di ogni gioco, in
 * ~/.local/share/giochi/<gioco>.record (un numero).
 */
#ifndef RECORD_H
#define RECORD_H

int record_leggi(const char *gioco);    /* 0 se non c'e' */
void record_salva(const char *gioco, int valore);

#endif
