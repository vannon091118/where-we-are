/* Ohne Fenster: Vorpruefung, Jahr fuer Jahr, Uebergabe. Dieselben Kernaufrufe
   wie der Host, damit der Ablauf im Gate laeuft und nicht nur am Bildschirm.

   Geprueft wird, dass tote Gewichte abgelehnt werden, dass der Jahreslauf das
   Jahr im Kern weiterstellt und die Welt dabei veraendert, und dass dieselbe
   Welt nach der Uebergabe als Spiel weiter tickt. */
#include "test_harness.h"

#include <stdlib.h>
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

/* Der Jahreslauf schreibt die Chronik selbst. Nach 300 Jahren stehen mehr
   Zeilen als nach 50, jede traegt ihr echtes Jahr, die Vorgeschichte bleibt
   negativ, und Save plus Laden erhalten die Liste samt Zustands-Hash. */
static int jahreslauf_schreibt_geschichte(void) {
    simcore_config_t cfg = standard_config(31);
    simcore_world_t *world = NULL;
    simcore_world_t *loaded = NULL;
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    if (simcore_create(&world) != SIMCORE_OK
        || simcore_start_world(world, &cfg, 0, &view) != SIMCORE_OK) {
        simcore_destroy(world);
        return 0;
    }
    uint32_t vorlauf = 0;
    uint32_t nach50 = 0;
    uint32_t nach300 = 0;
    int ok = simcore_get_history_count(world, &vorlauf) == SIMCORE_OK && vorlauf > 0;
    for (uint32_t i = 0; ok && i < vorlauf; ++i) {
        simcore_history_view_t entry;
        memset(&entry, 0, sizeof(entry));
        ok = simcore_get_history(world, i, &entry) == SIMCORE_OK && entry.year < 0;
    }
    for (int32_t jahr = 1; ok && jahr <= 300; ++jahr) {
        memset(&view, 0, sizeof(view));
        ok = simcore_longterm_run(world, jahr - 1, 1, SIMCORE_LONGTERM_ALL,
                                  &view) == SIMCORE_OK;
        if (jahr == 50) {
            ok = ok && simcore_get_history_count(world, &nach50) == SIMCORE_OK;
        }
    }
    ok = ok && simcore_get_history_count(world, &nach300) == SIMCORE_OK
        && nach300 > nach50 && nach50 > 0u;
    int32_t letztes = 301;
    uint32_t gespielt = 0;
    for (uint32_t i = 0; ok && i < nach300; ++i) {
        simcore_history_view_t entry;
        memset(&entry, 0, sizeof(entry));
        ok = simcore_get_history(world, i, &entry) == SIMCORE_OK;
        if (entry.year >= 0) {
            ok = ok && entry.year <= 300 && entry.year <= letztes;
            letztes = entry.year;
            gespielt += 1u;
        }
    }
    ok = ok && gespielt >= 10u;
    size_t size = 0;
    uint8_t *buffer = NULL;
    if (ok && simcore_save_size(world, &size) == SIMCORE_OK && size > 0) {
        buffer = (uint8_t *)malloc(size);
    }
    ok = ok && buffer != NULL && simcore_save(world, buffer, size) == SIMCORE_OK;
    uint8_t vorher[32];
    uint8_t nachher[32];
    memset(vorher, 0, sizeof(vorher));
    memset(nachher, 0, sizeof(nachher));
    ok = ok && simcore_get_hash(world, vorher) == SIMCORE_OK;
    if (ok && simcore_create(&loaded) == SIMCORE_OK
        && simcore_init(loaded, &cfg) == SIMCORE_OK
        && simcore_load(loaded, buffer, size) == SIMCORE_OK) {
        uint32_t nachher_anzahl = 0;
        simcore_history_view_t alt;
        simcore_history_view_t neu;
        memset(&alt, 0, sizeof(alt));
        memset(&neu, 0, sizeof(neu));
        ok = simcore_get_history_count(loaded, &nachher_anzahl) == SIMCORE_OK
            && nachher_anzahl == nach300
            && simcore_get_history(world, 0, &alt) == SIMCORE_OK
            && simcore_get_history(loaded, 0, &neu) == SIMCORE_OK
            && alt.year == neu.year && alt.kind == neu.kind
            && alt.region == neu.region && alt.faction == neu.faction
            && simcore_get_hash(loaded, nachher) == SIMCORE_OK
            && memcmp(vorher, nachher, sizeof(vorher)) == 0;
    } else {
        ok = 0;
    }
    free(buffer);
    simcore_destroy(loaded);
    simcore_destroy(world);
    return ok;
}

/* Die Vorgeschichte zaehlt rueckwaerts. Der Fall prueft mehrere Seeds, weil
   erst der Ausgleich am Ende der Jahre Zeilen schreibt und der nur bei
   manchen Saaten zuschlaegt; ein Seed allein deckt die Stelle nicht ab. */
static int vorgeschichte_zaehlt_rueckwaerts(void) {
    static const uint64_t seeds[] = { 7u, 12u, 31u, 44u, 101u, 2026u };
    for (size_t s = 0; s < sizeof(seeds) / sizeof(seeds[0]); ++s) {
        simcore_config_t cfg = standard_config(seeds[s]);
        simcore_world_t *world = NULL;
        if (simcore_create(&world) != SIMCORE_OK
            || simcore_init(world, &cfg) != SIMCORE_OK) {
            simcore_destroy(world);
            return 0;
        }
        uint32_t count = 0;
        int ok = simcore_get_history_count(world, &count) == SIMCORE_OK && count > 0;
        for (uint32_t i = 0; ok && i < count; ++i) {
            simcore_history_view_t entry;
            memset(&entry, 0, sizeof(entry));
            ok = simcore_get_history(world, i, &entry) == SIMCORE_OK
                && entry.year < 0 && entry.year >= -SIMCORE_HISTORY_YEARS;
        }
        simcore_history_view_t newest;
        memset(&newest, 0, sizeof(newest));
        ok = ok && simcore_get_history(world, 0, &newest) == SIMCORE_OK
            && newest.kind == SIMCORE_HISTORY_ARRIVAL
            && newest.year == SIMCORE_PREHISTORY_LAST_YEAR;
        simcore_destroy(world);
        if (!ok) {
            return 0;
        }
    }
    return 1;
}

void run_new_world_tests(void) {
    CHECK("neue Welt: tote Gewichte werden abgelehnt",
          preflight_lehnt_tote_gewichte_ab());
    CHECK("neue Welt: Jahreslauf bis 30 und Uebergabe",
          jahreslauf_und_uebergabe());
    CHECK("neue Welt: Zieljahr 0 startet sofort", zieljahr_null_startet_sofort());
    CHECK("neue Welt: Jahreslauf schreibt die Chronik",
          jahreslauf_schreibt_geschichte());
    CHECK("neue Welt: Vorgeschichte zaehlt rueckwaerts",
          vorgeschichte_zaehlt_rueckwaerts());
}
