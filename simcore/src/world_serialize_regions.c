/* Regionen- und Geschichtsblock im Save: reines Abbild des Weltzustands. */
#include "world_internal.h"
#include "world_save_internal.h"

size_t world_region_block_size(void) {
    return SAVE_REGION_SIZE_V4;
}

size_t world_serialize_regions(const simcore_world_t *world, uint8_t *out) {
    size_t pos = 0;
    write_u32_le(out + pos, REGION_BLOCK_TAG_V4);
    pos += 4;
    write_u32_le(out + pos, REGION_BLOCK_VERSION_V4);
    pos += 4;
    write_i32_le(out + pos, world->year);
    pos += 4;
    write_u32_le(out + pos, (uint32_t)SIMCORE_MAX_REGIONS);
    pos += 4;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        const simcore_region_t *region = &world->regions[i];
        write_i32_le(out + pos, region->col);
        pos += 4;
        write_i32_le(out + pos, region->row);
        pos += 4;
        write_i32_le(out + pos, region->climate);
        pos += 4;
        write_i32_le(out + pos, region->terrain);
        pos += 4;
        write_i32_le(out + pos, region->wood);
        pos += 4;
        write_i32_le(out + pos, region->stone);
        pos += 4;
        write_i32_le(out + pos, region->ore);
        pos += 4;
        write_i32_le(out + pos, region->food);
        pos += 4;
        write_u32_le(out + pos, region->population);
        pos += 4;
        write_u32_le(out + pos, region->garrison);
        pos += 4;
        write_i32_le(out + pos, region->faction);
        pos += 4;
        write_u32_le(out + pos, region->sites);
        pos += 4;
        write_i32_le(out + pos, region->aridity);
        pos += 4;
    }
    uint32_t count = world->history_count;
    if (count > (uint32_t)SIMCORE_HISTORY_SLOTS) {
        count = (uint32_t)SIMCORE_HISTORY_SLOTS;
    }
    write_u32_le(out + pos, count);
    pos += 4;
    for (uint32_t i = 0; i < (uint32_t)SIMCORE_HISTORY_SLOTS; ++i) {
        simcore_history_t entry = { 0, 0, 0, 0 };
        if (i < count) {
            entry = world->history[i];
        }
        write_i32_le(out + pos, entry.year);
        pos += 4;
        write_i32_le(out + pos, entry.kind);
        pos += 4;
        write_i32_le(out + pos, entry.region);
        pos += 4;
        write_i32_le(out + pos, entry.faction);
        pos += 4;
    }
    return pos;
}
