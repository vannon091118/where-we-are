/* Prüfungen für Weltlagen und Kriegsfolgen der Langzeit-Welt.

   Die Ereignisse müssen nicht nur zählen, sondern den Zustand verändern:
   eine Seuche kostet Menschen und Vorräte, ein Aufschwung füllt sie, ein Krieg
   kostet beide Seiten Nahrung und bringt dem Sieger Beute. Extremläufe bleiben
   in den Vertragsgrenzen. */
#include "test_harness.h"

#include <stdlib.h>

static int bounded(const simcore_world_t *world, uint32_t *out_total) {
    uint32_t total = 0;
    int ok = 1;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_view_t region = { 0 };
        ok = ok && simcore_get_region(world, i, &region) == SIMCORE_OK
            && region.population >= 5 && region.population <= 2000
            && region.wood >= 5 && region.wood <= 150
            && region.stone >= 5 && region.stone <= 150
            && region.ore >= 5 && region.ore <= 150
            && region.food >= 5 && region.food <= 150
            && region.sites >= 0 && region.sites <= SIMCORE_REGION_MAX_SITES
            && region.garrison >= 3 && region.garrison <= 12;
        total += region.population;
    }
    if (out_total) {
        *out_total = total;
    }
    return ok;
}

static int world_events_are_varied(void) {
    simcore_world_t *world = new_world(2027);
    simcore_longterm_view_t view = { 0 };
    uint32_t total = 0;
    int ok = world
        && simcore_longterm_run(world, 0, 10000, SIMCORE_LONGTERM_ENVIRONMENT, &view)
            == SIMCORE_OK
        && view.world_events > 0 && view.disasters > 0
        && view.wars == 0 && view.trades == 0 && view.migrations == 0
        && view.foundings == 0 && view.settlements == 0
        && view.conquests == 0 && view.secessions == 0
        && view.module_years == 10000u
        && bounded(world, &total) && total == view.population_end;
    simcore_destroy(world);
    return ok;
}

static int war_has_loot_and_damage(void) {
    uint32_t wars = 0, loot = 0, damage = 0, conquests = 0;
    for (uint64_t seed = 1; seed <= 8; ++seed) {
        simcore_world_t *world = new_world(seed);
        simcore_longterm_view_t view = { 0 };
        uint32_t total = 0;
        int ok = world
            && simcore_longterm_run(world, 0, 2000, SIMCORE_LONGTERM_FACTION_EVENTS, &view)
                == SIMCORE_OK
            && bounded(world, &total) && total == view.population_end;
        if (!ok) {
            simcore_destroy(world);
            return 0;
        }
        wars += view.wars;
        loot += view.war_loot;
        damage += view.war_damage;
        conquests += view.conquests;
        simcore_destroy(world);
    }
    return wars > 0 && loot > 0 && damage > 0 && conquests > 0;
}

static int war_only_extremes_stay_bounded(void) {
    simcore_world_t *world = new_world(999);
    simcore_longterm_view_t view = { 0 };
    uint32_t total = 0;
    int ok = world
        && simcore_longterm_run(world, 0, SIMCORE_LONGTERM_MAX_YEARS,
                                SIMCORE_LONGTERM_FACTION_EVENTS, &view) == SIMCORE_OK
        && view.wars > 0 && view.war_loot > 0 && view.war_damage > 0
        && view.trades == 0 && view.disasters == 0 && view.world_events == 0
        && view.migrations == 0 && bounded(world, &total)
        && total == view.population_end;
    simcore_destroy(world);
    return ok;
}

static int world_trace_counts_all_effects(void) {
    const int32_t years = 2000;
    simcore_world_t *world = new_world(4242);
    simcore_longterm_view_t view = { 0 };
    simcore_longterm_record_t *records = calloc((size_t)years, sizeof(*records));
    int ok = world && records
        && simcore_longterm_run_traced(world, 0, years, SIMCORE_LONGTERM_ALL,
                                       &view, records, (uint32_t)years) == SIMCORE_OK
        && view.years_run == (uint32_t)years
        && view.module_years == (uint32_t)years * 4u;
    uint32_t world_events = 0, loot = 0, damage = 0, hungry = 0;
    for (int32_t i = 0; ok && i < years; ++i) {
        world_events += records[i].world_events;
        loot += records[i].war_loot;
        damage += records[i].war_damage;
        hungry += records[i].hungry_wars;
        ok = records[i].year == i + 1 && records[i].chain != 0;
    }
    ok = ok && world_events == view.world_events
        && loot == view.war_loot && damage == view.war_damage
        && hungry == view.hungry_wars
        && world_events > 0 && loot > 0 && damage > 0
        && records[years - 1].chain == view.trace_digest
        && records[years - 1].population == view.population_end;
    free(records);
    simcore_destroy(world);
    return ok;
}

