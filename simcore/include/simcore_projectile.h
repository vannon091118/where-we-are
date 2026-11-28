/* Pfeile und Geschosse.
   Der Zustand liegt im Kern; hier stehen nur die Sichten und Abfragen.
   Positionen und Höhen sind Festkomma-Kacheln (1e6 je Kachel). */
#ifndef SIMCORE_PROJECTILE_H
#define SIMCORE_PROJECTILE_H

#include "simcore.h"

/* Pfeile und Geschosse. Ein Abschuss legt ein Geschoss in den Weltzustand;
   es fliegt über mehrere Ticks, trifft, schlägt auf oder geht daneben und
   verschwindet danach. Positionen und Höhen sind Festkomma-Kacheln (1e6). */
typedef struct {
    uint32_t id;
    uint32_t target;      /* Stätte, auf die gezielt wurde */
    int32_t x;
    int32_t y;
    int32_t height;       /* Höhe über dem Boden */
    int32_t ticks;        /* bisher geflogene Ticks */
    int32_t flight;       /* Ticks bis zum Ziel beim Abschuss */
} simcore_projectile_view_t;

/* Ergebnisse eines Abschusses; 0 heißt noch keiner. */
typedef enum {
    SIMCORE_SHOT_NONE = 0,
    SIMCORE_SHOT_HIT = 1,      /* im Trefferradius am Ziel angekommen */
    SIMCORE_SHOT_GROUND = 2,   /* vorher auf dem Boden aufgeschlagen */
    SIMCORE_SHOT_MISS = 3      /* am Ziel angekommen, aber zu hoch oder zu tief */
} simcore_shot_result_t;

typedef struct {
    uint32_t fired;
    uint32_t hit;
    uint32_t landed;
    uint32_t missed;
    uint32_t last_target;
    int32_t last_result;
    int32_t last_ticks;
} simcore_shot_stats_t;

simcore_result_t simcore_get_projectile_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_projectile(const simcore_world_t *world, uint32_t index,
                                        simcore_projectile_view_t *out_view);
simcore_result_t simcore_get_shot_stats(const simcore_world_t *world, simcore_shot_stats_t *out_stats);

#endif /* SIMCORE_PROJECTILE_H */
