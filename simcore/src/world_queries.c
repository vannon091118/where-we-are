#include "world_internal.h"

/* Lesemodell: Queries ändern keinen Zustand. */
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
