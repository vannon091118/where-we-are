/* Prüfungen für den sichtbaren Einstieg: Startbedingungen, Vorprüfung,
   Startlauf bis Zieljahr und Spielbarkeit danach.

   Geprüft wird, dass die Vorprüfung den Aufrufer nicht anfasst, dass sie
   dieselben Zahlen liefert wie ein echter Jahreslauf, dass Jahr 0 die Bilanz
   der Vorgeschichte ist, dass ein Lauf bis Jahr N dem Langzeitpfad gleicht und
   dass die Welt danach weiter tickt. */
#include "test_harness.h"

#include <string.h>

static simcore_config_t standard_config(uint64_t seed) {
    simcore_config_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.seed = seed;
    cfg.tick_length = 10;
    cfg.ticks_per_day = 144;
    cfg.food_per_day_milli = 42000;
    cfg.food_resource = SIMCORE_RES_BERRY;
    cfg.citizen_ration_milli = 875;
    cfg.hunger_per_day = 1000;
    cfg.rest_per_day = 400;
    cfg.eat_threshold = 700;
    cfg.rest_threshold = 300;
    return cfg;
}

static simcore_world_t *world_from(const simcore_config_t *cfg) {
    simcore_world_t *world = NULL;
    if (simcore_create(&world) != SIMCORE_OK) {
        return NULL;
    }
    if (simcore_init(world, cfg) != SIMCORE_OK) {
        simcore_destroy(world);
        return NULL;
    }
    return world;
}

static uint64_t region_signature(const simcore_world_t *world) {
    uint64_t value = UINT64_C(1469598103934665603);
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_view_t view;
        memset(&view, 0, sizeof(view));
        if (simcore_get_region(world, i, &view) != SIMCORE_OK) {
            return 0;
        }
        value = (value ^ (uint64_t)(uint32_t)view.faction) * UINT64_C(1099511628211);
        value = (value ^ view.population) * UINT64_C(1099511628211);
        value = (value ^ (uint64_t)(uint32_t)view.sites) * UINT64_C(1099511628211);
    }
    return value;
}

static int check_leaves_world_untouched(void) {
    simcore_config_t cfg = standard_config(31);
    simcore_world_t *world = world_from(&cfg);
    if (!world) {
        return 0;
    }
    uint64_t before = region_signature(world);
    simcore_viability_t verdict;
    memset(&verdict, 0, sizeof(verdict));
    simcore_result_t status = simcore_check_start(&cfg, 120, &verdict);
    uint64_t after = region_signature(world);
    int ok = status == SIMCORE_OK && before == after && verdict.viable == 1
        && verdict.population_end > 0 && verdict.years == 120;
    simcore_destroy(world);
    return ok;
}

static int check_matches_real_run(void) {
    simcore_config_t cfg = standard_config(31);
    simcore_viability_t verdict;
    memset(&verdict, 0, sizeof(verdict));
    simcore_world_t *world = world_from(&cfg);
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    int ok = world != NULL
        && simcore_check_start(&cfg, 120, &verdict) == SIMCORE_OK
        && simcore_longterm_run(world, 0, 120, SIMCORE_LONGTERM_ALL, &view) == SIMCORE_OK
        && verdict.population_start == (int32_t)view.population_start
        && verdict.population_end == (int32_t)view.population_end
        && verdict.extinctions == (int32_t)view.extinctions;
    simcore_destroy(world);
    return ok;
}

static int year_zero_is_prehistory(void) {
    simcore_config_t cfg = standard_config(31);
    simcore_world_t *world = NULL;
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    int ok = simcore_create(&world) == SIMCORE_OK
        && simcore_start_world(world, &cfg, 0, &view) == SIMCORE_OK
        && view.years_run == 0 && view.population_end > 0 && view.factions_alive > 0;
    simcore_destroy(world);
    return ok;
}

static int start_matches_longterm_path(void) {
    simcore_config_t cfg = standard_config(77);
    simcore_world_t *started = NULL;
    simcore_world_t *manual = world_from(&cfg);
    simcore_longterm_view_t a;
    simcore_longterm_view_t b;
    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    int ok = manual != NULL && simcore_create(&started) == SIMCORE_OK
        && simcore_start_world(started, &cfg, 300, &a) == SIMCORE_OK
        && simcore_longterm_run(manual, 0, 300, SIMCORE_LONGTERM_ALL, &b) == SIMCORE_OK
        && a.years_run == 300 && b.years_run == 300
        && a.population_end == b.population_end
        && region_signature(started) == region_signature(manual);
    simcore_destroy(started);
    simcore_destroy(manual);
    return ok;
}

