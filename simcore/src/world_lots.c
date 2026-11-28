/* Lots: Bestand am Ort setzen, verbrauchen, umbuchen und Ertragsregeln setzen.
   Reine Buchungen; keine Regel entscheidet hier, ob etwas entstehen darf. */
#include "world_internal.h"

#include <string.h>

static simcore_result_t validate_lot_args(int64_t resource_id, int64_t amount) {
    if (!valid_resource(resource_id) || amount < 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    return SIMCORE_OK;
}

simcore_result_t add_lot(
    simcore_world_t *world,
    uint32_t site_id,
    int64_t resource_id,
    int64_t amount
) {
    simcore_result_t args = validate_lot_args(resource_id, amount);
    if (args != SIMCORE_OK) {
        return args;
    }
    simcore_site_t *site = find_site(world, site_id);
    if (!site) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }
    int resource = (int)resource_id;
    if (amount > INT64_MAX - site->lots[resource]) {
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
    simcore_result_t args = validate_lot_args(resource_id, amount);
    if (args != SIMCORE_OK) {
        return args;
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
    simcore_result_t args = validate_lot_args(resource_id, amount);
    if (args != SIMCORE_OK) {
        return args;
    }
    simcore_site_t *source = find_site(world, source_id);
    if (!source) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }
    simcore_site_t *destination = find_site(world, destination_id);
    if (!destination) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }
    if (source == destination || amount == 0) {
        return SIMCORE_OK;
    }
    int resource = (int)resource_id;
    /* Beide Prüfungen vor der ersten Änderung: ein Fehlschlag ist atomar. */
    if (source->lots[resource] < amount) {
        return SIMCORE_ERR_INSUFFICIENT_RESOURCE;
    }
    if (amount > INT64_MAX - destination->lots[resource]) {
        return SIMCORE_ERR_OVERFLOW;
    }
    source->lots[resource] -= amount;
    destination->lots[resource] += amount;
    return SIMCORE_OK;
}

simcore_result_t set_site_yield(
    simcore_world_t *world,
    uint32_t site_id,
    int64_t resource_id,
    int64_t amount,
    int64_t cap
) {
    if (!valid_resource(resource_id) || amount < 0 || cap < 0
        || (amount > 0 && cap < amount)) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_site_t *site = find_site(world, site_id);
    if (!site) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }
    site->yield_amount[(int)resource_id] = amount;
    site->yield_cap[(int)resource_id] = cap;
    return SIMCORE_OK;
}
