/* Wuestenphysik als Zustand: Die Trockenheit einer Region entsteht aus dem
   Seed, wandert jaehrlich masseerhaltend zu den Nachbarn und senkt ueber die
   Tragfaehigkeit die Bevoelkerung. Geprueft wird die ganze Kette: Determinismus,
   Verschiebung statt Wachstum, Wirkung auf die Tragfaehigkeit und der
   Save-Rundlauf samt hochgezogener Save-Version und RGN4-Block. */
#include "test_harness.h"

#include <stdlib.h>
#include <string.h>

#define TROCKEN_TEST_REGIONEN 12
#define TROCKEN_JAHRHUNDERT_JAHRE 200
#define TROCKEN_DREIHUNDERT_JAHRE 300
#define TROCKEN_FLOW 8
#define TROCKEN_DECKEL 120
#define TROCKEN_RECORD_SIZE_V4 52
#define TROCKEN_BLOCK_HEAD 16
#define TROCKEN_SAVE_VERSION 16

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

static int welt_bauen(simcore_world_t **out, uint64_t seed) {
    simcore_config_t cfg = standard_config(seed);
    simcore_longterm_view_t view;
    memset(&view, 0, sizeof(view));
    *out = NULL;
    if (simcore_create(out) != SIMCORE_OK) {
        return 0;
    }
    return simcore_start_world(*out, &cfg, 0, &view) == SIMCORE_OK;
}

static int jahre_laufen(simcore_world_t *world, int32_t jahre) {
    for (int32_t jahr = 1; jahr <= jahre; ++jahr) {
        simcore_longterm_view_t view;
        memset(&view, 0, sizeof(view));
        if (simcore_longterm_run(world, jahr - 1, 1, SIMCORE_LONGTERM_ALL, &view) != SIMCORE_OK) {
            return 0;
        }
    }
    return 1;
}

static int trockenheit(simcore_world_t *world, int32_t out[TROCKEN_TEST_REGIONEN],
                       int64_t *summe) {
    uint32_t count = 0;
    if (simcore_get_region_count(world, &count) != SIMCORE_OK
        || count != (uint32_t)TROCKEN_TEST_REGIONEN) {
        return 0;
    }
    int64_t total = 0;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_region_view_t view;
        memset(&view, 0, sizeof(view));
        if (simcore_get_region(world, i, &view) != SIMCORE_OK) {
            return 0;
        }
        out[i] = view.aridity;
        total += view.aridity;
    }
    if (summe) {
        *summe = total;
    }
    return 1;
}

/* (a) Gleicher Seed, gleicher Verlauf; ein anderer Seed traegt eine andere
   Wueste. Der Verlauf kommt aus der Rechnung, nicht aus dem Zufallsstrom. */
static int gleicher_seed_gleicher_verlauf(void) {
    simcore_world_t *elim = NULL;
    simcore_world_t *zweite = NULL;
    simcore_world_t *fremd = NULL;
    int ok = welt_bauen(&elim, 20261128) && welt_bauen(&zweite, 20261128)
        && welt_bauen(&fremd, 20261129);
    int32_t a[TROCKEN_TEST_REGIONEN];
    int32_t b[TROCKEN_TEST_REGIONEN];
    int32_t c[TROCKEN_TEST_REGIONEN];
    memset(a, 0, sizeof(a));
    memset(b, 0, sizeof(b));
    memset(c, 0, sizeof(c));
    ok = ok && jahre_laufen(elim, TROCKEN_JAHRHUNDERT_JAHRE)
        && jahre_laufen(zweite, TROCKEN_JAHRHUNDERT_JAHRE)
        && jahre_laufen(fremd, TROCKEN_JAHRHUNDERT_JAHRE)
        && trockenheit(elim, a, NULL) && trockenheit(zweite, b, NULL)
        && trockenheit(fremd, c, NULL);
    ok = ok && memcmp(a, b, sizeof(a)) == 0 && memcmp(a, c, sizeof(a)) != 0;
    simcore_destroy(elim);
    simcore_destroy(zweite);
    simcore_destroy(fremd);
    return ok;
}

