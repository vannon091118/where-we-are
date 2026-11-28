#include "world_internal.h"

#include <string.h>

simcore_result_t simcore_save_size(const simcore_world_t *world, size_t *out_size) {
    if (!out_size) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }

    *out_size = serialized_size(world->site_count) + 8;
    return SIMCORE_OK;
}

simcore_result_t simcore_save(const simcore_world_t *world, uint8_t *buffer, size_t buffer_size) {
    if (!buffer) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }

    size_t required_size = serialized_size(world->site_count) + 8;
    if (buffer_size < required_size) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    size_t pos = serialize_world(world, buffer);
    uint8_t hash32[32];
    simcore_result_t r = simcore_sha256(buffer, pos, hash32);
    if (r != SIMCORE_OK) return SIMCORE_ERR_INVALID_ARG;
    memcpy(buffer + pos, hash32, 8);
    return SIMCORE_OK;
}

simcore_result_t simcore_load(simcore_world_t *world, const uint8_t *buffer, size_t buffer_size) {
    if (!world || !buffer) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (buffer_size < SAVE_BASE_SIZE + 8
        || read_u32_le(buffer) != SAVE_MAGIC
        || read_u32_le(buffer + 4) != SAVE_VERSION) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }

    uint64_t seed = read_u64_le(buffer + 8);
    int64_t tick = read_i64_le(buffer + 16);
    uint64_t rng_counter = read_u64_le(buffer + 24);
    uint32_t site_count = read_u32_le(buffer + 32);

    size_t expected_size = serialized_size(site_count) + 8;
    if (site_count > SIMCORE_MAX_SITES
        || buffer_size != expected_size
        || tick < 0) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }

    /* Checksum prüfen bevor Daten übernommen werden */
    uint8_t hash32[32];
    uint64_t stored_checksum = 0;
    memcpy(&stored_checksum, buffer + expected_size - 8, 8);
    simcore_result_t r = simcore_sha256(buffer, expected_size - 8, hash32);
    if (r != SIMCORE_OK) return SIMCORE_ERR_INVALID_ARG;
    uint64_t computed_checksum = 0;
    memcpy(&computed_checksum, hash32, 8);
    if (stored_checksum != computed_checksum) return SIMCORE_ERR_SAVE_CORRUPT;

    simcore_site_t sites[SIMCORE_MAX_SITES];
    memset(sites, 0, sizeof(sites));
    size_t pos = SAVE_BASE_SIZE;

    for (uint32_t i = 0; i < site_count; ++i) {
        sites[i].id = read_u32_le(buffer + pos);
        pos += 4;
        sites[i].type_id = read_u32_le(buffer + pos);
        pos += 4;
        sites[i].x = read_i32_le(buffer + pos);
        pos += 4;
        sites[i].y = read_i32_le(buffer + pos);
        pos += 4;

        if (sites[i].id == 0
            || sites[i].type_id >= SIMCORE_SITE_TYPE_COUNT
            || (i > 0 && sites[i - 1].id >= sites[i].id)) {
            return SIMCORE_ERR_SAVE_CORRUPT;
        }

        for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
            sites[i].lots[resource] = read_i64_le(buffer + pos);
            pos += 8;
            if (sites[i].lots[resource] < 0) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
        }
    }

    world->seed = seed;
    world->tick = tick;
    world->rng_counter = rng_counter;
    world->site_count = site_count;
    memcpy(world->sites, sites, (size_t)site_count * sizeof(simcore_site_t));
    world->initialized = 1;
    return SIMCORE_OK;
}
