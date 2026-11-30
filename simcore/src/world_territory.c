/* Territoriale Ressourcen: eine eigene Region liefert taeglich einen Rohstoff,
   den das Heimatlager nicht selbst nachzieht. Gedeckt ist, was eine Heimat-
   staette jeden Tag erzeugt: Holz als Ast, Stein als Bruchstein, Nahrung als
   Beere. Erz waechst nicht nach, der Erzgang ist endlich; deshalb ist Erz der
   Tagesertrag. Der Ertrag folgt dem Regionswert des ungedeckten Rohstoffs,
   wuerfelt nicht und ist an jedem Tag derselbe. */
#include "world_internal.h"

/* Was das Heimatlager taeglich selbst erzeugt: die Summe der Staettenertraege.
   Nur diese Menge deckt eine Ressource; ein endlicher Vorrat deckt nichts. */
static int64_t home_daily_yield(const simcore_world_t *world, int32_t resource) {
    int64_t sum = 0;
    for (uint32_t i = 0; i < world->site_count; ++i) {
        int64_t amount = world->sites[i].yield_amount[resource];
        if (amount > 0) {
            sum += amount;
        }
    }
    return sum;
}

/* Deckt die Heimat den Rohstoff aus eigener Produktion? Holz kommt als Ast,
   Nahrung als Beere oder Getreide, Stein als Bruchstein oder Feuerstein. */
static int home_covers(const simcore_world_t *world, int32_t resource) {
    switch (resource) {
    case SIMCORE_RES_WOOD_LOG:
        return home_daily_yield(world, SIMCORE_RES_BRANCH) > 0
            || home_daily_yield(world, SIMCORE_RES_WOOD_LOG) > 0;
    case SIMCORE_RES_STONE:
        return home_daily_yield(world, SIMCORE_RES_STONE) > 0
            || home_daily_yield(world, SIMCORE_RES_FLINT) > 0;
    case SIMCORE_RES_BERRY:
        return home_daily_yield(world, SIMCORE_RES_BERRY) > 0
            || home_daily_yield(world, SIMCORE_RES_GRAIN) > 0;
    default:
        return home_daily_yield(world, resource) > 0;
    }
}

// DOC-014: Die eigene Region liefert den Rohstoff, den die Heimat nicht selbst nachzieht.
int64_t world_region_yield(const simcore_world_t *world, const simcore_region_t *region,
                           int32_t *out_resource) {
    const struct { int32_t value; int32_t resource; } fields[4] = {
        { region->food, SIMCORE_RES_BERRY },
        { region->wood, SIMCORE_RES_WOOD_LOG },
        { region->stone, SIMCORE_RES_STONE },
        { region->ore, SIMCORE_RES_IRON_ORE },
    };
    int32_t resource = -1;
    int32_t best = -1;
    int32_t richest = -1;
    int32_t richest_resource = -1;
    for (int i = 0; i < 4; ++i) {
        if (fields[i].value > richest) {
            richest = fields[i].value;
            richest_resource = fields[i].resource;
        }
        if (home_covers(world, fields[i].resource)) {
            continue;
        }
        if (fields[i].value > best) {
            best = fields[i].value;
            resource = fields[i].resource;
        }
    }
    /* Deckt die Heimat alle vier selbst, gibt es nichts zu ersetzen: dann gilt
       wie bisher der reichste Regionswert. */
    if (resource < 0) {
        resource = richest_resource;
        best = richest;
    }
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
        int64_t amount = world_region_yield(world, region, &resource);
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
        out_view->amount = world_region_yield(world, region, &out_view->resource);
        return SIMCORE_OK;
    }
    return SIMCORE_ERR_INVALID_ARG;
}