static int world_stays_playable(void) {
    simcore_config_t cfg = standard_config(9);
    simcore_world_t *world = NULL;
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    int ok = simcore_create(&world) == SIMCORE_OK
        && simcore_start_world(world, &cfg, 50, &view) == SIMCORE_OK;
    uint8_t before[32];
    uint8_t after[32];
    memset(before, 0, sizeof(before));
    memset(after, 0, sizeof(after));
    ok = ok && simcore_get_hash(world, before) == SIMCORE_OK
        && simcore_tick(world, 10) == SIMCORE_OK
        && simcore_get_hash(world, after) == SIMCORE_OK;
    simcore_destroy(world);
    return ok && memcmp(before, after, sizeof(before)) != 0;
}

/* Das Jahr kommt aus dem Kern, nicht aus dem Host. */
static int year_comes_from_core(void) {
    simcore_config_t cfg = standard_config(31);
    simcore_world_t *world = NULL;
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    int32_t year = -1;
    int ok = simcore_create(&world) == SIMCORE_OK
        && simcore_start_world(world, &cfg, 0, &view) == SIMCORE_OK
        && simcore_get_year(world, &year) == SIMCORE_OK && year == 0;
    simcore_destroy(world);
    world = NULL;
    ok = ok && simcore_create(&world) == SIMCORE_OK
        && simcore_start_world(world, &cfg, 300, &view) == SIMCORE_OK
        && simcore_get_year(world, &year) == SIMCORE_OK && year == 300;
    ok = ok && simcore_tick(world, cfg.ticks_per_day * 360) == SIMCORE_OK
        && simcore_get_year(world, &year) == SIMCORE_OK && year == 301;
    simcore_destroy(world);
    return ok;
}

static int thousand_years_stay_in_bounds(void) {
    simcore_config_t cfg = standard_config(5);
    simcore_world_t *world = NULL;
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    int ok = simcore_create(&world) == SIMCORE_OK
        && simcore_start_world(world, &cfg, 1000, &view) == SIMCORE_OK
        && view.years_run == 1000 && view.population_end > 0;
    simcore_destroy(world);
    return ok;
}

static int bad_starts_are_rejected(void) {
    simcore_config_t cfg = standard_config(3);
    simcore_viability_t verdict;
    memset(&verdict, 0, sizeof(verdict));
    simcore_world_t *world = NULL;
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    simcore_config_t kaputt = cfg;
    kaputt.ticks_per_day = 0;
    int ok = simcore_check_start(&cfg, 0, &verdict) == SIMCORE_ERR_INVALID_ARG
        && simcore_check_start(&cfg, -5, &verdict) == SIMCORE_ERR_INVALID_ARG
        && simcore_check_start(NULL, 10, &verdict) == SIMCORE_ERR_INVALID_ARG
        && simcore_check_start(&cfg, 10, NULL) == SIMCORE_ERR_INVALID_ARG
        && simcore_check_start(&kaputt, 50, &verdict) != SIMCORE_OK
        && verdict.viable == 0
        && simcore_create(&world) == SIMCORE_OK
        && simcore_start_world(world, &cfg, -1, &view) == SIMCORE_ERR_INVALID_ARG
        && simcore_start_world(world, &cfg, 100001, &view) == SIMCORE_ERR_INVALID_ARG;
    simcore_destroy(world);
    return ok;
}

void run_world_start_tests(void) {
    CHECK("start: check leaves world untouched", check_leaves_world_untouched());
    CHECK("start: check matches real year run", check_matches_real_run());
    CHECK("start: year 0 is prehistory balance", year_zero_is_prehistory());
    CHECK("start: start equals longterm path", start_matches_longterm_path());
    CHECK("start: world stays playable", world_stays_playable());
    CHECK("start: 1000 years stay in bounds", thousand_years_stay_in_bounds());
    CHECK("start: bad starts are rejected", bad_starts_are_rejected());
    CHECK("start: year comes from core", year_comes_from_core());
}
