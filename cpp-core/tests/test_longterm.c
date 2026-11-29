/* Prüfungen der Langzeit-Welt.

   Geprüft werden Determinismus, Chunking (ein Lauf gegen viele Läufe),
   Wirkung der Module, Schutz des Spielerbesitzes, harte Grenzen, Streuung
   über Seeds und die Abweisung ungültiger Pläne. */
#include "test_harness.h"

#include <stdlib.h>
#include <string.h>

static int same_regions(const simcore_world_t *left, const simcore_world_t *right) {
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_view_t a = { 0 };
        simcore_region_view_t b = { 0 };
        if (simcore_get_region(left, i, &a) != SIMCORE_OK
            || simcore_get_region(right, i, &b) != SIMCORE_OK) {
            return 0;
        }
        if (a.faction != b.faction || a.population != b.population
            || a.sites != b.sites || a.wood != b.wood || a.stone != b.stone
            || a.ore != b.ore || a.food != b.food || a.garrison != b.garrison) {
            return 0;
        }
    }
    return 1;
}

static uint64_t signature(const simcore_world_t *world) {
    uint64_t value = UINT64_C(1469598103934665603);
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_view_t view = { 0 };
        if (simcore_get_region(world, i, &view) != SIMCORE_OK) {
            return 0;
        }
        value = (value ^ (uint64_t)(uint32_t)view.faction) * UINT64_C(1099511628211);
        value = (value ^ view.population) * UINT64_C(1099511628211);
        value = (value ^ (uint64_t)(uint32_t)view.wood) * UINT64_C(1099511628211);
        value = (value ^ (uint64_t)(uint32_t)view.stone) * UINT64_C(1099511628211);
        value = (value ^ (uint64_t)(uint32_t)view.ore) * UINT64_C(1099511628211);
        value = (value ^ (uint64_t)(uint32_t)view.food) * UINT64_C(1099511628211);
    }
    return value;
}

static int same_counts(const simcore_longterm_view_t *a, const simcore_longterm_view_t *b) {
    return a->wars == b->wars && a->conquests == b->conquests
        && a->secessions == b->secessions && a->foundings == b->foundings
        && a->settlements == b->settlements && a->migrations == b->migrations
        && a->trades == b->trades
        && a->disasters == b->disasters && a->extinctions == b->extinctions
        && a->world_events == b->world_events
        && a->war_loot == b->war_loot && a->war_damage == b->war_damage
        && a->population_end == b->population_end;
}

static int longterm_is_deterministic(void) {
    simcore_world_t *left = new_world(4242);
    simcore_world_t *right = new_world(4242);
    simcore_longterm_view_t a = { 0 };
    simcore_longterm_view_t b = { 0 };
    int ok = left && right
        && simcore_longterm_run(left, 0, 500, SIMCORE_LONGTERM_ALL, &a) == SIMCORE_OK
        && simcore_longterm_run(right, 0, 500, SIMCORE_LONGTERM_ALL, &b) == SIMCORE_OK
        && same_regions(left, right) && same_counts(&a, &b);
    simcore_destroy(left);
    simcore_destroy(right);
    return ok;
}

static int longterm_chunking_is_equal(void) {
    simcore_world_t *left = new_world(777);
    simcore_world_t *right = new_world(777);
    simcore_longterm_view_t whole = { 0 };
    simcore_longterm_view_t part = { 0 };
    simcore_longterm_view_t sum = { 0 };
    int ok = left && right
        && simcore_longterm_run(left, 0, 400, SIMCORE_LONGTERM_ALL, &whole) == SIMCORE_OK;
    for (int32_t chunk = 0; ok && chunk < 4; ++chunk) {
        ok = simcore_longterm_run(right, chunk * 100, 100, SIMCORE_LONGTERM_ALL, &part)
            == SIMCORE_OK;
        sum.wars += part.wars;
        sum.conquests += part.conquests;
        sum.secessions += part.secessions;
        sum.foundings += part.foundings;
        sum.settlements += part.settlements;
        sum.migrations += part.migrations;
        sum.trades += part.trades;
        sum.disasters += part.disasters;
        sum.extinctions += part.extinctions;
        sum.world_events += part.world_events;
        sum.war_loot += part.war_loot;
        sum.war_damage += part.war_damage;
        sum.population_end = part.population_end;
    }
    ok = ok && same_regions(left, right) && same_counts(&whole, &sum);
    simcore_destroy(left);
    simcore_destroy(right);
    return ok;
}

