/* Speichern und Laden: Regionen und Geschichte sind Weltzustand, keine
   Ableitung. Der Save traegt sie, die geladene Welt ist dieselbe und laeuft
   gleich weiter; ein Save ohne den Block (Stand von vorher) laedt wie bisher
   aus dem Seed. */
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

/* Der Save traegt Regionen und Geschichte. Eine gestartete Welt muss nach
   Speichern und Laden dieselbe sein und denselben Verlauf nehmen; die Groesse
   des Blocks steht hier, damit eine Layout-Aenderung auffaellt. */
enum { REGION_BLOCK_BYTES = 8 + SIMCORE_MAX_REGIONS * 52 + 4 + SIMCORE_HISTORY_SLOTS * 16 };

typedef struct {
    int32_t faction;
    uint32_t population;
    uint32_t garrison;
    uint32_t sites;
} region_snapshot_t;

static void snapshot_regions(const simcore_world_t *world, region_snapshot_t *out) {
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_view_t view;
        memset(&view, 0, sizeof(view));
        if (simcore_get_region(world, i, &view) != SIMCORE_OK) {
            memset(&out[i], 0, sizeof(out[i]));
            continue;
        }
        out[i].faction = view.faction;
        out[i].population = view.population;
        out[i].garrison = view.garrison;
        out[i].sites = (uint32_t)view.sites;
    }
}

static int same_regions(const region_snapshot_t *a, const region_snapshot_t *b) {
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        if (a[i].faction != b[i].faction || a[i].population != b[i].population
            || a[i].garrison != b[i].garrison || a[i].sites != b[i].sites) {
            return 0;
        }
    }
    return 1;
}

static int save_roundtrip_keeps_world(void) {
    simcore_config_t cfg = standard_config(31);
    simcore_world_t *world = NULL;
    simcore_world_t *loaded = NULL;
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    int ok = simcore_create(&world) == SIMCORE_OK
        && simcore_start_world(world, &cfg, 300, &view) == SIMCORE_OK
        && view.population_end > 0;
    size_t size = 0;
    uint8_t *buffer = NULL;
    if (ok && simcore_save_size(world, &size) == SIMCORE_OK && size > 0) {
        buffer = (uint8_t *)malloc(size);
    }
    ok = ok && buffer != NULL && simcore_save(world, buffer, size) == SIMCORE_OK;
    uint8_t before[32];
    uint8_t after[32];
    memset(before, 0, sizeof(before));
    memset(after, 0, sizeof(after));
    region_snapshot_t regions_before[SIMCORE_MAX_REGIONS];
    region_snapshot_t regions_after[SIMCORE_MAX_REGIONS];
    memset(regions_before, 0, sizeof(regions_before));
    memset(regions_after, 0, sizeof(regions_after));
    snapshot_regions(world, regions_before);
    uint32_t history_before = 0;
    simcore_history_view_t history_a[SIMCORE_HISTORY_SLOTS];
    simcore_history_view_t history_b[SIMCORE_HISTORY_SLOTS];
    memset(history_a, 0, sizeof(history_a));
    memset(history_b, 0, sizeof(history_b));
    ok = ok && simcore_get_hash(world, before) == SIMCORE_OK
        && simcore_get_history_count(world, &history_before) == SIMCORE_OK
        && history_before <= (uint32_t)SIMCORE_HISTORY_SLOTS;
    for (uint32_t i = 0; ok && i < history_before; ++i) {
        ok = simcore_get_history(world, i, &history_a[i]) == SIMCORE_OK;
    }
    if (ok && simcore_create(&loaded) == SIMCORE_OK
        && simcore_init(loaded, &cfg) == SIMCORE_OK
        && simcore_load(loaded, buffer, size) == SIMCORE_OK) {
        uint32_t history_after = 0;
        int32_t year_world = -1, year_loaded = -1;
        ok = simcore_get_year(world, &year_world) == SIMCORE_OK
            && simcore_get_year(loaded, &year_loaded) == SIMCORE_OK
            && year_world == 300 && year_loaded == year_world;
        ok = ok && simcore_get_hash(loaded, after) == SIMCORE_OK
            && memcmp(before, after, sizeof(before)) == 0
            && simcore_get_history_count(loaded, &history_after) == SIMCORE_OK
            && history_after == history_before;
        snapshot_regions(loaded, regions_after);
        ok = ok && same_regions(regions_before, regions_after);
        for (uint32_t i = 0; ok && i < history_after; ++i) {
            ok = simcore_get_history(loaded, i, &history_b[i]) == SIMCORE_OK
                && history_b[i].year == history_a[i].year
                && history_b[i].kind == history_a[i].kind
                && history_b[i].region == history_a[i].region
                && history_b[i].faction == history_a[i].faction;
        }
        /* Derselbe Verlauf: die geladene Welt laeuft wie die ungespeicherte. */
        uint8_t run_world[32];
        uint8_t run_loaded[32];
        memset(run_world, 0, sizeof(run_world));
        memset(run_loaded, 0, sizeof(run_loaded));
        ok = ok && simcore_tick(world, 120) == SIMCORE_OK
            && simcore_tick(loaded, 120) == SIMCORE_OK
            && simcore_get_hash(world, run_world) == SIMCORE_OK
            && simcore_get_hash(loaded, run_loaded) == SIMCORE_OK
            && memcmp(run_world, run_loaded, sizeof(run_world)) == 0;
    } else {
        ok = 0;
    }
    free(buffer);
    simcore_destroy(loaded);
    simcore_destroy(world);
    return ok;
}

