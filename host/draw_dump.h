/* Host-Ausgabe der Draw-Liste als JSON: --dump-draw <seed> <ticks>. */
#ifndef HOST_DRAW_DUMP_H
#define HOST_DRAW_DUMP_H

#include <stdint.h>

/* Baut die feste Pruefwelt, tickt sie und schreibt Snapshot und Draw-Liste
   als eine JSON-Zeile nach stdout. Exit 0 heisst geschrieben, 1 heisst BLOCK. */
int host_run_dump_draw(void);

#endif
