/* NPC-Arbeit als Kohorte je Region: wachsen, verbrauchen, umziehen.
   Wachstum und Verbrauch buchen direkt auf `npc`; nur die verschobenen
   Menschen laufen auf `migration`. Kein Restposten, kein Nachrechnen. */
#include "world_longterm_internal.h"
#include "world_regions.h"

void world_lt_npc_actions(simcore_world_t *world, uint32_t year,
                          simcore_longterm_view_t *view,
                          simcore_lt_ledger_t *ledger) {
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_t *region = &world->regions[i];
        if (region->faction == SIMCORE_FACTION_PLAYER) {
            continue;
        }
        int32_t capacity = world_lt_capacity(region);
        int32_t population_before = (int32_t)region->population;
        uint32_t roll = world_pick(world->seed, year * 7u + i, LT_SALT_GROWTH) % 100u;
        int32_t growth = 1 + (int32_t)(roll % 3u);
        if (region->food <= 20) {
            growth = 0;
        } else if (region->food >= 100) {
            growth += 1;
        }
        if (region->population < (uint32_t)capacity) {
            if (growth > 0) {
                region->population += region->population * (uint32_t)growth / 100u + 1u;
            }
        } else {
            region->population -= region->population * (1u + roll % 2u) / 100u;
        }
        world_lt_clamp_population(region);
        world_lt_ledger_add_pop(ledger, i, SIMCORE_LONGTERM_CAUSE_NPC,
                                (int32_t)region->population - population_before);
        if (region->population > 800u) {
            uint32_t kind = world_pick(world->seed, year * 19u + i, LT_SALT_GROWTH + 1u) % 3u;
            int32_t *deposit = kind == 0u ? &region->wood
                : (kind == 1u ? &region->stone : &region->ore);
            int32_t deposit_before = *deposit;
            world_lt_add_resource(deposit, -1);
            world_lt_ledger_add_resource(ledger, i, SIMCORE_LONGTERM_CAUSE_NPC,
                                         (int32_t)kind + 1, *deposit - deposit_before);
        }
        uint32_t sites = 1u + region->population / 90u;
        if (sites > SIMCORE_REGION_MAX_SITES) {
            sites = SIMCORE_REGION_MAX_SITES;
        }
        if (sites > region->sites) {
            region->sites = sites;
            view->settlements += 1u;
        }
        if (region->population * 10u <= (uint32_t)capacity * 8u) {
            continue;
        }
        int32_t best = -1;
        uint32_t best_pop = UINT32_MAX;
        for (uint32_t j = 0; j < SIMCORE_MAX_REGIONS; ++j) {
            const simcore_region_t *other = &world->regions[j];
            if (other == region || other->faction != region->faction
                || !world_regions_adjacent(region, other)
                || other->population * 10u >= (uint32_t)world_lt_capacity(other) * 6u) {
                continue;
            }
            if (other->population < best_pop) {
                best_pop = other->population;
                best = (int32_t)j;
            }
        }
        if (best >= 0) {
            uint32_t move = region->population / 10u + 1u;
            if (move >= region->population) {
                move = region->population - 1u;
            }
            int32_t source_before = (int32_t)region->population;
            int32_t target_before = (int32_t)world->regions[best].population;
            region->population -= move;
            world->regions[best].population += move;
            world_lt_ledger_add_pop(ledger, i, SIMCORE_LONGTERM_CAUSE_MIGRATION,
                                    (int32_t)region->population - source_before);
            world_lt_ledger_add_pop(ledger, (uint32_t)best,
                                    SIMCORE_LONGTERM_CAUSE_MIGRATION,
                                    (int32_t)world->regions[best].population
                                    - target_before);
            view->migrations += 1u;
        }
    }
}
