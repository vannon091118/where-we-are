#include "world_internal.h"
#include "world_longterm_internal.h"
#include "world_regions.h"

/* Mischfunktion: gleiche Eingabe, gleiche Zahl. Kein Zufallsstrom, damit ein
   Neuladen nichts verschiebt. */
uint32_t world_pick(uint64_t seed, uint32_t index, uint32_t salt) {
    uint64_t value = seed ^ ((uint64_t)index << 32) ^ ((uint64_t)salt * UINT64_C(0x9E3779B1));
    value ^= value >> 33;
    value *= UINT64_C(0xff51afd7ed558ccd);
    value ^= value >> 33;
    value *= UINT64_C(0xc4ceb9fe1a85ec53);
    value ^= value >> 33;
    return (uint32_t)(value >> 32);
}

static int64_t region_event_period(const simcore_world_t *world) {
    int64_t day = world->ticks_per_day > 0 ? world->ticks_per_day : 1;
    return day * SIMCORE_EVENT_PERIOD_DAYS;
}

int64_t world_store_total(const simcore_world_t *world, int64_t resource_id) {
    if (!valid_resource(resource_id)) {
        return 0;
    }
    int64_t total = 0;
    for (uint32_t i = 0; i < world->site_count; ++i) {
        if (world->sites[i].type_id != SIMCORE_SITE_STORE_TENT) {
            continue;
        }
        total += world->sites[i].lots[(int)resource_id];
    }
    return total;
}

/* Garnison wächst mit den Tagen: Wer zurückbleibt, trifft stärkere Nachbarn.
   Nur Mächte rüsten auf; freies Land bleibt, wie es ist. */
uint32_t world_region_garrison(const simcore_world_t *world, const simcore_region_t *region) {
    if (!world_faction_is_civ(region->faction)) {
        return region->garrison;
    }
    int64_t day = world_day_of_tick(world);
    int64_t growth = day / 6;
    if (growth < 0) {
        growth = 0;
    }
    if (growth > 8) {
        growth = 8;
    }
    return region->garrison + (uint32_t)growth;
}

uint32_t region_claim_stone_cost(const simcore_world_t *world, const simcore_region_t *region) {
    return CLAIM_STONE_BASE + CLAIM_STONE_PER_GARRISON * world_region_garrison(world, region);
}

void world_generate_regions(simcore_world_t *world) {
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_t *region = &world->regions[i];
        region->id = i + 1u;
        region->col = (int32_t)(i % SIMCORE_REGION_COLS);
        region->row = (int32_t)(i / SIMCORE_REGION_COLS);
        region->climate = (int32_t)(world_pick(world->seed, i, 1u) % 3u);
        region->terrain = (int32_t)(world_pick(world->seed, i, 2u) % 6u);
        region->wood = 20 + (int32_t)(world_pick(world->seed, i, 3u) % 75u);
        region->stone = 15 + (int32_t)(world_pick(world->seed, i, 4u) % 80u);
        region->ore = 5 + (int32_t)(world_pick(world->seed, i, 5u) % 70u);
        region->food = 25 + (int32_t)(world_pick(world->seed, i, 6u) % 70u);
        /* Grundbevölkerung des Landes; die Vorgeschichte überschreibt sie. */
        region->population = 20u + world_pick(world->seed, i, 7u) % 60u;
        region->garrison = 3u;
        region->sites = 0u;
        region->faction = SIMCORE_FACTION_NEUTRAL;
    }
    /* Trockenheit entsteht mit dem Land: ein Wert je Region, eine Region
       bekommt den Meteor als Anfangswert. Kein Ereignis, kein Marker. */
    world_lt_aridity_seed(world);

    /* Gelände steht, jetzt laufen die Jahre: Völker, Städte, Kriege, Ausgleich. */
    world_simulate_history(world);
}

