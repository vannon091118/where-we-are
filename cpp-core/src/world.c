#include "simcore.h"

#include <stdlib.h>
#include <string.h>

/* -------------------------------------------------------------
 * Interne Weltstruktur. Nicht Teil der oeffentlichen ABI.
 * ------------------------------------------------------------- */

struct simcore_world {
    int           initialized;
    uint64_t      seed;
    uint64_t      rng_counter;
    int64_t       tick;
    int64_t       resources[SIMCORE_RES_COUNT];
};

/* -------------------------------------------------------------
 * Deterministischer RNG: SHA-256(seed || counter) -> 64 Bit.
 * Kein globaler Zustand, kein std::random, keine Hash-Iteration.
 * D-29 konform.
 * ------------------------------------------------------------- */

static uint64_t world_rng_next(simcore_world_t *w) {
    uint8_t input[16];
    uint8_t hash[32];
    memcpy(input, &w->seed, 8);
    memcpy(input + 8, &w->rng_counter, 8);
    w->rng_counter++;
    simcore_result_t r = simcore_sha256(input, sizeof(input), hash);
    if (r != SIMCORE_OK) return 0;
    uint64_t v;
    memcpy(&v, hash, 8);
    return v;
}

/* -------------------------------------------------------------
 * Canonical Hash: SHA-256 ueber den gesamten Weltzustand.
 * Gleicher Seed + gleiche Commands => identischer Hash.
 * ------------------------------------------------------------- */

static simcore_result_t world_compute_hash(const simcore_world_t *w, uint8_t out_hash[32]) {
    uint8_t buf[64];
    size_t pos = 0;
    memcpy(buf + pos, &w->seed, 8); pos += 8;
    memcpy(buf + pos, &w->tick, 8); pos += 8;
    for (int i = 0; i < SIMCORE_RES_COUNT; i++) {
        memcpy(buf + pos, &w->resources[i], 8); pos += 8;
    }
    memcpy(buf + pos, &w->rng_counter, 8); pos += 8;
    memset(buf + pos, 0, sizeof(buf) - pos);
    simcore_result_t r = simcore_sha256(buf, sizeof(buf), out_hash);
    if (r != SIMCORE_OK) return r;
    return SIMCORE_OK;
}

/* -------------------------------------------------------------
 * Lebenszyklus
 * ------------------------------------------------------------- */

simcore_result_t simcore_create(simcore_world_t **out_world) {
    if (!out_world) return SIMCORE_ERR_INVALID_ARG;
    *out_world = NULL;
    simcore_world_t *w = (simcore_world_t *)calloc(1, sizeof(simcore_world_t));
    if (!w) return SIMCORE_ERR_OUT_OF_MEMORY;
    *out_world = w;
    return SIMCORE_OK;
}

simcore_result_t simcore_destroy(simcore_world_t *world) {
    free(world);
    return SIMCORE_OK;
}

simcore_result_t simcore_init(simcore_world_t *world, const simcore_config_t *cfg) {
    if (!world || !cfg) return SIMCORE_ERR_INVALID_ARG;
    if (world->initialized) return SIMCORE_ERR_ALREADY_INITIALIZED;
    world->seed = cfg->seed;
    world->rng_counter = 0;
    world->tick = 0;
    for (int i = 0; i < SIMCORE_RES_COUNT; i++)
        world->resources[i] = 0;
    world->initialized = 1;
    return SIMCORE_OK;
}

/* -------------------------------------------------------------
 * Commands
 * ------------------------------------------------------------- */

simcore_result_t simcore_dispatch(simcore_world_t *world, const simcore_command_t_payload *cmd) {
    if (!world || !cmd) return SIMCORE_ERR_INVALID_ARG;
    if (!world->initialized && cmd->cmd != SIMCORE_CMD_INIT_WORLD)
        return SIMCORE_ERR_NOT_INITIALIZED;

    switch (cmd->cmd) {
    case SIMCORE_CMD_INIT_WORLD:
        if (world->initialized) return SIMCORE_ERR_ALREADY_INITIALIZED;
        world->seed = (uint64_t)cmd->arg1;
        world->rng_counter = 0;
        world->tick = 0;
        for (int i = 0; i < SIMCORE_RES_COUNT; i++)
            world->resources[i] = 0;
        world->initialized = 1;
        return SIMCORE_OK;

    case SIMCORE_CMD_ADD_RESOURCE: {
        int idx = (int)cmd->arg1;
        if (idx < 0 || idx >= SIMCORE_RES_COUNT) return SIMCORE_ERR_INVALID_ARG;
        if (cmd->arg2 < 0) return SIMCORE_ERR_INVALID_ARG;
        world->resources[idx] += cmd->arg2;
        return SIMCORE_OK;
    }

    case SIMCORE_CMD_CONSUME_RESOURCE: {
        int idx = (int)cmd->arg1;
        if (idx < 0 || idx >= SIMCORE_RES_COUNT) return SIMCORE_ERR_INVALID_ARG;
        if (cmd->arg2 < 0) return SIMCORE_ERR_INVALID_ARG;
        if (world->resources[idx] < cmd->arg2) return SIMCORE_ERR_INVALID_ARG;
        world->resources[idx] -= cmd->arg2;
        return SIMCORE_OK;
    }

    case SIMCORE_CMD_TICK: {
        int32_t count = (int32_t)cmd->arg1;
        if (count < 1) return SIMCORE_ERR_INVALID_ARG;
        world->tick += count;
        if (world->resources[SIMCORE_RES_FOOD] > 0) {
            int64_t consume = count < world->resources[SIMCORE_RES_FOOD] ?
                              count : world->resources[SIMCORE_RES_FOOD];
            world->resources[SIMCORE_RES_FOOD] -= consume;
        }
        (void)world_rng_next(world);
        return SIMCORE_OK;
    }

    case SIMCORE_CMD_SET_SEED:
        world->seed = (uint64_t)cmd->arg1;
        world->rng_counter = 0;
        return SIMCORE_OK;

    default:
        return SIMCORE_ERR_INVALID_ARG;
    }
}

