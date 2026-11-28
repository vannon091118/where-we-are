/* Gesättigte Welt für Messung und Regressionsschutz.

   Alle Stätten (SIMCORE_MAX_SITES) und alle Bürger (SIMCORE_MAX_CITIZENS),
   feste Zahlen und keine Zufallszahl: derselbe Seed ergibt denselben Stand und
   denselben Hash. Benchmark und Test teilen sich diesen Aufbau, damit beide
   wirklich dieselbe Last messen beziehungsweise prüfen. */
#ifndef SIMCORE_SATURATED_WORLD_H
#define SIMCORE_SATURATED_WORLD_H

#include "simcore.h"

#include <string.h>

#define SAT_STORE_ID 1
#define SAT_TREE_FIRST 2
#define SAT_TREE_COUNT 16
#define SAT_BUSH_FIRST (SAT_TREE_FIRST + SAT_TREE_COUNT)
#define SAT_BUSH_COUNT (SIMCORE_MAX_SITES - SAT_BUSH_FIRST + 1)
#define SAT_CITIZENS SIMCORE_MAX_CITIZENS

/* Tagesration für die volle Bürgerzahl, sonst verhungert die Messung.
   Der Vorrat deckt die ganze Messstrecke: je Person und Tag bis zu zwei
   Mahlzeiten zu 1750, dazu Puffer. Ohne diesen Vorrat sterben unter der
   Todesregel alle Personen und die Messung liefe ins Leere. */
#define SAT_FOOD_PER_DAY (SAT_CITIZENS * 875)
#define SAT_FOOD_STOCK (SAT_FOOD_PER_DAY * 400)

static inline int sat_dispatch(simcore_world_t *world, int command, int arg1, int arg2,
                               int arg3, int arg4) {
    simcore_command_t_payload payload = { command, arg1, arg2, arg3, arg4 };
    return simcore_dispatch(world, &payload) == SIMCORE_OK;
}

/* Arbeit true: jede Person hängt an einem Wald, also laufen Rezept- und
   Lieferpfade. Arbeit false: dieselbe Welt ohne Arbeitsplatz, damit die
   Messung den reinen Bürgerpfad zeigt. */
static inline simcore_world_t *saturated_world(uint64_t seed, int work) {
    simcore_world_t *world = NULL;
    simcore_config_t config = {
        seed, 10, 144, SAT_FOOD_PER_DAY, SIMCORE_RES_BERRY, 875, 1000, 400, 700, 300
    };
    if (simcore_create(&world) != SIMCORE_OK) {
        return NULL;
    }
    if (simcore_init(world, &config) != SIMCORE_OK) {
        simcore_destroy(world);
        return NULL;
    }
    if (!sat_dispatch(world, SIMCORE_CMD_CREATE_SITE, SAT_STORE_ID, SIMCORE_SITE_STORE_TENT, 0, 0)) {
        simcore_destroy(world);
        return NULL;
    }
    if (!sat_dispatch(world, SIMCORE_CMD_ADD_LOT, SAT_STORE_ID, SIMCORE_RES_BERRY, SAT_FOOD_STOCK, 0)) {
        simcore_destroy(world);
        return NULL;
    }
    for (int index = 0; index < SAT_TREE_COUNT; ++index) {
        int id = SAT_TREE_FIRST + index;
        if (!sat_dispatch(world, SIMCORE_CMD_CREATE_SITE, id, SIMCORE_SITE_TREE, id * 2, 1)
            || !sat_dispatch(world, SIMCORE_CMD_ADD_LOT, id, SIMCORE_RES_BRANCH, 6000, 0)
            || !sat_dispatch(world, SIMCORE_CMD_SET_SITE_YIELD, id, SIMCORE_RES_BRANCH, 6000, 24000)) {
            simcore_destroy(world);
            return NULL;
        }
    }
    for (int index = 0; index < SAT_BUSH_COUNT; ++index) {
        int id = SAT_BUSH_FIRST + index;
        if (!sat_dispatch(world, SIMCORE_CMD_CREATE_SITE, id, SIMCORE_SITE_BUSH, id * 2, 3)
            || !sat_dispatch(world, SIMCORE_CMD_ADD_LOT, id, SIMCORE_RES_BERRY, 50000, 0)
            || !sat_dispatch(world, SIMCORE_CMD_SET_SITE_YIELD, id, SIMCORE_RES_BERRY, 50000, 50000)) {
            simcore_destroy(world);
            return NULL;
        }
    }
    for (int index = 0; index < SAT_CITIZENS; ++index) {
        int id = index + 1;
        int hunger = 120 + (index * 37) % 560;
        int rest = (index == SAT_CITIZENS - 1) ? 250 : 900 - (index * 29) % 620;
        if (!sat_dispatch(world, SIMCORE_CMD_CREATE_CITIZEN, id, hunger, rest, 0)) {
            simcore_destroy(world);
            return NULL;
        }
    }
    if (work) {
        for (int index = 0; index < SAT_CITIZENS; ++index) {
            int site = SAT_TREE_FIRST + (index % SAT_TREE_COUNT);
            if (!sat_dispatch(world, SIMCORE_CMD_ASSIGN_WORK, index + 1, site, 0, 0)) {
                simcore_destroy(world);
                return NULL;
            }
        }
    }
    return world;
}

/* Nur das Lager, keine Arbeitsstätten: dieselben Bürger, aber fast keine Sites.
   Damit lässt sich messen, ob die Stättensuche im Tickpfad überhaupt Gewicht hat. */
static inline simcore_world_t *saturated_world_store_only(uint64_t seed) {
    simcore_world_t *world = NULL;
    simcore_config_t config = {
        seed, 10, 144, SAT_FOOD_PER_DAY, SIMCORE_RES_BERRY, 875, 1000, 400, 700, 300
    };
    if (simcore_create(&world) != SIMCORE_OK) {
        return NULL;
    }
    if (simcore_init(world, &config) != SIMCORE_OK) {
        simcore_destroy(world);
        return NULL;
    }
    if (!sat_dispatch(world, SIMCORE_CMD_CREATE_SITE, SAT_STORE_ID, SIMCORE_SITE_STORE_TENT, 0, 0)
        || !sat_dispatch(world, SIMCORE_CMD_ADD_LOT, SAT_STORE_ID, SIMCORE_RES_BERRY,
                         SAT_FOOD_STOCK, 0)) {
        simcore_destroy(world);
        return NULL;
    }
    for (int index = 0; index < SAT_CITIZENS; ++index) {
        int hunger = 120 + (index * 37) % 560;
        int rest = (index == SAT_CITIZENS - 1) ? 250 : 900 - (index * 29) % 620;
        if (!sat_dispatch(world, SIMCORE_CMD_CREATE_CITIZEN, index + 1, hunger, rest, 0)) {
            simcore_destroy(world);
            return NULL;
        }
    }
    return world;
}

#endif /* SIMCORE_SATURATED_WORLD_H */
