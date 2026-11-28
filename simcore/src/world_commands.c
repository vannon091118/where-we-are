#include "world_internal.h"

#include <string.h>

/* Command implementations */
simcore_result_t create_site(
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

simcore_result_t add_lot(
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

simcore_result_t consume_lot(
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

simcore_result_t transfer_lot(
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

    source->lots[resource] -= amount;
    destination->lots[resource] += amount;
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
