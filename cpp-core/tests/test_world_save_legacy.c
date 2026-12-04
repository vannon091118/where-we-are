/* Der eingefrorene Altblock RGN2: ein Save von vor der grossen Chronik traegt
   zwoelf Geschichtszeilen und wird weiter geladen. Der Test baut diesen Block
   Byte fuer Byte aus dem laufenden Weltzustand, laedt ihn und prueft Jahr,
   Zeilen und Inhalt. Zwei Gegenproben halten ihn ehrlich: eine Zeile mehr als
   die eingefrorenen zwoelf ist ungueltig, und eine Aenderung im Altblock muss
   im geladenen Zustand ankommen. */
#include "test_harness.h"

#include <stdlib.h>
#include <string.h>

#define LEGACY_SLOTS 12u
#define LEGACY_REC 16u
#define LEGACY_REGION 48u
#define LEGACY_HEAD 16u
#define LEGACY_BLOCK (LEGACY_HEAD + SIMCORE_MAX_REGIONS * LEGACY_REGION + 4u \
                      + LEGACY_SLOTS * LEGACY_REC)
/* Groesse des aktuellen Regionenblocks (RGN4, 52 Byte je Region). */
#define BLOCK_RGN4 (16u + SIMCORE_MAX_REGIONS * 52u + 4u \
                    + SIMCORE_HISTORY_SLOTS * LEGACY_REC)
#define LEGACY_RGN3 (16u + SIMCORE_MAX_REGIONS * LEGACY_REGION + 4u \
                    + SIMCORE_HISTORY_SLOTS * LEGACY_REC)
#define TROCKEN_RECORD 52u
#define TAG_RGN2 0x324e4752u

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

static void put32(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)(value & 0xFFu);
    p[1] = (uint8_t)((value >> 8) & 0xFFu);
    p[2] = (uint8_t)((value >> 16) & 0xFFu);
    p[3] = (uint8_t)((value >> 24) & 0xFFu);
}

static void puti32(uint8_t *p, int32_t value) {
    put32(p, (uint32_t)value);
}

static int sign(uint8_t *buffer, size_t total) {
    uint8_t digest[32];
    memset(digest, 0, sizeof(digest));
    if (simcore_sha256(buffer, total - 8u, digest) != SIMCORE_OK) return 0;
    memcpy(buffer + total - 8u, digest, 8);
    return 1;
}

/* Baut aus einem echten RGN3-Save denselben Stand als RGN2-Block. */
static uint8_t *legacy_block(const simcore_world_t *world, const uint8_t *save,
                             size_t size, const simcore_history_view_t *rows,
                             size_t *total_out) {
    size_t prefix = size - (size_t)BLOCK_RGN4 - 8u;
    size_t total = prefix + (size_t)LEGACY_BLOCK + 8u;
    uint8_t *out = (uint8_t *)calloc(1, total);
    if (!out) return NULL;
    memcpy(out, save, prefix);
    uint8_t *blk = out + prefix;
    int32_t year = 0;
    if (simcore_get_year(world, &year) != SIMCORE_OK) {
        free(out);
        return NULL;
    }
    put32(blk, TAG_RGN2);
    put32(blk + 4, 2u);
    puti32(blk + 8, year);
    put32(blk + 12, (uint32_t)SIMCORE_MAX_REGIONS);
    size_t pos = LEGACY_HEAD;
    for (uint32_t i = 0; i < (uint32_t)SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_view_t region;
        memset(&region, 0, sizeof(region));
        if (simcore_get_region(world, i, &region) != SIMCORE_OK) {
            free(out);
            return NULL;
        }
        puti32(blk + pos, region.col);
        puti32(blk + pos + 4, region.row);
        puti32(blk + pos + 8, region.climate);
        puti32(blk + pos + 12, region.terrain);
        puti32(blk + pos + 16, region.wood);
        puti32(blk + pos + 20, region.stone);
        puti32(blk + pos + 24, region.ore);
        puti32(blk + pos + 28, region.food);
        put32(blk + pos + 32, region.population);
        put32(blk + pos + 36, region.garrison);
        puti32(blk + pos + 40, region.faction);
        put32(blk + pos + 44, (uint32_t)region.sites);
        pos += LEGACY_REGION;
    }
    put32(blk + pos, LEGACY_SLOTS);
    pos += 4u;
    for (uint32_t i = 0; i < LEGACY_SLOTS; ++i) {
        puti32(blk + pos, rows[i].year);
        puti32(blk + pos + 4, rows[i].kind);
        puti32(blk + pos + 8, rows[i].region);
        puti32(blk + pos + 12, rows[i].faction);
        pos += LEGACY_REC;
    }
    if (!sign(out, total)) {
        free(out);
        return NULL;
    }
    *total_out = total;
    return out;
}