/* (b) Nach 300 Jahren ist die Summe unveraendert, aber die Regionen haben
   getauscht: mindestens eine gibt ab, mindestens eine nimmt auf. */
static int dreihundert_jahre_verschiebung(void) {
    simcore_world_t *world = NULL;
    int ok = welt_bauen(&world, 20261128);
    int32_t start[TROCKEN_TEST_REGIONEN];
    int32_t ende[TROCKEN_TEST_REGIONEN];
    memset(start, 0, sizeof(start));
    memset(ende, 0, sizeof(ende));
    int64_t summe_start = 0;
    int64_t summe_ende = 0;
    ok = ok && trockenheit(world, start, &summe_start)
        && jahre_laufen(world, TROCKEN_DREIHUNDERT_JAHRE)
        && trockenheit(world, ende, &summe_ende);
    ok = ok && summe_start > 0 && summe_ende == summe_start;
    int abgegeben = 0;
    int aufgenommen = 0;
    for (uint32_t i = 0; ok && i < TROCKEN_TEST_REGIONEN; ++i) {
        abgegeben += ende[i] < start[i];
        aufgenommen += ende[i] > start[i];
    }
    ok = ok && abgegeben > 0 && aufgenommen > 0;
    /* Kein Einfrieren: auch nach dreihundert Jahren bewegt sich noch etwas,
       und die Summe bleibt dabei unveraendert. */
    int32_t spaeter[TROCKEN_TEST_REGIONEN];
    int64_t summe_spaeter = 0;
    memset(spaeter, 0, sizeof(spaeter));
    ok = ok && jahre_laufen(world, 1) && trockenheit(world, spaeter, &summe_spaeter)
        && summe_spaeter == summe_start
        && memcmp(ende, spaeter, sizeof(ende)) != 0;
    simcore_destroy(world);
    return ok;
}

/* (c) Die Tragfaehigkeit ist Gelaende plus Nahrung minus Trockenheit: exakt ein
   Achtel der Trockenheit, nach oben gedeckelt. Die Meteorregion verliert voll,
   die feuchteste Region fast nichts. */
static int trockenheit_senkt_tragfaehigkeit(void) {
    static const int32_t bonus[6] = { 90, 60, 40, -30, 50, 30 };
    simcore_world_t *world = NULL;
    int ok = welt_bauen(&world, 20261128);
    uint32_t count = 0;
    ok = ok && simcore_get_region_count(world, &count) == SIMCORE_OK
        && count == (uint32_t)TROCKEN_TEST_REGIONEN;
    int32_t verlust_min = TROCKEN_DECKEL + 1;
    int32_t verlust_max = -1;
    for (uint32_t i = 0; ok && i < count; ++i) {
        simcore_region_view_t view;
        memset(&view, 0, sizeof(view));
        if (simcore_get_region(world, i, &view) != SIMCORE_OK) {
            ok = 0;
            break;
        }
        int32_t terrain = view.terrain;
        if (terrain < 0 || terrain >= 6) {
            terrain = 0;
        }
        int32_t ohne = 90 + view.food * 2 + bonus[terrain];
        int32_t verlust = view.aridity / TROCKEN_FLOW;
        if (verlust > TROCKEN_DECKEL) {
            verlust = TROCKEN_DECKEL;
        }
        int32_t erwartet = ohne - verlust;
        if (erwartet < 10) {
            erwartet = 10;
        }
        ok = ok && view.capacity == erwartet && view.capacity <= ohne;
        if (verlust < verlust_min) {
            verlust_min = verlust;
        }
        if (verlust > verlust_max) {
            verlust_max = verlust;
        }
    }
    ok = ok && verlust_max == TROCKEN_DECKEL && verlust_min + 6 < verlust_max;
    /* Der Meteor muss als Wueste messbar sein: mindestens 40 Tragfaehigkeit
       unter der trockenheitsfreien Basis und weniger Menschen als der
       Weltdurchschnitt. Ohne den Abzug faellt beides sofort um. */
    int64_t summe_pop = 0;
    uint32_t meteor = 0;
    int32_t meteor_arid = -1;
    for (uint32_t i = 0; ok && i < count; ++i) {
        simcore_region_view_t view;
        memset(&view, 0, sizeof(view));
        if (simcore_get_region(world, i, &view) != SIMCORE_OK) {
            ok = 0;
            break;
        }
        summe_pop += view.population;
        if (view.aridity > meteor_arid) {
            meteor_arid = view.aridity;
            meteor = i;
        }
    }
    simcore_region_view_t hit;
    memset(&hit, 0, sizeof(hit));
    ok = ok && simcore_get_region(world, meteor, &hit) == SIMCORE_OK;
    int32_t hit_terrain = hit.terrain < 0 || hit.terrain >= 6 ? 0 : hit.terrain;
    int32_t trockenfrei = 90 + hit.food * 2 + bonus[hit_terrain];
    ok = ok && trockenfrei - hit.capacity >= 40
        && (int64_t)hit.population * (int64_t)count < summe_pop;
    simcore_destroy(world);
    return ok;
}

