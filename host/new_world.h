/* Sichtbarer Einstieg in die Weltgeschichte: Vorpruefung, Start bei Jahr 0,
   Jahreslauf bis zum gewaehlten Zieljahr, danach normaler Spielbetrieb.

   Der Zustand liegt hier, die Zahlen kommen aus dem Kern. Kein geskriptetes
   Ereignis, kein zweiter Simulationspfad. */
#ifndef HOST_NEW_WORLD_H
#define HOST_NEW_WORLD_H

#include "simcore.h"

#include <stdbool.h>
#include <stdint.h>

/* Vorpruefung der Startbedingungen. 0 = lebensfaehig, 2 = nicht lebensfaehig
   (Klartext auf stderr), 1 = Fehler. */
int host_new_world_preflight(simcore_viability_t *verdict);

/* Ziel setzen, bevor der Live-Loop startet. */
void host_new_world_begin(int32_t zieljahr);
bool host_new_world_active(void);
int32_t host_new_world_goal(void);

/* Ein Jahr weiter; false, wenn das Ziel erreicht ist (Uebergabe). */
bool host_new_world_step(simcore_world_t *world);

/* Kompletter Ablauf im Fenster: pruefen, Jahr 0 starten, Live-Loop. */
int host_run_new_world(int32_t zieljahr);

#endif /* HOST_NEW_WORLD_H */
