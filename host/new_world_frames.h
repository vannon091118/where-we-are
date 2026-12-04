/* Beleg aus dem laufenden Einstieg: dieselbe Live-Ansicht wie im Spiel, aber
   mit Zieljahr, drei Bildern und Rueckgabecode statt Warteschleife. Die Welt
   kommt aus dem Kern; hier wird nur gezeichnet und abgelegt. */
#ifndef HOST_NEW_WORLD_FRAMES_H
#define HOST_NEW_WORLD_FRAMES_H

#include "simcore.h"

#include <stdbool.h>
#include <stdint.h>

/* Zieljahr aus der Kommandozeile: pruefen, bei Jahr 0 starten, Jahre laufen
   lassen, Frames bei 0, 30 und Zieljahr ablegen. 0 = Beleg geschrieben,
   2 = Gewichte tragen kein Leben, 1 = Fehler. */
int host_run_new_world_frames_cli(const char *zieljahr);

/* Derselbe Ablauf mit bereits gestarteter Welt. */
int host_run_new_world_frames(simcore_world_t *world, int32_t zieljahr);

#endif /* HOST_NEW_WORLD_FRAMES_H */
