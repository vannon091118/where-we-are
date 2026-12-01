/* Stättenbau: aus freiem Boden wird eine Schmiede. Die Kosten stehen hier wie
   die Raumpreise in world_rooms.c; der Host liest sie über die Abfrage und
   zeigt damit denselben Preis, den der Kern bucht. */
#include "world_internal.h"

#define FORGE_COST_STONE 20
#define FORGE_COST_WOOD_LOG 8

simcore_result_t simcore_get_site_build_cost(int32_t site_type,
                                             int32_t *out_stone, int32_t *out_wood) {
    if (site_type != (int32_t)SIMCORE_SITE_FORGE) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (out_stone) *out_stone = FORGE_COST_STONE;
    if (out_wood) *out_wood = FORGE_COST_WOOD_LOG;
    return SIMCORE_OK;
}

/* Eine Stätte, ein Bauplatz, ein Preis: der Boden bleibt stehen, damit der Ort
   derselbe ist; nur der Typ wechselt. Ohne Lager und Material kein Bau. */
simcore_result_t simcore_raise_site(simcore_world_t *world, uint32_t site_id) {
    if (!world || site_id == 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    simcore_site_t *site = find_site(world, site_id);
    if (!site) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }
    if (site->type_id != (uint32_t)SIMCORE_SITE_CLEAR_GROUND) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_site_t *store = settlement_store(world);
    if (!store) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }
    if (store->lots[SIMCORE_RES_STONE] < FORGE_COST_STONE
        || store->lots[SIMCORE_RES_WOOD_LOG] < FORGE_COST_WOOD_LOG) {
        return SIMCORE_ERR_INSUFFICIENT_RESOURCE;
    }
    store->lots[SIMCORE_RES_STONE] -= FORGE_COST_STONE;
    store->lots[SIMCORE_RES_WOOD_LOG] -= FORGE_COST_WOOD_LOG;
    site->type_id = (uint32_t)SIMCORE_SITE_FORGE;
    return SIMCORE_OK;
}
