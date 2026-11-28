#include "simcore.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

#define SAVE_MAGIC UINT32_C(0x524f4353)
#define SAVE_VERSION UINT32_C(2)
#define SAVE_BASE_SIZE 36u
#define SITE_RECORD_SIZE (16u + (8u * SIMCORE_RES_COUNT))

typedef struct {
    uint32_t id;
    uint32_t type_id;
    int32_t x;
    int32_t y;
    int64_t lots[SIMCORE_RES_COUNT];
} simcore_site_t;

struct simcore_world {
    int initialized;
    uint64_t seed;
    uint64_t rng_counter;
    int64_t tick;
    uint32_t site_count;
    simcore_site_t sites[SIMCORE_MAX_SITES];
};

/* Canonical fixed-width little-endian serialization helpers. */
static void write_u32_le(uint8_t *out, uint32_t value) {
    out[0] = (uint8_t)value;
    out[1] = (uint8_t)(value >> 8);
    out[2] = (uint8_t)(value >> 16);
    out[3] = (uint8_t)(value >> 24);
}

static uint32_t read_u32_le(const uint8_t *in) {
    return (uint32_t)in[0]
        | ((uint32_t)in[1] << 8)
        | ((uint32_t)in[2] << 16)
        | ((uint32_t)in[3] << 24);
}

static void write_u64_le(uint8_t *out, uint64_t value) {
    for (unsigned i = 0; i < 8; ++i) {
        out[i] = (uint8_t)(value >> (i * 8));
    }
}

static uint64_t read_u64_le(const uint8_t *in) {
    uint64_t value = 0;
    for (unsigned i = 0; i < 8; ++i) {
        value |= (uint64_t)in[i] << (i * 8);
    }
    return value;
}

static void write_i64_le(uint8_t *out, int64_t value) {
    write_u64_le(out, (uint64_t)value);
}

static int64_t read_i64_le(const uint8_t *in) {
    uint64_t bits = read_u64_le(in);
    if (bits <= (uint64_t)INT64_MAX) {
        return (int64_t)bits;
    }
    return -1 - (int64_t)(UINT64_MAX - bits);
}

static void write_i32_le(uint8_t *out, int32_t value) {
    write_u32_le(out, (uint32_t)value);
}

static int32_t read_i32_le(const uint8_t *in) {
    uint32_t bits = read_u32_le(in);
    if (bits <= (uint32_t)INT32_MAX) {
        return (int32_t)bits;
    }
    return -1 - (int32_t)(UINT32_MAX - bits);
}

static simcore_result_t require_world(const simcore_world_t *world) {
    if (!world) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (!world->initialized) {
        return SIMCORE_ERR_NOT_INITIALIZED;
    }
    return SIMCORE_OK;
}

static simcore_site_t *find_site(simcore_world_t *world, uint32_t site_id) {
    for (uint32_t i = 0; i < world->site_count; ++i) {
        if (world->sites[i].id == site_id) {
            return &world->sites[i];
        }
    }
    return NULL;
}

static const simcore_site_t *find_site_const(const simcore_world_t *world, uint32_t site_id) {
    for (uint32_t i = 0; i < world->site_count; ++i) {
        if (world->sites[i].id == site_id) {
            return &world->sites[i];
        }
    }
    return NULL;
}

static int valid_resource(int64_t resource_id) {
    return resource_id >= 0 && resource_id < SIMCORE_RES_COUNT;
}

static size_t serialized_size(uint32_t site_count) {
    return (size_t)SAVE_BASE_SIZE + (size_t)site_count * (size_t)SITE_RECORD_SIZE;
}

static size_t serialize_world(const simcore_world_t *world, uint8_t *out) {
    size_t pos = 0;

    write_u32_le(out + pos, SAVE_MAGIC);
    pos += 4;
    write_u32_le(out + pos, SAVE_VERSION);
    pos += 4;
    write_u64_le(out + pos, world->seed);
    pos += 8;
    write_i64_le(out + pos, world->tick);
    pos += 8;
    write_u64_le(out + pos, world->rng_counter);
    pos += 8;
    write_u32_le(out + pos, world->site_count);
    pos += 4;

    /* Sites are kept sorted by stable ID when inserted. */
    for (uint32_t i = 0; i < world->site_count; ++i) {
        const simcore_site_t *site = &world->sites[i];

        write_u32_le(out + pos, site->id);
        pos += 4;
        write_u32_le(out + pos, site->type_id);
        pos += 4;
        write_i32_le(out + pos, site->x);
        pos += 4;
        write_i32_le(out + pos, site->y);
        pos += 4;

        for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
            write_i64_le(out + pos, site->lots[resource]);
            pos += 8;
        }
    }

    return pos;
}

static simcore_result_t world_compute_hash(const simcore_world_t *world, uint8_t out_hash[32]) {
    uint8_t bytes[SAVE_BASE_SIZE + SIMCORE_MAX_SITES * SITE_RECORD_SIZE];
    size_t size = serialize_world(world, bytes);
    return simcore_sha256(bytes, size, out_hash);
}

