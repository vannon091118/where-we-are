/* Territoriale Ressourcen: eine eigene Region liefert taeglich ihren reichsten
   Rohstoff ins Lager. Der Ertrag folgt dem Regionswert aus dem Seed, wuerfelt
   nicht und ist an jedem Tag derselbe; die Heimat erzeugt ueber ihre Staetten. */
#include "world_internal.h"

/* Ein Regionswert ist ein Punkt, keine Lagermenge. Die Umrechnung steht genau
   hier, damit Tagesertrag und Lesart dieselbe Zahl nennen. */
int64_t world_region_yield(const simcore_region_t *region, int32_t *out_resource) {
    int32_t resource = SIMCORE_RES_BERRY;
    int32_t best = region->food;
    if (region->wood > best) { best = region->wood; resource = SIMCORE_RES_WOOD_LOG; }
    if (region->stone > best) { best = region->stone; resource = SIMCORE_RES_STONE; }
    if (region->ore > best) { best = region->ore; resource = SIMCORE_RES_IRON_ORE; }
    if (best <= 0) {
        if (out_resource) *out_resource = -1;
        return 0;
    }
    if (out_resource) *out_resource = resource;
    return (int64_t)(2 + best / 20) * 1000;
}

void world_region_yield_at_day(simcore_world_t *world) {
    simcore_site_t *store = settlement_store(world);
    if (!world || !store) {
        return;
    }
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        const simcore_region_t *region = &world->regions[i];
        if (region->faction != SIMCORE_FACTION_PLAYER || i == world->home_region) {
            continue;
        }
        int32_t resource = -1;
        int64_t amount = world_region_yield(region, &resource);
        if (amount > 0) {
            store->lots[resource] += amount;
        }
    }
}

simcore_result_t simcore_get_territory_count(const simcore_world_t *world, uint32_t *out_count) {
    if (!out_count) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    uint32_t count = 0;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        if (world->regions[i].faction == SIMCORE_FACTION_PLAYER && i != world->home_region) {
            count += 1u;
        }
    }
    *out_count = count;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_territory(const simcore_world_t *world, uint32_t index, simcore_territory_view_t *out_view) {
    if (!out_view) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    uint32_t seen = 0;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        const simcore_region_t *region = &world->regions[i];
        if (region->faction != SIMCORE_FACTION_PLAYER || i == world->home_region) {
            continue;
        }
        if (seen != index) {
            seen += 1u;
            continue;
        }
        out_view->region = region->id;
        out_view->amount = world_region_yield(region, &out_view->resource);
        return SIMCORE_OK;
    }
    return SIMCORE_ERR_INVALID_ARG;
}
