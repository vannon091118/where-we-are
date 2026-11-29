/* Trace-Buchhaltung der Langzeit-Welt.

   Der Ledger bucht ausschliesslich tatsaechliche Zustandsdifferenzen. Dadurch
   kann eine Klemme oder eine hungrige Beute keine stille Restgroesse erzeugen:
   was nicht gebucht wurde, bleibt als Differenz sichtbar und wird in der
   jeweiligen Phase nachgetragen. Die Summe ist Vertrag, nicht Dekoration. */
#include "world_longterm_internal.h"

#include <string.h>

static int32_t lt_delta(int32_t before, int32_t after) {
    return after - before;
}

void world_lt_snapshot(const simcore_world_t *world,
                       simcore_lt_state_t out[SIMCORE_MAX_REGIONS]) {
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        const simcore_region_t *region = &world->regions[i];
        out[i].population = region->population;
        out[i].resources[LT_RES_FOOD] = region->food;
        out[i].resources[LT_RES_WOOD] = region->wood;
        out[i].resources[LT_RES_STONE] = region->stone;
        out[i].resources[LT_RES_ORE] = region->ore;
        out[i].sites = region->sites;
        out[i].garrison = region->garrison;
        out[i].faction = region->faction;
    }
}

void world_lt_ledger_add_pop(simcore_lt_ledger_t *ledger, uint32_t region,
                             simcore_longterm_cause_t cause, int32_t delta) {
    if (!ledger || region >= SIMCORE_MAX_REGIONS
        || (uint32_t)cause >= SIMCORE_LONGTERM_CAUSE_COUNT) {
        return;
    }
    ledger->population[region][cause] += delta;
}

void world_lt_ledger_add_resource(simcore_lt_ledger_t *ledger, uint32_t region,
                                  simcore_longterm_cause_t cause, int32_t resource,
                                  int32_t delta) {
    if (!ledger || region >= SIMCORE_MAX_REGIONS
        || (uint32_t)cause >= SIMCORE_LONGTERM_CAUSE_COUNT
        || resource < 0 || resource >= LT_RES_COUNT) {
        return;
    }
    ledger->resources[region][cause][resource] += delta;
}

void world_lt_ledger_phase(simcore_lt_ledger_t *ledger,
                           const simcore_lt_state_t before[SIMCORE_MAX_REGIONS],
                           const simcore_lt_state_t after[SIMCORE_MAX_REGIONS],
                           simcore_longterm_cause_t cause) {
    if (!ledger || !before || !after) {
        return;
    }
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        world_lt_ledger_add_pop(ledger, i, cause,
                                lt_delta(before[i].population, after[i].population));
        for (int32_t r = 0; r < LT_RES_COUNT; ++r) {
            world_lt_ledger_add_resource(ledger, i, cause, r,
                                         lt_delta(before[i].resources[r],
                                                  after[i].resources[r]));
        }
    }
}

void world_lt_write_region_record(simcore_longterm_region_record_t *out,
                                  int32_t year, uint32_t region_index,
                                  uint32_t region_id,
                                  const simcore_lt_state_t *start,
                                  const simcore_lt_state_t *end,
                                  const simcore_lt_ledger_t *ledger) {
    if (!out || !start || !end || !ledger || region_index >= SIMCORE_MAX_REGIONS) {
        return;
    }
    memset(out, 0, sizeof(*out));
    out->year = year;
    out->region = region_id;
    out->faction_start = start->faction;
    out->faction_end = end->faction;
    out->population_start = start->population;
    out->population_end = end->population;
    for (uint32_t r = 0; r < LT_RES_COUNT; ++r) {
        out->resources_start[r] = start->resources[r];
        out->resources_end[r] = end->resources[r];
    }
    out->sites_start = start->sites;
    out->sites_end = end->sites;
    out->garrison_start = start->garrison;
    out->garrison_end = end->garrison;
    for (uint32_t cause = 0; cause < SIMCORE_LONGTERM_CAUSE_COUNT; ++cause) {
        out->population_cause[cause] = ledger->population[region_index][cause];
        for (int32_t r = 0; r < LT_RES_COUNT; ++r) {
            out->resources_cause[cause][r] =
                ledger->resources[region_index][cause][r];
        }
    }
}