static int longterm_modules_change_the_world(void) {
    simcore_world_t *quiet = new_world(31337);
    simcore_world_t *busy = new_world(31337);
    simcore_longterm_view_t view = { 0 };
    int ok = quiet && busy
        && simcore_longterm_run(quiet, 0, 1000, 0, &view) == SIMCORE_OK
        && simcore_longterm_run(busy, 0, 1000, SIMCORE_LONGTERM_ALL, &view) == SIMCORE_OK
        && !same_regions(quiet, busy) && signature(quiet) != signature(busy);
    simcore_destroy(quiet);
    simcore_destroy(busy);
    return ok;
}

static int longterm_keeps_player_land(void) {
    simcore_world_t *world = new_world(2026);
    uint32_t home = 0;
    simcore_longterm_view_t view = { 0 };
    int ok = world && simcore_get_home_region(world, &home) == SIMCORE_OK
        && simcore_longterm_run(world, 0, 2000, SIMCORE_LONGTERM_ALL, &view) == SIMCORE_OK;
    simcore_region_view_t home_view = { 0 };
    ok = ok && simcore_get_region(world, home, &home_view) == SIMCORE_OK
        && home_view.faction == SIMCORE_FACTION_PLAYER
        && view.regions[SIMCORE_FACTION_PLAYER] == 1u;
    for (uint32_t i = 0; ok && i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_view_t region = { 0 };
        ok = simcore_get_region(world, i, &region) == SIMCORE_OK
            && (region.faction != SIMCORE_FACTION_PLAYER || i == home);
    }
    simcore_destroy(world);
    return ok;
}

static int longterm_stays_in_bounds(void) {
    simcore_world_t *world = new_world(99);
    simcore_longterm_view_t view = { 0 };
    int ok = world
        && simcore_longterm_run(world, 0, SIMCORE_LONGTERM_MAX_YEARS, SIMCORE_LONGTERM_ALL,
                                &view) == SIMCORE_OK
        && view.end_year == SIMCORE_LONGTERM_MAX_YEARS
        && view.population_start > 0 && view.population_end > 0
        && view.factions_alive <= 3u;
    uint32_t total = 0;
    for (uint32_t i = 0; ok && i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_view_t region = { 0 };
        ok = simcore_get_region(world, i, &region) == SIMCORE_OK
            && region.population >= 5 && region.population <= 2000
            && region.wood >= 5 && region.wood <= 150
            && region.stone >= 5 && region.stone <= 150
            && region.ore >= 5 && region.ore <= 150
            && region.food >= 5 && region.food <= 150
            && region.sites >= 0 && region.sites <= 4
            && region.garrison >= 3 && region.garrison <= 12;
        total += region.population;
    }
    ok = ok && total == view.population_end;
    simcore_destroy(world);
    return ok;
}

static int longterm_seeds_diverge(void) {
    uint64_t seen[3] = { 0, 0, 0 };
    for (int index = 0; index < 3; ++index) {
        simcore_world_t *world = new_world((uint64_t)(100 + index));
        simcore_longterm_view_t view = { 0 };
        int ok = world
            && simcore_longterm_run(world, 0, 1000, SIMCORE_LONGTERM_ALL, &view) == SIMCORE_OK;
        if (!ok) {
            simcore_destroy(world);
            return 0;
        }
        seen[index] = signature(world);
        simcore_destroy(world);
    }
    return seen[0] != seen[1] && seen[1] != seen[2] && seen[0] != seen[2];
}

static int longterm_rejects_bad_plans(void) {
    simcore_world_t *fresh = NULL;
    simcore_world_t *world = new_world(5);
    simcore_longterm_view_t view = { 0 };
    int ok = simcore_create(&fresh) == SIMCORE_OK
        && simcore_longterm_run(fresh, 0, 1, 0, &view) == SIMCORE_ERR_NOT_INITIALIZED
        && simcore_longterm_run(NULL, 0, 1, 0, &view) == SIMCORE_ERR_INVALID_ARG
        && simcore_longterm_run(world, -1, 1, 0, &view) == SIMCORE_ERR_INVALID_ARG
        && simcore_longterm_run(world, 0, -1, 0, &view) == SIMCORE_ERR_INVALID_ARG
        && simcore_longterm_run(world, 0, 1, 16u, &view) == SIMCORE_ERR_INVALID_ARG
        && simcore_longterm_run(world, SIMCORE_LONGTERM_MAX_YEARS, 1, 0, &view)
            == SIMCORE_ERR_INVALID_ARG
        && simcore_longterm_run(world, 0, 1, 0, NULL) == SIMCORE_ERR_INVALID_ARG;
    simcore_destroy(fresh);
    simcore_destroy(world);
    return ok;
}