static simcore_result_t create_site(
    simcore_world_t *world,
    uint32_t site_id,
    uint32_t site_type_id,
    int32_t x,
    int32_t y
) {
    if (site_id == 0 || site_type_id >= SIMCORE_SITE_TYPE_COUNT) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (find_site(world, site_id)) {
        return SIMCORE_ERR_SITE_EXISTS;
    }
    if (world->site_count >= SIMCORE_MAX_SITES) {
        return SIMCORE_ERR_SITE_LIMIT;
    }

    uint32_t insert_at = 0;
    while (insert_at < world->site_count && world->sites[insert_at].id < site_id) {
        ++insert_at;
    }

    if (insert_at < world->site_count) {
        memmove(
            &world->sites[insert_at + 1],
            &world->sites[insert_at],
            (size_t)(world->site_count - insert_at) * sizeof(simcore_site_t)
        );
    }

    simcore_site_t *site = &world->sites[insert_at];
    memset(site, 0, sizeof(*site));
    site->id = site_id;
    site->type_id = site_type_id;
    site->x = x;
    site->y = y;
    world->site_count++;
    return SIMCORE_OK;
}

static simcore_result_t add_lot(
    simcore_world_t *world,
    uint32_t site_id,
    int64_t resource_id,
    int64_t amount
) {
    if (!valid_resource(resource_id) || amount <= 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    simcore_site_t *site = find_site(world, site_id);
    if (!site) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }

    int resource = (int)resource_id;
    if (site->lots[resource] > INT64_MAX - amount) {
        return SIMCORE_ERR_OVERFLOW;
    }

    site->lots[resource] += amount;
    return SIMCORE_OK;
}

static simcore_result_t consume_lot(
    simcore_world_t *world,
    uint32_t site_id,
    int64_t resource_id,
    int64_t amount
) {
    if (!valid_resource(resource_id) || amount <= 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    simcore_site_t *site = find_site(world, site_id);
    if (!site) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }

    int resource = (int)resource_id;
    if (site->lots[resource] < amount) {
        return SIMCORE_ERR_INSUFFICIENT_RESOURCE;
    }

    site->lots[resource] -= amount;
    return SIMCORE_OK;
}

static simcore_result_t transfer_lot(
    simcore_world_t *world,
    uint32_t source_id,
    uint32_t destination_id,
    int64_t resource_id,
    int64_t amount
) {
    if (!valid_resource(resource_id) || amount <= 0 || source_id == destination_id) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    simcore_site_t *source = find_site(world, source_id);
    simcore_site_t *destination = find_site(world, destination_id);
    if (!source || !destination) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }

    int resource = (int)resource_id;
    if (source->lots[resource] < amount) {
        return SIMCORE_ERR_INSUFFICIENT_RESOURCE;
    }
    if (destination->lots[resource] > INT64_MAX - amount) {
        return SIMCORE_ERR_OVERFLOW;
    }

    /* Both sides are validated before either side is mutated. */
    source->lots[resource] -= amount;
    destination->lots[resource] += amount;
    return SIMCORE_OK;
}

simcore_result_t simcore_create(simcore_world_t **out_world) {
    if (!out_world) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    *out_world = NULL;
    simcore_world_t *world = (simcore_world_t *)calloc(1, sizeof(*world));
    if (!world) {
        return SIMCORE_ERR_OUT_OF_MEMORY;
    }

    *out_world = world;
    return SIMCORE_OK;
}

simcore_result_t simcore_destroy(simcore_world_t *world) {
    free(world);
    return SIMCORE_OK;
}

