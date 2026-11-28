/* Feldblock eines Saves lesen. Version 13 traegt die Karte; aeltere Staende
   erzeugen sie nach dem Laden aus dem Seed. Die Pruefung bleibt hier, damit
   world_load.c nur noch den Ablauf liest. */
#include "world_internal.h"

#include <string.h>

simcore_result_t world_load_field_block(const uint8_t *buffer, size_t *position,
                                        uint32_t version,
                                        uint8_t terrain[SIMCORE_REGION_FIELD_ROWS]
                                                      [SIMCORE_REGION_FIELD_COLS],
                                        uint32_t *out_version,
                                        int32_t *out_anchor_x,
                                        int32_t *out_anchor_y) {
    size_t pos = *position;
    uint32_t terrain_version = SIMCORE_FIELD_VERSION;
    int32_t terrain_anchor_x = SIMCORE_FIELD_SETTLEMENT_X;
    int32_t terrain_anchor_y = SIMCORE_FIELD_SETTLEMENT_Y;
    memset(terrain, 0, sizeof(((simcore_world_t *)0)->terrain));
    /* Feldkarte ab Version 13. Sie steht als fester Block hinter dem Weltblock;
       Version 12 und älter erzeugen sie nach dem Laden aus dem Seed. */
    if (version == SAVE_VERSION) {
    if (read_u32_le(buffer + pos) != FIELD_BLOCK_TAG) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }
    pos += 4;
    terrain_version = read_u32_le(buffer + pos);
    pos += 4;
    int32_t width = read_i32_le(buffer + pos);
    pos += 4;
    int32_t height = read_i32_le(buffer + pos);
    pos += 4;
    terrain_anchor_x = read_i32_le(buffer + pos);
    pos += 4;
    terrain_anchor_y = read_i32_le(buffer + pos);
    pos += 4;
    if (terrain_version != SIMCORE_FIELD_VERSION
        || width != SIMCORE_REGION_FIELD_COLS
        || height != SIMCORE_REGION_FIELD_ROWS
        || terrain_anchor_x < 0 || terrain_anchor_x >= width
        || terrain_anchor_y < 0 || terrain_anchor_y >= height) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }
    const size_t field_bytes = (size_t)SIMCORE_REGION_FIELD_COLS
        * (size_t)SIMCORE_REGION_FIELD_ROWS;
    memcpy(terrain, buffer + pos, field_bytes);
    pos += field_bytes;
    for (int32_t y = 0; y < SIMCORE_REGION_FIELD_ROWS; ++y) {
        for (int32_t x = 0; x < SIMCORE_REGION_FIELD_COLS; ++x) {
            if (terrain[y][x] >= SIMCORE_FIELD_COUNT) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
        }
    }
}

    *position = pos;
    *out_version = terrain_version;
    *out_anchor_x = terrain_anchor_x;
    *out_anchor_y = terrain_anchor_y;
    return SIMCORE_OK;
}
