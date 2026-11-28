/* Feldkarte als Kern-View: Maße, Version, Anker, Zellen und Digest.
   Anzeigen lesen diese Werte; sie rechnen keine Karte nach. */
#include "world_internal.h"

simcore_result_t simcore_get_field_terrain(const simcore_world_t *world,
                                           simcore_field_view_t *out_view) {
    if (!out_view) return SIMCORE_ERR_INVALID_ARG;
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) return ready;
    out_view->width = SIMCORE_REGION_FIELD_COLS;
    out_view->height = SIMCORE_REGION_FIELD_ROWS;
    out_view->version = (int32_t)world->terrain_version;
    out_view->settlement_x = world->terrain_anchor_x;
    out_view->settlement_y = world->terrain_anchor_y;
    out_view->cell_count = SIMCORE_REGION_FIELD_COLS * SIMCORE_REGION_FIELD_ROWS;
    out_view->cells = &world->terrain[0][0];
    return SIMCORE_OK;
}

simcore_result_t simcore_get_field_cell(const simcore_world_t *world,
                                        int32_t col, int32_t row, uint8_t *out_cell) {
    if (!out_cell) return SIMCORE_ERR_INVALID_ARG;
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) return ready;
    if (col < 0 || row < 0 || col >= SIMCORE_REGION_FIELD_COLS
        || row >= SIMCORE_REGION_FIELD_ROWS) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    *out_cell = world->terrain[row][col];
    return SIMCORE_OK;
}

simcore_result_t simcore_get_terrain_digest(const simcore_world_t *world,
                                            uint8_t out_hash[32]) {
    if (!out_hash) return SIMCORE_ERR_INVALID_ARG;
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) return ready;
    return simcore_sha256(&world->terrain[0][0], sizeof(world->terrain), out_hash);
}
