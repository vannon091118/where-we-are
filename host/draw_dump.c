/* --dump-draw: feste Pruefwelt, ein Ticklauf, eine JSON-Zeile.

   Die Welt ist bewusst klein und haengt nur am Seed und an den Tickzahlen:
   vier Staetten mit einem Vorrat, fuenf Personen mit Arbeitsplatz. Damit ist
   die Ausgabe reproduzierbar, und die Preview kann dieselbe Entscheidung aus
   scene.js nachrechnen. */
#include "draw_dump.h"

#include <stdio.h>

#include "simcore.h"
#include "simcore_draw.h"

#define DRAW_SEED 20261128u
#define DRAW_TICKS 432
#define DRAW_CITIZENS 5u

static int draw_dispatch(simcore_world_t *world, simcore_command_t_payload cmd) {
    return simcore_dispatch(world, &cmd) == SIMCORE_OK ? 0 : 1;
}

static int draw_build_sites(simcore_world_t *world) {
    const struct {
        uint32_t id;
        uint32_t type;
        int32_t x;
        int32_t y;
    } sites[] = {
        { 1u, 1u, 4, 3 }, { 2u, 2u, 6, 3 }, { 3u, 8u, 8, 4 }, { 4u, 3u, 5, 6 },
    };
    for (size_t i = 0; i < sizeof(sites) / sizeof(sites[0]); i += 1u) {
        simcore_command_t_payload create = { SIMCORE_CMD_CREATE_SITE, sites[i].id,
                                             sites[i].type, sites[i].x, sites[i].y };
        if (draw_dispatch(world, create)) {
            return 1;
        }
    }
    simcore_command_t_payload stock = { SIMCORE_CMD_ADD_LOT, 3u, SIMCORE_RES_BERRY, 400000, 0 };
    return draw_dispatch(world, stock);
}

static int draw_build_people(simcore_world_t *world) {
    for (uint32_t id = 1u; id <= DRAW_CITIZENS; id += 1u) {
        simcore_command_t_payload person = { SIMCORE_CMD_CREATE_CITIZEN, id, 750, 1000, 0 };
        if (draw_dispatch(world, person)) {
            return 1;
        }
        simcore_command_t_payload work = { SIMCORE_CMD_ASSIGN_WORK, id,
                                           1u + (id % 2u), 0, 0 };
        if (draw_dispatch(world, work)) {
            return 1;
        }
    }
    return 0;
}

static int draw_build_world(simcore_world_t **out) {
    simcore_world_t *world = NULL;
    if (simcore_create(&world) != SIMCORE_OK) {
        return 1;
    }
    simcore_config_t config = { DRAW_SEED, 10, 144, 42000, SIMCORE_RES_BERRY, 875,
                                1000, 400, 700, 300 };
    if (simcore_init(world, &config) != SIMCORE_OK || draw_build_sites(world)
        || draw_build_people(world) || simcore_tick(world, DRAW_TICKS) != SIMCORE_OK) {
        simcore_destroy(world);
        return 1;
    }
    *out = world;
    return 0;
}

/* Snapshot und Entscheidungen stehen in einer Zeile: was die Preview nachrechnet,
   ist genau der Zustand, aus dem der Kern die Liste gezogen hat. */
static void draw_emit(const simcore_world_t *world) {
    simcore_draw_entry_t rows[SIMCORE_DRAW_MAX];
    uint32_t count = simcore_draw_list(world, rows, SIMCORE_DRAW_MAX);
    printf("{\"seed\":%u,\"tick\":%d,\"entries\":[", DRAW_SEED, DRAW_TICKS);
    for (uint32_t i = 0; i < count; i += 1u) {
        printf("%s{\"id\":%u,\"x\":%d,\"y\":%d,\"frame\":%u,\"layer\":%u}",
               i ? "," : "", rows[i].id, rows[i].x, rows[i].y, rows[i].frame, rows[i].layer);
    }
    printf("],\"sites\":[");
    uint32_t sites = 0;
    simcore_get_site_count(world, &sites);
    for (uint32_t id = 1u, first = 1u; id <= sites; id += 1u) {
        uint32_t type = 0;
        int32_t x = 0;
        int32_t y = 0;
        if (simcore_get_site_info(world, id, &type, &x, &y) != SIMCORE_OK) {
            continue;
        }
        printf("%s{\"id\":%u,\"type\":%u,\"x\":%d,\"y\":%d}", first ? "" : ",", id, type, x, y);
        first = 0u;
    }
    printf("],\"actors\":[");
    uint32_t citizens = 0;
    simcore_get_citizen_count(world, &citizens);
    for (uint32_t index = 0u; index < citizens; index += 1u) {
        simcore_citizen_view_t view;
        if (simcore_get_citizen(world, index, &view) != SIMCORE_OK) {
            continue;
        }
        printf("%s{\"id\":%u,\"action\":%d,\"workplace\":%u}", index ? "," : "",
               view.id, view.action, view.workplace);
    }
    printf("]}\n");
}

int host_run_dump_draw(void) {
    simcore_world_t *world = NULL;
    if (draw_build_world(&world) != 0) {
        fprintf(stderr, "BLOCK: Pruefwelt fuer --dump-draw nicht baubar\n");
        return 1;
    }
    draw_emit(world);
    simcore_destroy(world);
    return 0;
}
