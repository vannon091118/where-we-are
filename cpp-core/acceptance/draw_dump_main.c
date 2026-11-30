/* Startet denselben Dump, den der Host unter --dump-draw aufruft.

   Das Fenster braucht Raylib, das hier nicht gebaut wird; dieser Einstieg
   faehrt deshalb nur den Dump-Pfad und sonst nichts. */
#include <stdio.h>

#include "../host/draw_dump.h"

int main(void) {
    return host_run_dump_draw();
}
