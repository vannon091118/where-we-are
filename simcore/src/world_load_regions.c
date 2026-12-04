/* Regionen- und Geschichtsblock laden: dieselbe Datenwahrheit wie das Spiel. */
#include "world_load_regions.h"

#include "world_save_internal.h"

simcore_result_t world_load_tail(simcore_world_t *world, const uint8_t *buffer,
                                const simcore_blocks_t *blocks) {
    world_load_wear(world, buffer, blocks);
    simcore_result_t status = world_load_cargo(world, buffer, blocks);
    if (status != SIMCORE_OK) {
        return status;
    }
    return world_load_regions(world, buffer, blocks);
}

simcore_result_t world_load_regions(simcore_world_t *world, const uint8_t *buffer,
                                   const simcore_blocks_t *blocks) {
    if (!blocks->has_regions) {
        return SIMCORE_OK;
    }
    const uint8_t *head = buffer + blocks->regions_offset;
    size_t pos = 8;
    /* RGN3 traegt die grosse Chronik, RGN2 die alten zwoelf Zeilen. Beide
       werden gelesen; die Zahl der Zeilen haengt an der Blockfassung. */
    uint32_t history_slots = (uint32_t)HISTORY_SLOTS_V1;
    uint32_t record_size = REGION_RECORD_SIZE;
    if (blocks->has_year) {
        uint32_t block_version = read_u32_le(head + 4);
        if (block_version == REGION_BLOCK_VERSION_V4) {
            history_slots = (uint32_t)SIMCORE_HISTORY_SLOTS;
            record_size = REGION_RECORD_SIZE_V4;
        } else if (block_version == REGION_BLOCK_VERSION) {
            history_slots = (uint32_t)SIMCORE_HISTORY_SLOTS;
        } else if (block_version != REGION_BLOCK_VERSION_V2) {
            return SIMCORE_ERR_SAVE_CORRUPT;
        }
        world->year = read_i32_le(head + 8);
        if (world->year < 0 || world->year > SIMCORE_LONGTERM_MAX_YEARS) {
            return SIMCORE_ERR_SAVE_CORRUPT;
        }
        pos = 16;
    }
    if (read_u32_le(head + pos - 4) != (uint32_t)SIMCORE_MAX_REGIONS) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_t region = world->regions[i];
        region.col = read_i32_le(head + pos);
        pos += 4;
        region.row = read_i32_le(head + pos);
        pos += 4;
        region.climate = read_i32_le(head + pos);
        pos += 4;
        region.terrain = read_i32_le(head + pos);
        pos += 4;
        region.wood = read_i32_le(head + pos);
        pos += 4;
        region.stone = read_i32_le(head + pos);
        pos += 4;
        region.ore = read_i32_le(head + pos);
        pos += 4;
        region.food = read_i32_le(head + pos);
        pos += 4;
        region.population = read_u32_le(head + pos);
        pos += 4;
        region.garrison = read_u32_le(head + pos);
        pos += 4;
        int32_t faction = read_i32_le(head + pos);
        pos += 4;
        region.sites = read_u32_le(head + pos);
        pos += 4;
        /* Vor Version 16 steht hier nichts; dann gilt der Wert aus dem Seed. */
        if (record_size == REGION_RECORD_SIZE_V4) {
            region.aridity = read_i32_le(head + pos);
            pos += 4;
            if (region.aridity < 0 || region.aridity > 100000) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
        }
        if (region.population > 1000000u || region.garrison > 1000000u
            || region.sites > 1000000u || faction < -1 || faction >= 64) {
            return SIMCORE_ERR_SAVE_CORRUPT;
        }
        region.faction = faction;
        world->regions[i] = region;
    }
    uint32_t count = read_u32_le(head + pos);
    pos += 4;
    if (count > history_slots) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }
    world->history_count = count;
    for (uint32_t i = 0; i < count; ++i) {
        world->history[i].year = read_i32_le(head + pos);
        pos += 4;
        world->history[i].kind = read_i32_le(head + pos);
        pos += 4;
        world->history[i].region = read_i32_le(head + pos);
        pos += 4;
        world->history[i].faction = read_i32_le(head + pos);
        pos += 4;
    }
    return SIMCORE_OK;
}