simcore_result_t simcore_tick(simcore_world_t *world, int32_t count) {
    simcore_command_t_payload cmd;
    cmd.cmd = SIMCORE_CMD_TICK;
    cmd.arg1 = count;
    cmd.arg2 = 0;
    cmd.arg3 = 0;
    return simcore_dispatch(world, &cmd);
}

/* -------------------------------------------------------------
 * Abfrage
 * ------------------------------------------------------------- */

simcore_result_t simcore_get_tick(const simcore_world_t *world, int64_t *out_tick) {
    if (!world || !out_tick) return SIMCORE_ERR_INVALID_ARG;
    *out_tick = world->tick;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_resource(const simcore_world_t *world, simcore_resource_t res, int64_t *out_amount) {
    if (!world || !out_amount) return SIMCORE_ERR_INVALID_ARG;
    if (res < 0 || res >= SIMCORE_RES_COUNT) return SIMCORE_ERR_INVALID_ARG;
    *out_amount = world->resources[res];
    return SIMCORE_OK;
}

simcore_result_t simcore_get_hash(const simcore_world_t *world, uint8_t out_hash[32]) {
    if (!world || !out_hash) return SIMCORE_ERR_INVALID_ARG;
    simcore_result_t r = world_compute_hash(world, out_hash);
    if (r != SIMCORE_OK) return r;
    return SIMCORE_OK;
}

/* -------------------------------------------------------------
 * Persistenz (plattformneutral, byte-serialisierbar).
 * Format: Magic("SIMC") + Version(uint32=1) + seed(8) + tick(8) +
 * resources(3*8) + rng_counter(8) + checksum(uint32) = 60 bytes
 * ------------------------------------------------------------- */

simcore_result_t simcore_save_size(const simcore_world_t *world, size_t *out_size) {
    if (!world || !out_size) return SIMCORE_ERR_INVALID_ARG;
    *out_size = 4 + 4 + 8 + 8 + (size_t)8 * SIMCORE_RES_COUNT + 8 + 8;
    return SIMCORE_OK;
}

simcore_result_t simcore_save(const simcore_world_t *world, uint8_t *buffer, size_t buffer_size) {
    if (!world || !buffer) return SIMCORE_ERR_INVALID_ARG;
    size_t needed;
    simcore_save_size(world, &needed);
    if (buffer_size < needed) return SIMCORE_ERR_INVALID_ARG;
    size_t pos = 0;
    memcpy(buffer + pos, "SIMC", 4); pos += 4;
    uint32_t version = 1;
    memcpy(buffer + pos, &version, 4); pos += 4;
    memcpy(buffer + pos, &world->seed, 8); pos += 8;
    memcpy(buffer + pos, &world->tick, 8); pos += 8;
    for (int i = 0; i < SIMCORE_RES_COUNT; i++) {
        memcpy(buffer + pos, &world->resources[i], 8); pos += 8;
    }
    memcpy(buffer + pos, &world->rng_counter, 8); pos += 8;
    uint8_t hash32[32];
    uint64_t checksum_lo;
    simcore_result_t r = simcore_sha256(buffer, pos, hash32);
    if (r != SIMCORE_OK) return SIMCORE_ERR_INVALID_ARG;
    memcpy(&checksum_lo, hash32, 8);
    memcpy(buffer + pos, &checksum_lo, 8); pos += 8;
    return SIMCORE_OK;
}

simcore_result_t simcore_load(simcore_world_t *world, const uint8_t *buffer, size_t buffer_size) {
    if (!world || !buffer) return SIMCORE_ERR_INVALID_ARG;
    size_t needed;
    simcore_save_size(world, &needed);
    if (buffer_size != needed) return SIMCORE_ERR_SAVE_CORRUPT;
    size_t pos = 0;
    if (memcmp(buffer + pos, "SIMC", 4) != 0) return SIMCORE_ERR_SAVE_CORRUPT;
    pos += 4;
    uint32_t version = 0;
    memcpy(&version, buffer + pos, 4); pos += 4;
    if (version != 1) return SIMCORE_ERR_SAVE_CORRUPT;
    uint64_t stored_checksum_lo = 0;
    memcpy(&stored_checksum_lo, buffer + needed - 8, 8);
    uint8_t hash32[32];
    uint64_t computed_checksum_lo;
    simcore_result_t r = simcore_sha256(buffer, needed - 8, hash32);
    if (r != SIMCORE_OK) return SIMCORE_ERR_INVALID_ARG;
    memcpy(&computed_checksum_lo, hash32, 8);
    if (stored_checksum_lo != computed_checksum_lo) return SIMCORE_ERR_SAVE_CORRUPT;
    memcpy(&world->seed, buffer + pos, 8); pos += 8;
    memcpy(&world->tick, buffer + pos, 8); pos += 8;
    for (int i = 0; i < SIMCORE_RES_COUNT; i++) {
        memcpy(&world->resources[i], buffer + pos, 8); pos += 8;
    }
    memcpy(&world->rng_counter, buffer + pos, 8); pos += 8;
    world->initialized = 1;
    return SIMCORE_OK;
}
