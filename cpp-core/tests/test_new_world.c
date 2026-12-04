/* Ohne Fenster: Vorpruefung, Jahr fuer Jahr, Uebergabe. Dieselben Kernaufrufe
   wie der Host, damit der Ablauf im Gate laeuft und nicht nur am Bildschirm.

   Geprueft wird, dass tote Gewichte abgelehnt werden, dass der Jahreslauf das
   Jahr im Kern weiterstellt und die Welt dabei veraendert, und dass dieselbe
   Welt nach der Uebergabe als Spiel weiter tickt. */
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

static uint32_t welt_summen(const simcore_world_t *world, uint32_t *sites) {
    uint32_t regions = 0;
    uint32_t population = 0;
    *sites = 0;
    if (simcore_get_region_count(world, &regions) != SIMCORE_OK) return 0;
    for (uint32_t i = 0; i < regions; ++i) {
        simcore_region_view_t region;
        memset(&region, 0, sizeof(region));
        if (simcore_get_region(world, i, &region) != SIMCORE_OK) continue;
        population += region.population;
        *sites += region.sites;
    }
    return population;
}

/* Tote Gewichtung: keine Nahrung, kein dauerhaftes Leben. Die Vorpruefung
   sagt nein; es wird keine Welt gestartet. */
static int preflight_lehnt_tote_gewichte_ab(void) {
    simcore_config_t cfg = standard_config(31);
    cfg.food_per_day_milli = 0;
    simcore_viability_t verdict;
    memset(&verdict, 0, sizeof(verdict));
    int ok = simcore_check_start(&cfg, 1000, &verdict) == SIMCORE_OK
        && verdict.viable == 0 && verdict.extinctions >= 1;
    return ok;
}

/* Lebendige Gewichtung: Jahr 0, ein Jahreslauf je Jahr, danach Uebergabe. */
static int jahreslauf_und_uebergabe(void) {
    simcore_config_t cfg = standard_config(31);
    simcore_viability_t verdict;
    memset(&verdict, 0, sizeof(verdict));
    if (simcore_check_start(&cfg, 120, &verdict) != SIMCORE_OK
        || verdict.viable != 1) {
        return 0;
    }
    simcore_world_t *world = NULL;
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    if (simcore_create(&world) != SIMCORE_OK
        || simcore_start_world(world, &cfg, 0, &view) != SIMCORE_OK) {
        simcore_destroy(world);
        return 0;
    }
    int32_t jahr = -1;
    uint32_t sites0 = 0;
    uint32_t pop0 = welt_summen(world, &sites0);
    int ok = simcore_get_year(world, &jahr) == SIMCORE_OK && jahr == 0
        && pop0 > 0 && view.years_run == 0;
    for (int32_t ziel = 1; ok && ziel <= 30; ++ziel) {
        memset(&view, 0, sizeof(view));
        ok = simcore_longterm_run(world, ziel - 1, 1, SIMCORE_LONGTERM_ALL,
                                  &view) == SIMCORE_OK
            && simcore_get_year(world, &jahr) == SIMCORE_OK && jahr == ziel;
    }
    uint32_t sites30 = 0;
    uint32_t pop30 = welt_summen(world, &sites30);
    ok = ok && pop30 > 0 && (pop30 != pop0 || sites30 != sites0);
    uint8_t vorher[32];
    uint8_t nachher[32];
    ok = ok && simcore_get_hash(world, vorher) == SIMCORE_OK
        && simcore_tick(world, cfg.ticks_per_day * 2) == SIMCORE_OK
        && simcore_get_hash(world, nachher) == SIMCORE_OK
        && memcmp(vorher, nachher, sizeof(vorher)) != 0
        && simcore_get_year(world, &jahr) == SIMCORE_OK && jahr == 30;
    simcore_destroy(world);
    return ok;
}

/* Zieljahr 0: kein Jahreslauf, die Welt steht sofort als Spiel bereit. */
static int zieljahr_null_startet_sofort(void) {
    simcore_config_t cfg = standard_config(31);
    simcore_world_t *world = NULL;
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    int32_t jahr = -1;
    uint32_t sites = 0;
    int ok = simcore_create(&world) == SIMCORE_OK
        && simcore_start_world(world, &cfg, 0, &view) == SIMCORE_OK
        && simcore_get_year(world, &jahr) == SIMCORE_OK && jahr == 0
        && welt_summen(world, &sites) > 0
        && simcore_tick(world, cfg.ticks_per_day) == SIMCORE_OK;
    simcore_destroy(world);
    return ok;
}

void run_new_world_tests(void) {
    CHECK("neue Welt: tote Gewichte werden abgelehnt",
          preflight_lehnt_tote_gewichte_ab());
    CHECK("neue Welt: Jahreslauf bis 30 und Uebergabe",
          jahreslauf_und_uebergabe());
    CHECK("neue Welt: Zieljahr 0 startet sofort", zieljahr_null_startet_sofort());
}