int world_region_neighbour_of_player(const simcore_world_t *world, const simcore_region_t *region) {
    const int32_t steps[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    for (int i = 0; i < 4; ++i) {
        int32_t col = region->col + steps[i][0];
        int32_t row = region->row + steps[i][1];
        if (col < 0 || row < 0 || col >= (int32_t)SIMCORE_REGION_COLS || row >= (int32_t)SIMCORE_REGION_ROWS) {
            continue;
        }
        uint32_t index = (uint32_t)(row * (int32_t)SIMCORE_REGION_COLS + col);
        if (world->regions[index].faction == SIMCORE_FACTION_PLAYER) {
            return 1;
        }
    }
    return 0;
}

/* Steine gehen aus dem Lager ab, in Reihenfolge der Site-Kennung. */
static void pay_stone(simcore_world_t *world, uint32_t cost) {
    uint32_t left = cost;
    for (uint32_t i = 0; i < world->site_count && left > 0; ++i) {
        simcore_site_t *site = &world->sites[i];
        if (site->type_id != SIMCORE_SITE_STORE_TENT) {
            continue;
        }
        int64_t have = site->lots[SIMCORE_RES_STONE];
        int64_t take = have < (int64_t)left ? have : (int64_t)left;
        site->lots[SIMCORE_RES_STONE] -= take;
        left -= (uint32_t)take;
    }
}

simcore_result_t claim_region(simcore_world_t *world, uint32_t region_id) {
    if (region_id == 0 || region_id > SIMCORE_MAX_REGIONS) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_region_t *region = &world->regions[region_id - 1u];
    if (region->faction == SIMCORE_FACTION_PLAYER) {
        return SIMCORE_ERR_REGION_OWNED;
    }
    if (!world_region_neighbour_of_player(world, region)) {
        return SIMCORE_ERR_REGION_FAR;
    }
    if (world->citizen_count < world_region_garrison(world, region)) {
        return SIMCORE_ERR_REGION_TOO_STRONG;
    }
    /* Wer expandiert, darf die eigene Tagesration nicht auffressen. */
    if (world->food_per_day_milli > 0
        && world_store_total(world, world->food_resource) < world->food_per_day_milli) {
        return SIMCORE_ERR_INSUFFICIENT_RESOURCE;
    }
    uint32_t cost = region_claim_stone_cost(world, region);
    if (world_store_total(world, SIMCORE_RES_STONE) < (int64_t)cost) {
        return SIMCORE_ERR_INSUFFICIENT_RESOURCE;
    }

    pay_stone(world, cost);
    region->faction = SIMCORE_FACTION_PLAYER;
    world->claim_count += 1u;
    return SIMCORE_OK;
}

simcore_result_t simcore_claim_region(simcore_world_t *world, uint32_t region_id) {
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    return claim_region(world, region_id);
}

/* ---------- Lesemodell ---------- */

simcore_result_t simcore_get_region_count(const simcore_world_t *world, uint32_t *out_count) {
    if (!out_count) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    *out_count = SIMCORE_MAX_REGIONS;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_region(const simcore_world_t *world, uint32_t index, simcore_region_view_t *out_view) {
    if (!out_view) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (index >= SIMCORE_MAX_REGIONS) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    const simcore_region_t *region = &world->regions[index];
    out_view->id = region->id;
    out_view->col = region->col;
    out_view->row = region->row;
    out_view->climate = region->climate;
    out_view->terrain = region->terrain;
    out_view->wood = region->wood;
    out_view->stone = region->stone;
    out_view->ore = region->ore;
    out_view->food = region->food;
    out_view->population = region->population;
    out_view->garrison = world_region_garrison(world, region);
    out_view->faction = region->faction;
    out_view->sites = (int32_t)region->sites;
    out_view->aridity = region->aridity;
    out_view->capacity = world_terrain_capacity(region);
    out_view->claim_cost = (int32_t)region_claim_stone_cost(world, region);
    out_view->neighbour_of_player = world_region_neighbour_of_player(world, region);
    return SIMCORE_OK;
}

simcore_result_t simcore_get_home_region(const simcore_world_t *world, uint32_t *out_region) {
    if (!out_region) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    *out_region = world->home_region;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_claim_count(const simcore_world_t *world, uint32_t *out_count) {
    if (!out_count) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    *out_count = world->claim_count;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_caravan_count(const simcore_world_t *world, uint32_t *out_count) {
    if (!out_count) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    *out_count = SIMCORE_CARAVANS;
    return SIMCORE_OK;
}

/* Eine Karawane pendelt zwischen zwei Regionen; der Weg hängt am Tick.
   Progress 0..1000 ist der Anteil der Strecke von `from` nach `to`. */
simcore_result_t simcore_get_caravan(const simcore_world_t *world, uint32_t index, simcore_caravan_view_t *out_view) {
    if (!out_view) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (index >= SIMCORE_CARAVANS) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    int64_t leg = (int64_t)(world->ticks_per_day > 0 ? world->ticks_per_day : 1) * 2;
    int64_t phase = (int64_t)(world_pick(world->seed, index, 13u) % (uint32_t)leg);
    int64_t span = 1 + (int64_t)(world_pick(world->seed, index, 12u) % 3u);
    uint32_t from = world_pick(world->seed, index, 11u) % SIMCORE_MAX_REGIONS;
    uint32_t to = (uint32_t)(((int64_t)from + span) % SIMCORE_MAX_REGIONS);

    int64_t travelled = (world->tick + phase) % (leg * 2);
    int64_t forward = travelled < leg ? travelled : leg * 2 - travelled;
    out_view->id = index + 1u;
    out_view->from = (int32_t)from + 1;
    out_view->to = (int32_t)to + 1;
    out_view->progress = (int32_t)(forward * 1000 / leg);
    return SIMCORE_OK;
}

simcore_result_t simcore_get_event_count(const simcore_world_t *world, uint32_t *out_count) {
    if (!out_count) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    int64_t happened = world->tick / region_event_period(world);
    if (happened > (int64_t)SIMCORE_EVENT_SLOTS) {
        happened = (int64_t)SIMCORE_EVENT_SLOTS;
    }
    *out_count = (uint32_t)happened;
    return SIMCORE_OK;
}

/* Ereignis 0 ist das jüngste. Art und Region kommen aus der Nummer des
   Ereignisses, nicht aus einem Zufallsstrom. */
simcore_result_t simcore_get_event(const simcore_world_t *world, uint32_t index, simcore_event_view_t *out_view) {
    if (!out_view) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    uint32_t count = 0;
    if (simcore_get_event_count(world, &count) != SIMCORE_OK || index >= count) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    int64_t period = region_event_period(world);
    int64_t latest = world->tick / period;
    uint32_t number = (uint32_t)(latest - (int64_t)index);
    out_view->tick = (int64_t)number * period;
    out_view->kind = (int32_t)(world_pick(world->seed, number, 21u) % SIMCORE_EVENT_KINDS);
    out_view->region = (int32_t)(world_pick(world->seed, number, 20u) % SIMCORE_MAX_REGIONS) + 1;
    return SIMCORE_OK;
}