static int load_expect(simcore_config_t *cfg, const uint8_t *bytes, size_t size,
                       simcore_result_t expect, simcore_world_t **out_world) {
    simcore_world_t *world = NULL;
    if (simcore_create(&world) != SIMCORE_OK) return 0;
    if (simcore_init(world, cfg) != SIMCORE_OK) {
        simcore_destroy(world);
        return 0;
    }
    simcore_result_t status = simcore_load(world, bytes, size);
    if (status != expect || (expect == SIMCORE_OK && !out_world)) {
        simcore_destroy(world);
        return 0;
    }
    if (expect == SIMCORE_OK) *out_world = world;
    else simcore_destroy(world);
    return 1;
}

static int legacy_rgn2_block_loads(void) {
    simcore_config_t cfg = standard_config(44);
    simcore_world_t *world = NULL;
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    int ok = simcore_create(&world) == SIMCORE_OK
        && simcore_start_world(world, &cfg, 120, &view) == SIMCORE_OK;
    size_t size = 0;
    uint8_t *save = NULL;
    if (ok && simcore_save_size(world, &size) == SIMCORE_OK) {
        save = (uint8_t *)malloc(size);
    }
    ok = ok && save != NULL && simcore_save(world, save, size) == SIMCORE_OK;
    uint32_t count = 0;
    simcore_history_view_t rows[LEGACY_SLOTS];
    memset(rows, 0, sizeof(rows));
    ok = ok && simcore_get_history_count(world, &count) == SIMCORE_OK
        && count >= LEGACY_SLOTS;
    for (uint32_t i = 0; ok && i < LEGACY_SLOTS; ++i) {
        ok = simcore_get_history(world, i, &rows[i]) == SIMCORE_OK;
    }
    size_t total = 0;
    uint8_t *legacy = ok ? legacy_block(world, save, size, rows, &total) : NULL;
    ok = ok && legacy != NULL;
    simcore_world_t *loaded = NULL;
    ok = ok && load_expect(&cfg, legacy, total, SIMCORE_OK, &loaded);
    int32_t year_source = -1;
    ok = ok && simcore_get_year(world, &year_source) == SIMCORE_OK;
    if (ok) {
        int32_t year = -1;
        uint32_t loaded_count = 0;
        ok = simcore_get_year(loaded, &year) == SIMCORE_OK
            && year == year_source
            && simcore_get_history_count(loaded, &loaded_count) == SIMCORE_OK
            && loaded_count == LEGACY_SLOTS;
        for (uint32_t i = 0; ok && i < LEGACY_SLOTS; ++i) {
            simcore_history_view_t entry;
            memset(&entry, 0, sizeof(entry));
            ok = simcore_get_history(loaded, i, &entry) == SIMCORE_OK
                && entry.year == rows[i].year && entry.kind == rows[i].kind
                && entry.region == rows[i].region
                && entry.faction == rows[i].faction;
        }
    }
    simcore_destroy(loaded);
    /* Gegenprobe: mehr Zeilen als der eingefrorene Altblock erlaubt. */
    if (ok && legacy) {
        uint8_t *tampered = (uint8_t *)malloc(total);
        ok = tampered != NULL;
        if (ok) {
            memcpy(tampered, legacy, total);
            put32(tampered + (total - 8u - (size_t)LEGACY_BLOCK) + LEGACY_HEAD
                  + (uint32_t)SIMCORE_MAX_REGIONS * LEGACY_REGION, LEGACY_SLOTS + 1u);
            ok = sign(tampered, total)
                && load_expect(&cfg, tampered, total, SIMCORE_ERR_SAVE_CORRUPT, NULL);
            free(tampered);
        }
    }
    /* Gegenprobe: was im Altblock steht, muss im geladenen Zustand ankommen. */
    if (ok && legacy) {
        uint8_t *changed = (uint8_t *)malloc(total);
        ok = changed != NULL;
        if (ok) {
            memcpy(changed, legacy, total);
            /* Zeiger auf das Art-Feld der ersten Altblockzeile. */
            size_t first = total - 8u - (size_t)LEGACY_BLOCK + LEGACY_HEAD
                + (size_t)SIMCORE_MAX_REGIONS * LEGACY_REGION + 4u + 4u;
            puti32(changed + first, rows[0].kind == SIMCORE_HISTORY_WAR ? 0 : 1);
            ok = sign(changed, total);
            simcore_world_t *patched = NULL;
            ok = ok && load_expect(&cfg, changed, total, SIMCORE_OK, &patched);
            if (ok) {
                simcore_history_view_t entry;
                memset(&entry, 0, sizeof(entry));
                ok = simcore_get_history(patched, 0, &entry) == SIMCORE_OK
                    && entry.kind == (rows[0].kind == SIMCORE_HISTORY_WAR ? 0 : 1);
                simcore_destroy(patched);
            }
            free(changed);
        }
    }
    free(legacy);
    free(save);
    simcore_destroy(world);
    return ok;
}