simcore_result_t simcore_init(simcore_world_t *world, const simcore_config_t *config) {
    if (!world || !config) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (world->initialized) {
        return SIMCORE_ERR_ALREADY_INITIALIZED;
    }
    if (config->tick_length <= 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    world->seed = config->seed;
    world->rng_counter = 0;
    world->tick = 0;
    world->site_count = 0;
    memset(world->sites, 0, sizeof(world->sites));
    world->initialized = 1;
    return SIMCORE_OK;
}

simcore_result_t simcore_dispatch(simcore_world_t *world, const simcore_command_t_payload *command) {
    if (!world || !command) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    if (command->cmd == SIMCORE_CMD_INIT_WORLD) {
        if (world->initialized) {
            return SIMCORE_ERR_ALREADY_INITIALIZED;
        }
        world->seed = (uint64_t)command->arg1;
        world->rng_counter = 0;
        world->tick = 0;
        world->site_count = 0;
        memset(world->sites, 0, sizeof(world->sites));
        world->initialized = 1;
        return SIMCORE_OK;
    }

    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }

    switch (command->cmd) {
    case SIMCORE_CMD_CREATE_SITE:
        if (command->arg1 <= 0 || command->arg1 > UINT32_MAX
            || command->arg2 < 0 || command->arg2 >= SIMCORE_SITE_TYPE_COUNT
            || command->arg3 < INT32_MIN || command->arg3 > INT32_MAX
            || command->arg4 < INT32_MIN || command->arg4 > INT32_MAX) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return create_site(
            world,
            (uint32_t)command->arg1,
            (uint32_t)command->arg2,
            (int32_t)command->arg3,
            (int32_t)command->arg4
        );

    case SIMCORE_CMD_ADD_LOT:
        if (command->arg1 <= 0 || command->arg1 > UINT32_MAX) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return add_lot(world, (uint32_t)command->arg1, command->arg2, command->arg3);

    case SIMCORE_CMD_CONSUME_LOT:
        if (command->arg1 <= 0 || command->arg1 > UINT32_MAX) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return consume_lot(world, (uint32_t)command->arg1, command->arg2, command->arg3);

    case SIMCORE_CMD_TRANSFER_LOT:
        if (command->arg1 <= 0 || command->arg1 > UINT32_MAX
            || command->arg2 <= 0 || command->arg2 > UINT32_MAX) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        return transfer_lot(
            world,
            (uint32_t)command->arg1,
            (uint32_t)command->arg2,
            command->arg3,
            command->arg4
        );

    case SIMCORE_CMD_TICK: {
        if (command->arg1 < 1 || command->arg1 > INT32_MAX) {
            return SIMCORE_ERR_INVALID_ARG;
        }

        int64_t count = command->arg1;
        if (world->tick > INT64_MAX - count
            || world->rng_counter > UINT64_MAX - (uint64_t)count) {
            return SIMCORE_ERR_OVERFLOW;
        }

        world->tick += count;
        world->rng_counter += (uint64_t)count;
        return SIMCORE_OK;
    }

    case SIMCORE_CMD_SET_SEED:
        world->seed = (uint64_t)command->arg1;
        world->rng_counter = 0;
        return SIMCORE_OK;

    default:
        return SIMCORE_ERR_INVALID_ARG;
    }
}

simcore_result_t simcore_tick(simcore_world_t *world, int32_t count) {
    simcore_command_t_payload command = { SIMCORE_CMD_TICK, count, 0, 0, 0 };
    return simcore_dispatch(world, &command);
}

simcore_result_t simcore_get_tick(const simcore_world_t *world, int64_t *out_tick) {
    if (!out_tick) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }

    *out_tick = world->tick;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_site_resource(
    const simcore_world_t *world,
    uint32_t site_id,
    simcore_resource_t resource,
    int64_t *out_amount
) {
    if (!out_amount || (int)resource < 0 || (int)resource >= SIMCORE_RES_COUNT) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }

    const simcore_site_t *site = find_site_const(world, site_id);
    if (!site) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }

    *out_amount = site->lots[(int)resource];
    return SIMCORE_OK;
}

simcore_result_t simcore_get_resource(
    const simcore_world_t *world,
    simcore_resource_t resource,
    int64_t *out_amount
) {
    if (!out_amount || (int)resource < 0 || (int)resource >= SIMCORE_RES_COUNT) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }

    int64_t total = 0;
    for (uint32_t i = 0; i < world->site_count; ++i) {
        int64_t amount = world->sites[i].lots[(int)resource];
        if (total > INT64_MAX - amount) {
            return SIMCORE_ERR_OVERFLOW;
        }
        total += amount;
    }

    *out_amount = total;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_site_info(
    const simcore_world_t *world,
    uint32_t site_id,
    uint32_t *out_type,
    int32_t *out_x,
    int32_t *out_y
) {
    if (!out_type || !out_x || !out_y) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }

    const simcore_site_t *site = find_site_const(world, site_id);
    if (!site) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }

    *out_type = site->type_id;
    *out_x = site->x;
    *out_y = site->y;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_site_count(const simcore_world_t *world, uint32_t *out_count) {
    if (!out_count) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }

    *out_count = world->site_count;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_hash(const simcore_world_t *world, uint8_t out_hash[32]) {
    if (!out_hash) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }

    return world_compute_hash(world, out_hash);
}

simcore_result_t simcore_save_size(const simcore_world_t *world, size_t *out_size) {
    if (!out_size) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }

    *out_size = serialized_size(world->site_count);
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

    size_t required_size = serialized_size(world->site_count);
    if (buffer_size < required_size) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    serialize_world(world, buffer);
    return SIMCORE_OK;
}

simcore_result_t simcore_load(simcore_world_t *world, const uint8_t *buffer, size_t buffer_size) {
    if (!world || !buffer) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (buffer_size < SAVE_BASE_SIZE
        || read_u32_le(buffer) != SAVE_MAGIC
        || read_u32_le(buffer + 4) != SAVE_VERSION) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }

    uint64_t seed = read_u64_le(buffer + 8);
    int64_t tick = read_i64_le(buffer + 16);
    uint64_t rng_counter = read_u64_le(buffer + 24);
    uint32_t site_count = read_u32_le(buffer + 32);

    if (site_count > SIMCORE_MAX_SITES
        || buffer_size != serialized_size(site_count)
        || tick < 0) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }

    /* Validate into temporary storage. A failed load never changes the world. */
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