static int longterm_reports_events(void) {
    simcore_world_t *world = new_world(4711);
    simcore_longterm_view_t view = { 0 };
    int ok = world
        && simcore_longterm_run(world, 0, 2000, SIMCORE_LONGTERM_ALL, &view) == SIMCORE_OK
        && view.start_year == 0 && view.end_year == 2000
        && view.modules == (uint32_t)SIMCORE_LONGTERM_ALL
        && view.population_start > 0 && view.population_end > 0
        && view.regions[0] + view.regions[1] + view.regions[2]
            + view.regions[3] + view.regions[4] == SIMCORE_MAX_REGIONS
        && view.wars + view.trades + view.disasters + view.migrations
            + view.foundings + view.settlements + view.conquests + view.secessions
            + view.world_events > 0;
    simcore_destroy(world);
    return ok;
}

static int longterm_sequential_additions_matter(void) {
    simcore_world_t *sequential = new_world(808);
    simcore_world_t *direct = new_world(808);
    simcore_longterm_view_t view = { 0 };
    int ok = sequential && direct
        && simcore_longterm_run(sequential, 0, 500, 0, &view) == SIMCORE_OK
        && simcore_longterm_run(sequential, 500, 500, SIMCORE_LONGTERM_ALL, &view) == SIMCORE_OK
        && simcore_longterm_run(direct, 0, 1000, SIMCORE_LONGTERM_ALL, &view) == SIMCORE_OK
        && signature(sequential) != signature(direct);
    simcore_destroy(sequential);
    simcore_destroy(direct);
    return ok;
}

/* Jedes Jahr muss einen Satz haben; die Summe der Satzzähler muss die Bilanz
   ergeben. Das ist der Nachweis, dass 10.000 Jahre nicht nur eine Zahl sind. */
static int longterm_trace_covers_every_year(void) {
    const int32_t years = 1000;
    simcore_world_t *world = new_world(2027);
    simcore_longterm_view_t view = { 0 };
    simcore_longterm_record_t *records = calloc((size_t)years, sizeof(*records));
    int ok = world && records
        && simcore_longterm_run_traced(world, 0, years, SIMCORE_LONGTERM_ALL,
                                       &view, records, (uint32_t)years) == SIMCORE_OK
        && view.years_run == (uint32_t)years
        && view.region_years == (uint32_t)years * SIMCORE_MAX_REGIONS
        && view.module_years == (uint32_t)years * 4u
        && view.trace_digest != 0;
    uint32_t wars = 0, trades = 0, disasters = 0, migrations = 0;
    uint32_t world_events = 0, war_loot = 0, war_damage = 0, hungry_wars = 0;
    for (int32_t i = 0; ok && i < years; ++i) {
        const simcore_longterm_record_t *record = &records[i];
        ok = record->year == i + 1 && record->population > 0
            && record->region_hash != 0 && record->chain != 0
            && (i == 0 || record->chain != records[i - 1].chain);
        wars += record->wars;
        trades += record->trades;
        disasters += record->disasters;
        migrations += record->migrations;
        world_events += record->world_events;
        war_loot += record->war_loot;
        war_damage += record->war_damage;
        hungry_wars += record->hungry_wars;
    }
    ok = ok && wars == view.wars && trades == view.trades
        && disasters == view.disasters && migrations == view.migrations
        && world_events == view.world_events && war_loot == view.war_loot
        && war_damage == view.war_damage && hungry_wars == view.hungry_wars
        && records[years - 1].population == view.population_end
        && records[years - 1].chain == view.trace_digest;
    free(records);
    simcore_destroy(world);
    return ok;
}

