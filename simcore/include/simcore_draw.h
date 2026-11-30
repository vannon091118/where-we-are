/* Draw-Liste des Kerns: feste Zeichenentscheidungen je Seed und Tick.

   Der Kern zeichnet nicht, er entscheidet. Jeder Eintrag nennt Identitaet,
   Rasterfeld, Bildnummer und Ebene. Bildnummern sind die Aktionsbilder, die
   auch die Preview aus scene.js ableitet: Arbeit, Untaetig, Gehen, Essen,
   Ruhen, Tragen.

   Sortiert wird in Malreihenfolge: erst nach y, dann x, dann Ebene, dann Id.
   Die Ebenen liegen fest: 0 Gelaende, 1 Staette, 2 Figur. Figur heisst immer
   eine Person an ihrer Arbeitsstaette; der Kern kennt keinen freien Lauf. */
#ifndef SIMCORE_DRAW_H
#define SIMCORE_DRAW_H

#include <stdint.h>

#include "simcore.h"

#define SIMCORE_DRAW_MAX 256

#define SIMCORE_DRAW_FRAME_WORK 0u
#define SIMCORE_DRAW_FRAME_IDLE 1u
#define SIMCORE_DRAW_FRAME_WALK 2u
#define SIMCORE_DRAW_FRAME_EAT 3u
#define SIMCORE_DRAW_FRAME_REST 4u
#define SIMCORE_DRAW_FRAME_CARRY 5u

#define SIMCORE_DRAW_LAYER_GROUND 0u
#define SIMCORE_DRAW_LAYER_SITE 1u
#define SIMCORE_DRAW_LAYER_ACTOR 2u

typedef struct {
    uint32_t id;
    int32_t x;
    int32_t y;
    uint32_t frame;
    uint32_t layer;
} simcore_draw_entry_t;

/* Schreibt bis zu `cap` Eintraege nach `out` und liefert deren Anzahl. */
uint32_t simcore_draw_list(const simcore_world_t *world, simcore_draw_entry_t *out, uint32_t cap);

#endif
