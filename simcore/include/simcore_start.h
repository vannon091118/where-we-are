#ifndef SIMCORE_START_H
#define SIMCORE_START_H

#include "simcore_types.h"

/* Startbedingungen Jahr 0: Urteil der Vorpruefung. Die Zahlen kommen aus dem
   Jahreslauf, nicht aus einer zweiten Rechnung. `viable` ist 1, wenn nach
   `years` Jahren Bevoelkerung lebt und kein Volk ausstirbt. */
typedef struct {
    int32_t years;
    int32_t population_start;
    int32_t population_end;
    int32_t extinctions;
    int32_t factions_alive;
    int32_t viable;
} simcore_viability_t;

#endif