static int longterm_trace_is_stable(void) {
    const int32_t years = 600;
    simcore_world_t *left = new_world(606);
    simcore_world_t *right = new_world(606);
    simcore_longterm_view_t a = { 0 };
    simcore_longterm_view_t b = { 0 };
    simcore_longterm_record_t *ra = calloc((size_t)years, sizeof(*ra));
    simcore_longterm_record_t *rb = calloc((size_t)years, sizeof(*rb));
    int ok = left && right && ra && rb
        && simcore_longterm_run_traced(left, 0, years, SIMCORE_LONGTERM_ALL,
                                       &a, ra, (uint32_t)years) == SIMCORE_OK
        && simcore_longterm_run_traced(right, 0, years, SIMCORE_LONGTERM_ALL,
                                       &b, rb, (uint32_t)years) == SIMCORE_OK
        && a.trace_digest == b.trace_digest
        && memcmp(ra, rb, (size_t)years * sizeof(*ra)) == 0;
    free(ra);
    free(rb);
    simcore_destroy(left);
    simcore_destroy(right);
    return ok;
}

static int longterm_trace_rejects_short_buffer(void) {
    simcore_world_t *world = new_world(55);
    simcore_longterm_view_t view = { 0 };
    simcore_longterm_record_t records[9];
    uint64_t before = world ? signature(world) : 0;
    int ok = world
        && simcore_longterm_run_traced(world, 0, 10, SIMCORE_LONGTERM_ALL,
                                       &view, records, 9u) == SIMCORE_ERR_INVALID_ARG
        && signature(world) == before;
    simcore_destroy(world);
    return ok;
}

/* Ein Modul darf nur seine eigenen Zähler bewegen. Das schließt aus, dass
   versehentlich alle vier Pfade auf einmal laufen. */
static int longterm_modules_stay_isolated(void) {
    const int32_t years = 5000;
    simcore_world_t *environment = new_world(8081);
    simcore_world_t *npc = new_world(8082);
    simcore_world_t *trade = new_world(8083);
    simcore_world_t *faction = new_world(8084);
    simcore_longterm_view_t env = { 0 }, n = { 0 }, t = { 0 }, f = { 0 };
    int ok = environment && npc && trade && faction
        && simcore_longterm_run(environment, 0, years, SIMCORE_LONGTERM_ENVIRONMENT, &env)
            == SIMCORE_OK
        && simcore_longterm_run(npc, 0, years, SIMCORE_LONGTERM_NPC_ACTIONS, &n)
            == SIMCORE_OK
        && simcore_longterm_run(trade, 0, years, SIMCORE_LONGTERM_CARAVANS, &t)
            == SIMCORE_OK
        && simcore_longterm_run(faction, 0, years, SIMCORE_LONGTERM_FACTION_EVENTS, &f)
            == SIMCORE_OK
        && env.wars == 0 && env.trades == 0 && env.foundings == 0
        && env.settlements == 0 && env.migrations == 0 && env.conquests == 0
        && env.secessions == 0 && env.module_years == (uint32_t)years
        && env.world_events > 0
        && n.wars == 0 && n.trades == 0 && n.disasters == 0 && n.foundings == 0
        && n.world_events == 0 && n.conquests == 0 && n.secessions == 0
        && t.wars == 0 && t.disasters == 0 && t.foundings == 0
        && t.settlements == 0 && t.migrations == 0 && t.conquests == 0
        && t.world_events == 0 && t.secessions == 0
        && f.trades == 0 && f.disasters == 0 && f.settlements == 0
        && f.migrations == 0 && f.world_events == 0
        && f.module_years == (uint32_t)years;
    simcore_destroy(environment);
    simcore_destroy(npc);
    simcore_destroy(trade);
    simcore_destroy(faction);
    return ok;
}

void run_longterm_tests(void) {
    CHECK("longterm: same plan, same world", longterm_is_deterministic());
    CHECK("longterm: chunks equal one run", longterm_chunking_is_equal());
    CHECK("longterm: modules change the world", longterm_modules_change_the_world());
    CHECK("longterm: player land is untouched", longterm_keeps_player_land());
    CHECK("longterm: 100000 years stay in bounds", longterm_stays_in_bounds());
    CHECK("longterm: seeds produce distinct worlds", longterm_seeds_diverge());
    CHECK("longterm: bad plans are rejected", longterm_rejects_bad_plans());
    CHECK("longterm: report counts real events", longterm_reports_events());
    CHECK("longterm: sequential module additions matter", longterm_sequential_additions_matter());
    CHECK("longterm: trace covers every year", longterm_trace_covers_every_year());
    CHECK("longterm: trace is stable", longterm_trace_is_stable());
    CHECK("longterm: trace rejects short buffer", longterm_trace_rejects_short_buffer());
    CHECK("longterm: modules stay isolated", longterm_modules_stay_isolated());
}