/* Ein Save ohne Regionenblock ist ein Stand von vor dieser Aenderung: er laedt
   weiter, und die Regionen kommen wie bisher aus dem Seed. */
static int legacy_save_without_regions_loads(void) {
    /* Seed 2: achtzig Jahre Vorgeschichte wechseln keinen Besitzer, deshalb
       traegt der Grundblock dieselben Fraktionen wie die frische Welt. */
    simcore_config_t cfg = standard_config(2);
    simcore_world_t *world = NULL;
    simcore_world_t *loaded = NULL;
    simcore_world_t *fresh = world_from(&cfg);
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    int ok = fresh != NULL && simcore_create(&world) == SIMCORE_OK
        && simcore_start_world(world, &cfg, 80, &view) == SIMCORE_OK;
    size_t size = 0;
    uint8_t *buffer = NULL;
    if (ok && simcore_save_size(world, &size) == SIMCORE_OK
        && size > (size_t)REGION_BLOCK_BYTES + 8) {
        buffer = (uint8_t *)malloc(size);
    }
    ok = ok && buffer != NULL && simcore_save(world, buffer, size) == SIMCORE_OK;
    if (ok) {
        size_t legacy = size - (size_t)REGION_BLOCK_BYTES;
        uint8_t digest[32];
        memset(digest, 0, sizeof(digest));
        ok = simcore_sha256(buffer, legacy - 8, digest) == SIMCORE_OK;
        if (ok) {
            memcpy(buffer + legacy - 8, digest, 8);
            ok = simcore_create(&loaded) == SIMCORE_OK
                && simcore_init(loaded, &cfg) == SIMCORE_OK
                && simcore_load(loaded, buffer, legacy) == SIMCORE_OK;
        }
    }
    if (ok) {
        region_snapshot_t a[SIMCORE_MAX_REGIONS];
        region_snapshot_t b[SIMCORE_MAX_REGIONS];
        region_snapshot_t started[SIMCORE_MAX_REGIONS];
        memset(a, 0, sizeof(a));
        memset(b, 0, sizeof(b));
        memset(started, 0, sizeof(started));
        snapshot_regions(loaded, a);
        snapshot_regions(fresh, b);
        snapshot_regions(world, started);
        /* Nur dann sagt der Vergleich etwas: die gestartete Welt muss sich von
           der frischen unterscheiden, sonst waere der Test leer. */
        ok = same_regions(a, b) && !same_regions(started, b);
    }
    free(buffer);
    simcore_destroy(loaded);
    simcore_destroy(world);
    simcore_destroy(fresh);
    return ok;
}


void run_world_save_tests(void) {
    CHECK("save: keeps regions and history", save_roundtrip_keeps_world());
    CHECK("save: without regions still loads", legacy_save_without_regions_loads());
}
