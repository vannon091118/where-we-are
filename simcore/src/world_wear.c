/* M6.3: Wegeverschleiß je Feld. Nur ein begehbarer Trace schreibt Wear;
   die Route selbst bleibt eine reine Query. */
#include "world_internal.h"

#include <string.h>

#define WEAR_ROUTE_CAP (SIMCORE_REGION_FIELD_COLS * SIMCORE_REGION_FIELD_ROWS)

static int32_t wear_level_of(uint32_t wear) {
    if (wear >= 100) return 3;
    if (wear >= 50) return 2;
    if (wear >= 25) return 1;
    return 0;
}

int world_has_wear(const simcore_world_t *world) {
    for (int32_t row = 0; row < SIMCORE_REGION_FIELD_ROWS; ++row) {
        for (int32_t col = 0; col < SIMCORE_REGION_FIELD_COLS; ++col) {
            if (world->wear[row][col] != 0) return 1;
        }
    }
    return 0;
}

void world_load_wear(simcore_world_t *world, const uint8_t *buffer,
                     const simcore_blocks_t *blocks) {
    if (blocks->has_wear) {
        memcpy(world->wear, buffer + blocks->wear_offset + 4,
               sizeof(world->wear));
    } else {
        memset(world->wear, 0, sizeof(world->wear));
    }
}

simcore_result_t simcore_walk_trace(simcore_world_t *world,
                                    int32_t from_col, int32_t from_row,
                                    int32_t to_col, int32_t to_row,
                                    uint32_t *out_count) {
    if (!out_count) return SIMCORE_ERR_INVALID_ARG;
    *out_count = 0;
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) return ready;
    int32_t cols[WEAR_ROUTE_CAP];
    int32_t rows[WEAR_ROUTE_CAP];
    uint32_t count = 0;
    simcore_result_t route = simcore_walk_route(
        world, from_col, from_row, to_col, to_row, cols, rows,
        WEAR_ROUTE_CAP, &count);
    if (route != SIMCORE_OK) return route;
    for (uint32_t i = 0; i < count; ++i) {
        uint8_t *wear = &world->wear[rows[i]][cols[i]];
        if (*wear < 255u) *wear = (uint8_t)(*wear + 1u);
    }
    *out_count = count;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_wear(const simcore_world_t *world, int32_t col,
                                  int32_t row, uint32_t *out_wear,
                                  int32_t *out_level) {
    if (!out_wear || !out_level) return SIMCORE_ERR_INVALID_ARG;
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) return ready;
    if (col < 0 || row < 0 || col >= SIMCORE_REGION_FIELD_COLS
        || row >= SIMCORE_REGION_FIELD_ROWS) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    uint32_t wear = world->wear[row][col];
    *out_wear = wear;
    *out_level = wear_level_of(wear);
    return SIMCORE_OK;
}

simcore_result_t simcore_walk_cost(const simcore_world_t *world,
                                   int32_t from_col, int32_t from_row,
                                   int32_t to_col, int32_t to_row,
                                   uint32_t *out_cost) {
    if (!out_cost) return SIMCORE_ERR_INVALID_ARG;
    *out_cost = 0;
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) return ready;
    int32_t cols[WEAR_ROUTE_CAP];
    int32_t rows[WEAR_ROUTE_CAP];
    uint32_t count = 0;
    simcore_result_t route = simcore_walk_route(
        world, from_col, from_row, to_col, to_row, cols, rows,
        WEAR_ROUTE_CAP, &count);
    if (route != SIMCORE_OK) return route;
    uint32_t cost = 0;
    for (uint32_t i = 0; i < count; ++i) {
        int32_t level = wear_level_of(world->wear[rows[i]][cols[i]]);
        cost += (uint32_t)(4 - level);
    }
    *out_cost = cost;
    return SIMCORE_OK;
}
