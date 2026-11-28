/* Platzierung der Feldkarte: Site-Spanne, Footprint-Pruefung und Stempel.
   Diese Regeln gehoeren dem Kern; der Host liest nur die Karte. */
#include "world_internal.h"

void world_site_span(uint32_t site_type_id, int32_t *out_w, int32_t *out_h) {
    int32_t w = 1;
    int32_t h = 1;
    if (site_type_id == (uint32_t)SIMCORE_SITE_STORE_TENT
        || site_type_id == (uint32_t)SIMCORE_SITE_FIELD) {
        w = 2;
        h = 2;
    } else if (site_type_id == (uint32_t)SIMCORE_SITE_FORGE) {
        w = 3;
        h = 3;
    } else if (site_type_id == (uint32_t)SIMCORE_SITE_ENGINEERING_SHOP) {
        w = 4;
        h = 3;
    }
    if (out_w) *out_w = w;
    if (out_h) *out_h = h;
}

simcore_result_t world_validate_site_footprint(const simcore_world_t *world,
                                               int32_t x, int32_t y,
                                               int32_t w, int32_t h) {
    if (!world || x < 0 || y < 0 || w <= 0 || h <= 0
        || x + w > SIMCORE_REGION_FIELD_COLS
        || y + h > SIMCORE_REGION_FIELD_ROWS) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    for (uint32_t i = 0; i < world->site_count; ++i) {
        int32_t ow = 0;
        int32_t oh = 0;
        world_site_span(world->sites[i].type_id, &ow, &oh);
        const simcore_site_t *site = &world->sites[i];
        if (x < site->x + ow && site->x < x + w
            && y < site->y + oh && site->y < y + h) {
            return SIMCORE_ERR_SITE_BLOCKED;
        }
    }
    return SIMCORE_OK;
}

void world_terrain_stamp_site(simcore_world_t *world, int32_t x, int32_t y,
                              int32_t w, int32_t h) {
    for (int32_t row = y - 1; row <= y + h; ++row) {
        for (int32_t col = x - 1; col <= x + w; ++col) {
            if (col < 0 || row < 0 || col >= SIMCORE_REGION_FIELD_COLS
                || row >= SIMCORE_REGION_FIELD_ROWS) {
                continue;
            }
            uint8_t type = world->terrain[row][col];
            int footprint = col >= x && col < x + w && row >= y && row < y + h;
            if (footprint || (type != SIMCORE_FIELD_WATER_DEEP
                              && type != SIMCORE_FIELD_WATER_SHALLOW)) {
                if (type != SIMCORE_FIELD_MOUNTAIN
                    && type != SIMCORE_FIELD_CLIFF_N && type != SIMCORE_FIELD_CLIFF_E
                    && type != SIMCORE_FIELD_CLIFF_S && type != SIMCORE_FIELD_CLIFF_W) {
                    world->terrain[row][col] = SIMCORE_FIELD_CLEAR;
                }
            }
        }
    }
}