static uint32_t lies_u32(const uint8_t *bytes) {
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8)
        | ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
}

/* (d) Save-Rundlauf: Version 16, RGN4 am Ende, Trockenheit und Hash bleiben. */
static int save_rundlauf_mit_trockenheit(void) {
    simcore_world_t *world = NULL;
    simcore_world_t *geladen = NULL;
    int ok = welt_bauen(&world, 20261128) && jahre_laufen(world, 40);
    int32_t vorher[TROCKEN_TEST_REGIONEN];
    int32_t nachher[TROCKEN_TEST_REGIONEN];
    memset(vorher, 0, sizeof(vorher));
    memset(nachher, 0, sizeof(nachher));
    size_t size = 0;
    uint8_t *bytes = NULL;
    uint8_t hash_vorher[32];
    uint8_t hash_nachher[32];
    memset(hash_vorher, 0, sizeof(hash_vorher));
    memset(hash_nachher, 0, sizeof(hash_nachher));
    ok = ok && trockenheit(world, vorher, NULL)
        && simcore_save_size(world, &size) == SIMCORE_OK && size > 0
        && (bytes = (uint8_t *)malloc(size)) != NULL
        && simcore_save(world, bytes, size) == SIMCORE_OK;
    size_t block = (size_t)(TROCKEN_BLOCK_HEAD + TROCKEN_TEST_REGIONEN * TROCKEN_RECORD_SIZE_V4
                            + 4 + SIMCORE_HISTORY_SLOTS * 16);
    ok = ok && lies_u32(bytes + 4) == TROCKEN_SAVE_VERSION
        && lies_u32(bytes + size - 8 - block) == 0x344e4752u
        && lies_u32(bytes + size - 4 - block) == 4u
        && simcore_get_hash(world, hash_vorher) == SIMCORE_OK
        && simcore_create(&geladen) == SIMCORE_OK
        && simcore_load(geladen, bytes, size) == SIMCORE_OK
        && trockenheit(geladen, nachher, NULL)
        && memcmp(vorher, nachher, sizeof(vorher)) == 0
        && simcore_get_hash(geladen, hash_nachher) == SIMCORE_OK
        && memcmp(hash_vorher, hash_nachher, sizeof(hash_vorher)) == 0;
    free(bytes);
    simcore_destroy(world);
    simcore_destroy(geladen);
    return ok;
}

void run_aridity_tests(void) {
    CHECK("aridity_gleicher_seed_gleicher_verlauf", gleicher_seed_gleicher_verlauf());
    CHECK("aridity_dreihundert_jahre_verschiebung", dreihundert_jahre_verschiebung());
    CHECK("aridity_senkt_tragfaehigkeit", trockenheit_senkt_tragfaehigkeit());
    CHECK("aridity_save_rundlauf", save_rundlauf_mit_trockenheit());
}
