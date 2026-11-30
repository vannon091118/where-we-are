/* M6.4: Ware am Träger. Pickup bucht aus der Quelle, Dropoff in das Ziel;
   ohne beide Buchungen bewegt sich kein Gut. Cargo ist optional im Save. */
#include "world_internal.h"

#include <string.h>

static simcore_cargo_t *cargo_slot(simcore_world_t *world, uint32_t citizen_id) {
    for (uint32_t i = 0; i < SIMCORE_MAX_CITIZENS; ++i) {
        if (world->cargo[i].amount > 0) {
            if (world->cargo[i].citizen_id == citizen_id) return &world->cargo[i];
            continue;
        }
        return &world->cargo[i];
    }
    return NULL;
}

static const simcore_cargo_t *cargo_find(const simcore_world_t *world,
                                         uint32_t citizen_id) {
    for (uint32_t i = 0; i < SIMCORE_MAX_CITIZENS; ++i) {
        if (world->cargo[i].amount > 0
            && world->cargo[i].citizen_id == citizen_id) {
            return &world->cargo[i];
        }
    }
    return NULL;
}

static int64_t cargo_capacity(const simcore_citizen_t *citizen) {
    int64_t capacity = citizen->strength_milli / 10000;
    return capacity > 0 ? capacity : 1;
}

int world_has_cargo(const simcore_world_t *world) {
    for (uint32_t i = 0; i < SIMCORE_MAX_CITIZENS; ++i) {
        if (world->cargo[i].amount > 0) return 1;
    }
    return 0;
}

static uint32_t cargo_count(const simcore_world_t *world) {
    uint32_t count = 0;
    for (uint32_t i = 0; i < SIMCORE_MAX_CITIZENS; ++i) {
        if (world->cargo[i].amount > 0) ++count;
    }
    return count;
}

size_t world_cargo_block_size(const simcore_world_t *world) {
    uint32_t count = cargo_count(world);
    return count > 0 ? (size_t)CARGO_BLOCK_HEAD
        + (size_t)count * (size_t)CARGO_RECORD_SIZE : 0;
}

size_t serialize_cargo(const simcore_world_t *world, uint8_t *out) {
    size_t pos = 0;
    write_u32_le(out + pos, CARGO_BLOCK_TAG);
    pos += 4;
    uint32_t count = cargo_count(world);
    for (uint32_t i = 0; i < SIMCORE_MAX_CITIZENS; ++i) {
        if (world->cargo[i].amount <= 0) continue;
        write_u32_le(out + pos, world->cargo[i].citizen_id);
        pos += 4;
        write_i32_le(out + pos, world->cargo[i].resource);
        pos += 4;
        write_i64_le(out + pos, world->cargo[i].amount);
        pos += 8;
    }
    write_u32_le(out + pos, count);
    pos += 4;
    return pos;
}

simcore_result_t world_load_cargo(simcore_world_t *world, const uint8_t *buffer,
                                  const simcore_blocks_t *blocks) {
    memset(world->cargo, 0, sizeof(world->cargo));
    if (!blocks->has_cargo) return SIMCORE_OK;
    size_t pos = blocks->cargo_offset + 4;
    uint32_t count = read_u32_le(buffer + blocks->cargo_offset
                                 + blocks->cargo_size - 4);
    if (count > SIMCORE_MAX_CITIZENS) return SIMCORE_ERR_SAVE_CORRUPT;
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t id = read_u32_le(buffer + pos);
        int32_t resource = read_i32_le(buffer + pos + 4);
        int64_t amount = read_i64_le(buffer + pos + 8);
        pos += CARGO_RECORD_SIZE;
        if (id == 0 || resource < 0 || resource >= SIMCORE_RES_COUNT
            || amount <= 0 || !find_citizen(world, id)
            || cargo_find(world, id)) {
            return SIMCORE_ERR_SAVE_CORRUPT;
        }
        world->cargo[i].citizen_id = id;
        world->cargo[i].resource = resource;
        world->cargo[i].amount = amount;
    }
    return SIMCORE_OK;
}

simcore_result_t simcore_transport_pickup(simcore_world_t *world,
                                          uint32_t citizen_id, uint32_t site_id,
                                          int32_t resource, int64_t amount,
                                          int64_t *out_loaded) {
    if (!out_loaded) return SIMCORE_ERR_INVALID_ARG;
    *out_loaded = 0;
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) return ready;
    if (amount <= 0 || !valid_resource(resource)) return SIMCORE_ERR_INVALID_ARG;
    simcore_citizen_t *citizen = find_citizen(world, citizen_id);
    if (!citizen) return SIMCORE_ERR_CITIZEN_NOT_FOUND;
    simcore_site_t *site = find_site(world, site_id);
    if (!site) return SIMCORE_ERR_SITE_NOT_FOUND;
    simcore_cargo_t *slot = cargo_slot(world, citizen_id);
    if (!slot) return SIMCORE_ERR_OVERFLOW;
    int64_t carried = slot->amount;
    if (carried > 0 && slot->resource != resource) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (carried + amount > cargo_capacity(citizen)) return SIMCORE_ERR_TOO_HEAVY;
    if (site->lots[resource] < amount) return SIMCORE_ERR_INSUFFICIENT_RESOURCE;
    site->lots[resource] -= amount;
    slot->citizen_id = citizen_id;
    slot->resource = resource;
    slot->amount += amount;
    *out_loaded = amount;
    return SIMCORE_OK;
}

simcore_result_t simcore_transport_dropoff(simcore_world_t *world,
                                           uint32_t citizen_id, uint32_t site_id,
                                           int64_t *out_dropped) {
    if (!out_dropped) return SIMCORE_ERR_INVALID_ARG;
    *out_dropped = 0;
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) return ready;
    simcore_cargo_t *slot = cargo_slot(world, citizen_id);
    if (!slot || slot->amount <= 0) return SIMCORE_ERR_INVALID_ARG;
    simcore_site_t *site = find_site(world, site_id);
    if (!site) return SIMCORE_ERR_SITE_NOT_FOUND;
    if (site->lots[slot->resource] > INT64_MAX - slot->amount) {
        return SIMCORE_ERR_OVERFLOW;
    }
    site->lots[slot->resource] += slot->amount;
    *out_dropped = slot->amount;
    slot->amount = 0;
    slot->resource = -1;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_cargo(const simcore_world_t *world,
                                   uint32_t citizen_id, int32_t *out_resource,
                                   int64_t *out_amount, int64_t *out_capacity) {
    if (!out_resource || !out_amount || !out_capacity) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) return ready;
    const simcore_citizen_t *citizen = NULL;
    for (uint32_t i = 0; i < world->citizen_count; ++i) {
        if (world->citizens[i].id == citizen_id) {
            citizen = &world->citizens[i];
            break;
        }
    }
    if (!citizen) return SIMCORE_ERR_CITIZEN_NOT_FOUND;
    const simcore_cargo_t *slot = cargo_find(world, citizen_id);
    *out_resource = slot ? slot->resource : -1;
    *out_amount = slot ? slot->amount : 0;
    *out_capacity = cargo_capacity(citizen);
    return SIMCORE_OK;
}
