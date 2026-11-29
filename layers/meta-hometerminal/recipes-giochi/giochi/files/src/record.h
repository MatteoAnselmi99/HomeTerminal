/* High scores, read and saved per game. */

#ifndef RECORD_H
#define RECORD_H

int record_leggi(const char *gioco);
void record_salva(const char *gioco, int valore);

#endif