/* Der eigentliche Überlappungsnachweis: Ein Lauf mit allen Modulen, in dem
   Weltlage, Krieg, Wetter, Handel und Wanderung im selben Jahr auftreten.
   Jeder Regionssatz muss ohne Rest aufgehen. */
static int region_causes_add_up(void) {
    const int32_t years = 10000;
    const int32_t start_year = 60;
    const uint32_t region_count = (uint32_t)years * SIMCORE_MAX_REGIONS;
    /* Seed 11: hier treffen sich in einem Jahr Weltlage, Krieg, Handel,
       Wanderung, Umwelt und Seuche. Der Test braucht die Ueberschneidung. */
    simcore_world_t *world = new_world(11);
    simcore_longterm_view_t view = { 0 };
    simcore_longterm_record_t *records = calloc((size_t)years, sizeof(*records));
    simcore_longterm_region_record_t *regions =
        calloc(region_count, sizeof(*regions));
    int ok = world && records && regions
        && simcore_longterm_run_regions(world, start_year, years, SIMCORE_LONGTERM_ALL,
                                        &view, records, (uint32_t)years,
                                        regions, region_count) == SIMCORE_OK
        && view.years_run == (uint32_t)years
        && view.region_years == region_count
        && view.trace_digest != 0;
    int overlap_year = -1;
    for (int32_t i = 0; ok && i < years; ++i) {
        ok = records[i].year == start_year + i + 1;
        for (uint32_t r = 0; r < SIMCORE_MAX_REGIONS && ok; ++r) {
            const simcore_longterm_region_record_t *row =
                &regions[(size_t)i * SIMCORE_MAX_REGIONS + r];
            int64_t population = row->population_start;
            for (uint32_t cause = 0; cause < SIMCORE_LONGTERM_CAUSE_COUNT; ++cause) {
                population += row->population_cause[cause];
            }
            ok = population == (int64_t)row->population_end
                && row->population_end >= 5 && row->population_end <= 2000
                && row->sites_end <= 4u && row->garrison_end >= 3u
                && row->garrison_end <= 12u;
            for (uint32_t resource = 0; resource < SIMCORE_LONGTERM_REGION_RESOURCES
                 && ok; ++resource) {
                int64_t amount = row->resources_start[resource];
                for (uint32_t cause = 0; cause < SIMCORE_LONGTERM_CAUSE_COUNT; ++cause) {
                    amount += row->resources_cause[cause][resource];
                }
                ok = amount == (int64_t)row->resources_end[resource]
                    && row->resources_end[resource] >= 5
                    && row->resources_end[resource] <= 150;
            }
        }
        int environment = 0;
        int plague = 0;
        for (uint32_t r = 0; r < SIMCORE_MAX_REGIONS; ++r) {
            const simcore_longterm_region_record_t *row =
                &regions[(size_t)i * SIMCORE_MAX_REGIONS + r];
            for (uint32_t resource = 0; resource < SIMCORE_LONGTERM_REGION_RESOURCES; ++resource) {
                environment = environment
                    || row->resources_cause[SIMCORE_LONGTERM_CAUSE_WEATHER][resource] != 0;
            }
            plague = plague
                || row->population_cause[SIMCORE_LONGTERM_CAUSE_WORLD_EVENT] < 0;
        }
        if (records[i].world_events > 0 && records[i].wars > 0
            && records[i].trades > 0 && records[i].migrations > 0
            && environment && plague) {
            overlap_year = records[i].year;
        }
    }
    ok = ok && overlap_year >= 0 && view.hungry_wars > 0
        && view.war_loot > 0 && view.war_damage > 0
        && records[years - 1].chain == view.trace_digest;
    free(regions);
    free(records);
    simcore_destroy(world);
    return ok;
}

void run_longterm_world_tests(void) {
    CHECK("longterm: world events are varied", world_events_are_varied());
    CHECK("longterm: war loots and destroys", war_has_loot_and_damage());
    CHECK("longterm: war-only extremes stay bounded", war_only_extremes_stay_bounded());
    CHECK("longterm: world trace counts all effects", world_trace_counts_all_effects());
    CHECK("longterm: region causes add up under overlap", region_causes_add_up());
}
