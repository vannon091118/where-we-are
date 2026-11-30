/* Draw-Liste aus dem Weltzustand: Staetten als Ebene 1, Personen als Ebene 2.

   Kein Gelaende: der Kern kennt keine Kacheln. Die Liste ist reine Lesart und
   aendert keinen Zustand; zweimal aufgerufen liefert sie dasselbe. */
#include "simcore_draw.h"

#include <stddef.h>

static uint32_t actor_frame(int32_t action) {
    if (action == SIMCORE_CITIZEN_EATING) {
        return SIMCORE_DRAW_FRAME_EAT;
    }
    if (action == SIMCORE_CITIZEN_RESTING) {
        return SIMCORE_DRAW_FRAME_REST;
    }
    if (action == SIMCORE_CITIZEN_WORK) {
        return SIMCORE_DRAW_FRAME_WORK;
    }
    return SIMCORE_DRAW_FRAME_IDLE;
}

static int entry_before(const simcore_draw_entry_t *left, const simcore_draw_entry_t *right) {
    if (left->y != right->y) {
        return left->y < right->y;
    }
    if (left->x != right->x) {
        return left->x < right->x;
    }
    if (left->layer != right->layer) {
        return left->layer < right->layer;
    }
    return left->id <= right->id;
}

/* Malreihenfolge: Einsortieren ist bei hoechstens 256 Eintraegen schneller als
   jeder Bibliotheksaufruf und haelt die Ordnung bei gleichen Schluesseln stabil. */
static void sort_entries(simcore_draw_entry_t *rows, uint32_t count) {
    for (uint32_t i = 1; i < count; i += 1u) {
        simcore_draw_entry_t item = rows[i];
        uint32_t j = i;
        while (j > 0u && !entry_before(&rows[j - 1u], &item)) {
            rows[j] = rows[j - 1u];
            j -= 1u;
        }
        rows[j] = item;
    }
}

static uint32_t site_entries(const simcore_world_t *world, simcore_draw_entry_t *out, uint32_t cap) {
    uint32_t count = 0;
    uint32_t sites = 0;
    if (simcore_get_site_count(world, &sites) != SIMCORE_OK) {
        return 0;
    }
    for (uint32_t id = 1; id <= sites && count < cap; id += 1u) {
        uint32_t type = 0;
        int32_t x = 0;
        int32_t y = 0;
        if (simcore_get_site_info(world, id, &type, &x, &y) != SIMCORE_OK) {
            continue;
        }
        out[count].id = id;
        out[count].x = x;
        out[count].y = y;
        out[count].frame = type;
        out[count].layer = SIMCORE_DRAW_LAYER_SITE;
        count += 1u;
    }
    return count;
}

/* Offsets je Person sind fest: sie haengen an der Id, nicht an der Uhr. Damit
   steht dieselbe Person in Kern und Preview auf demselben Feld. */
static int32_t actor_x(uint32_t id, int32_t site_x) {
    return site_x + (int32_t)(id % 3u) - 1;
}

static int32_t actor_y(uint32_t id, int32_t site_y) {
    return site_y + (int32_t)((id / 3u) % 2u);
}

static uint32_t actor_entries(const simcore_world_t *world, simcore_draw_entry_t *out,
                              uint32_t start, uint32_t cap) {
    uint32_t count = start;
    uint32_t citizens = 0;
    if (simcore_get_citizen_count(world, &citizens) != SIMCORE_OK) {
        return count;
    }
    for (uint32_t index = 0; index < citizens && count < cap; index += 1u) {
        simcore_citizen_view_t view;
        if (simcore_get_citizen(world, index, &view) != SIMCORE_OK || view.workplace == 0u) {
            continue;
        }
        uint32_t type = 0;
        int32_t site_x = 0;
        int32_t site_y = 0;
        if (simcore_get_site_info(world, view.workplace, &type, &site_x, &site_y) != SIMCORE_OK) {
            continue;
        }
        out[count].id = view.id;
        out[count].x = actor_x(view.id, site_x);
        out[count].y = actor_y(view.id, site_y);
        out[count].frame = actor_frame(view.action);
        out[count].layer = SIMCORE_DRAW_LAYER_ACTOR;
        count += 1u;
    }
    return count;
}

uint32_t simcore_draw_list(const simcore_world_t *world, simcore_draw_entry_t *out, uint32_t cap) {
    if (world == NULL || out == NULL || cap == 0u) {
        return 0;
    }
    uint32_t count = site_entries(world, out, cap);
    count = actor_entries(world, out, count, cap);
    sort_entries(out, count);
    return count;
}
