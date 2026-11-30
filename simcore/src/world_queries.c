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

simcore_result_t simcore_get_site_span(const simcore_world_t *world, uint32_t site_id,
                                       int32_t *out_width, int32_t *out_height) {
    if (!out_width || !out_height) {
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

    world_site_span(site->type_id, out_width, out_height);
    return SIMCORE_OK;
}

simcore_result_t simcore_get_site_at(const simcore_world_t *world, int32_t col,
                                     int32_t row, uint32_t *out_site_id) {
    if (!out_site_id || col < 0 || row < 0
        || col >= SIMCORE_REGION_FIELD_COLS || row >= SIMCORE_REGION_FIELD_ROWS) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) return ready;
    for (uint32_t i = 0; i < world->site_count; ++i) {
        const simcore_site_t *site = &world->sites[i];
        int32_t w = 1, h = 1;
        world_site_span(site->type_id, &w, &h);
        if (col >= site->x && col < site->x + w
            && row >= site->y && row < site->y + h) {
            *out_site_id = site->id;
            return SIMCORE_OK;
        }
    }
    return SIMCORE_ERR_SITE_NOT_FOUND;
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

simcore_result_t simcore_get_resource_phys(
    const simcore_world_t *world,
    simcore_resource_t resource,
    simcore_resource_phys_t *out_phys
) {
    if (!out_phys || (int)resource < 0 || (int)resource >= SIMCORE_RES_COUNT) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }

    *out_phys = world->resource_phys[(int)resource];
    return SIMCORE_OK;
}