/* Save-Version 15: derselbe Stand ohne Trockenheit. Der Test baut den alten
   Stand aus einem echten v16-Save (je Region vier Byte weniger, RGN3, Version
   15) und prueft, dass er laedt und die Trockenheit aus dem Seed kommt. */
static int legacy_v15_block_loads(void) {
    simcore_config_t cfg = standard_config(44);
    simcore_world_t *world = NULL;
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    int ok = simcore_create(&world) == SIMCORE_OK
        && simcore_start_world(world, &cfg, 120, &view) == SIMCORE_OK;
    size_t size = 0;
    uint8_t *save = NULL;
    if (ok && simcore_save_size(world, &size) == SIMCORE_OK) {
        save = (uint8_t *)malloc(size);
    }
    ok = ok && save != NULL && simcore_save(world, save, size) == SIMCORE_OK
        && size > (size_t)BLOCK_RGN4 + 8u;
    size_t prefix = 0;
    size_t total = 0;
    uint8_t *alt = NULL;
    if (ok) {
        prefix = size - (size_t)BLOCK_RGN4 - 8u;
        total = prefix + (size_t)LEGACY_RGN3 + 8u;
        alt = (uint8_t *)calloc(1, total);
        ok = alt != NULL;
    }
    if (ok) {
        const uint8_t *quelle = save + prefix;
        uint8_t *ziel = alt + prefix;
        memcpy(alt, save, prefix);
        put32(ziel, 0x334e4752u);
        put32(ziel + 4, 3u);
        memcpy(ziel + 8, quelle + 8, 8);
        for (uint32_t i = 0; i < (uint32_t)SIMCORE_MAX_REGIONS; ++i) {
            memcpy(ziel + LEGACY_HEAD + (size_t)i * LEGACY_REGION,
                   quelle + LEGACY_HEAD + (size_t)i * TROCKEN_RECORD,
                   LEGACY_REGION);
        }
        size_t history = LEGACY_HEAD + (size_t)SIMCORE_MAX_REGIONS * LEGACY_REGION;
        memcpy(ziel + history,
               quelle + LEGACY_HEAD + (size_t)SIMCORE_MAX_REGIONS * TROCKEN_RECORD,
               (size_t)LEGACY_RGN3 - history);
        put32(alt + 4, 15u);
        ok = sign(alt, total);
    }
    simcore_world_t *loaded = NULL;
    simcore_world_t *frisch = NULL;
    ok = ok && load_expect(&cfg, alt, total, SIMCORE_OK, &loaded)
        && simcore_create(&frisch) == SIMCORE_OK
        && simcore_init(frisch, &cfg) == SIMCORE_OK;
    int32_t jahr_quelle = -1;
    int32_t jahr_ziel = -1;
    uint32_t zeilen = 0;
    ok = ok && simcore_get_year(world, &jahr_quelle) == SIMCORE_OK
        && simcore_get_year(loaded, &jahr_ziel) == SIMCORE_OK
        && jahr_ziel == jahr_quelle
        && simcore_get_history_count(loaded, &zeilen) == SIMCORE_OK;
    for (uint32_t i = 0; ok && i < (uint32_t)SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_view_t a;
        simcore_region_view_t b;
        simcore_region_view_t seed;
        memset(&a, 0, sizeof(a));
        memset(&b, 0, sizeof(b));
        memset(&seed, 0, sizeof(seed));
        ok = simcore_get_region(world, i, &a) == SIMCORE_OK
            && simcore_get_region(loaded, i, &b) == SIMCORE_OK
            && simcore_get_region(frisch, i, &seed) == SIMCORE_OK
            && b.col == a.col && b.row == a.row && b.climate == a.climate
            && b.terrain == a.terrain && b.food == a.food && b.wood == a.wood
            && b.stone == a.stone && b.ore == a.ore
            && b.population == a.population && b.sites == a.sites
            && b.faction == a.faction && b.aridity == seed.aridity;
    }
    free(alt);
    free(save);
    simcore_destroy(loaded);
    simcore_destroy(frisch);
    simcore_destroy(world);
    return ok;
}

void run_world_save_legacy_tests(void) {
    CHECK("save: legacy RGN2 block loads", legacy_rgn2_block_loads());
    CHECK("save: legacy v15 without aridity loads", legacy_v15_block_loads());
}
