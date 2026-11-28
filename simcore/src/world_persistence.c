#include "world_internal.h"
#include "world_regions.h"

#include <string.h>

simcore_result_t simcore_save_size(const simcore_world_t *world, size_t *out_size) {
    if (!out_size) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }

    /* Der Geschossblock kommt nur dazu, wenn je geschossen wurde. */
    *out_size = serialized_size_world(world);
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

    size_t required_size = serialized_size_world(world);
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
