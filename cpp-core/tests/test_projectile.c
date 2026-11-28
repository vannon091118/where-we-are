/* Pfeile und Geschosse: Abschuss, Flug, Treffer, Aufschlag, Fehlschlag.

   Die Prüfungen laufen über die öffentliche API und den Command-Pfad. Sie
   belegen den ganzen Zustandsübergang: das Geschoss entsteht, fliegt über
   mehrere Ticks, kommt an oder geht herunter und verschwindet. Dazu kommen
   Determinismus (zweimal derselbe Schuss ergibt denselben Hash) und Save/Load
   mitten im Flug. Welten ohne Schuss behalten ihren Hash — das prüft
   test_perf über die festen Hashes der gesättigten Welt. */
#include "test_harness.h"

#define SHOOTER 1
#define NEAR_TARGET 2
#define FAR_TARGET 3
#define WHIFF_TARGET 4
#define HIT_TILES 3       /* gerade Strecke, sicher in Reichweite */
#define FAR_TILES 20      /* weiter als der Bogen tragen kann */
#define WHIFF_X 11        /* Ankunft knapp unter der Zielhöhe */
#define WHIFF_Y 5

static int fire(simcore_world_t *world, int from, int target) {
    simcore_command_t_payload command = { SIMCORE_CMD_FIRE, from, target, 0, 0 };
    return simcore_dispatch(world, &command);
}

static int fire_result(simcore_world_t *world, int from, int target) {
    return (int)simcore_dispatch(world, &(simcore_command_t_payload){
        SIMCORE_CMD_FIRE, from, target, 0, 0
    });
}

static uint32_t in_flight(simcore_world_t *world) {
    uint32_t count = 99;
    if (simcore_get_projectile_count(world, &count) != SIMCORE_OK) {
        return 99;
    }
    return count;
}

static simcore_shot_stats_t stats_of(simcore_world_t *world) {
    simcore_shot_stats_t stats = { 0 };
    simcore_get_shot_stats(world, &stats);
    return stats;
}

/* Siedlung mit Schütze und drei Zielen in verschiedenen Entfernungen. */
static simcore_world_t *range_world(void) {
    simcore_world_t *world = new_world(4242);
    if (!world) {
        return NULL;
    }
    if (!add_site(world, SHOOTER, 0, 2, 2)
        || !add_site(world, NEAR_TARGET, 0, 2 + HIT_TILES, 2)
        || !add_site(world, FAR_TARGET, 0, 2, 2 + FAR_TILES)
        || !add_site(world, WHIFF_TARGET, 0, WHIFF_X, WHIFF_Y)) {
        simcore_destroy(world);
        return NULL;
    }
    return world;
}

static void test_shot_is_state(void) {
    simcore_world_t *world = range_world();
    CHECK("Geschoss: Welt mit Schütze und Zielen", world != NULL);
    if (!world) {
        return;
    }

    uint8_t before[32];
    uint8_t after[32];
    simcore_get_hash(world, before);
    CHECK("Geschoss: Abschuss wird angenommen", fire(world, SHOOTER, NEAR_TARGET) == SIMCORE_OK);
    CHECK("Geschoss: ein Geschoss ist unterwegs", in_flight(world) == 1);

    simcore_projectile_view_t view = { 0 };
    CHECK("Geschoss: Anzeige liefert das Geschoss",
          simcore_get_projectile(world, 0, &view) == SIMCORE_OK);
    CHECK("Geschoss: Bahn ist laenger als ein Tick", view.flight > 3);
    CHECK("Geschoss: Schuss zaehlt als abgefeuert", stats_of(world).fired == 1);

    simcore_get_hash(world, after);
    CHECK("Geschoss: der Schuss veraendert den Zustand", memcmp(before, after, 32) != 0);

    /* Flug: nach einem Tick ist es weiter, aber noch unterwegs. */
    int32_t start_x = view.x;
    tick_to(world, 1);
    simcore_projectile_view_t flying = { 0 };
    simcore_get_projectile(world, 0, &flying);
    CHECK("Geschoss: nach einem Tick geflogen", flying.x != start_x);
    CHECK("Geschoss: nach einem Tick noch unterwegs", in_flight(world) == 1);
    CHECK("Geschoss: Tickzaehler steht auf 1", flying.ticks == 1);

    /* Ankunft: Treffer, und das Geschoss ist weg. */
    tick_to(world, 20);
    simcore_shot_stats_t stats = stats_of(world);
    CHECK("Geschoss: nach der Ankunft ist keins mehr unterwegs", in_flight(world) == 0);
    CHECK("Geschoss: Ziel in Reichweite wird getroffen", stats.hit == 1);
    CHECK("Geschoss: Treffer steht als letztes Ergebnis",
          stats.last_result == SIMCORE_SHOT_HIT && stats.last_target == NEAR_TARGET);
    CHECK("Geschoss: Treffer im geplanten Tick", stats.last_ticks == view.flight);

    simcore_destroy(world);
}

static void test_ground_and_whiff(void) {
    simcore_world_t *ground = range_world();
    simcore_world_t *whiff = range_world();
    CHECK("Geschoss: zwei Welten fuer Aufschlag und Fehlschlag", ground != NULL && whiff != NULL);
    if (!ground || !whiff) {
        return;
    }

    fire(ground, SHOOTER, FAR_TARGET);
    tick_to(ground, 120);
    simcore_shot_stats_t ground_stats = stats_of(ground);
    CHECK("Aufschlag: zu weit weg trifft nicht", ground_stats.hit == 0);
    CHECK("Aufschlag: das Geschoss schlaegt am Boden auf", ground_stats.landed == 1);
    CHECK("Aufschlag: Ergebnis ist der Boden",
          ground_stats.last_result == SIMCORE_SHOT_GROUND);
    CHECK("Aufschlag: Geschoss ist verschwunden", in_flight(ground) == 0);

    fire(whiff, SHOOTER, WHIFF_TARGET);
    tick_to(whiff, 120);
    simcore_shot_stats_t whiff_stats = stats_of(whiff);
    CHECK("Fehlschlag: am Ziel angekommen, aber daneben", whiff_stats.missed == 1);
    CHECK("Fehlschlag: Ergebnis ist daneben", whiff_stats.last_result == SIMCORE_SHOT_MISS);
    CHECK("Fehlschlag: kein Treffer gezaehlt", whiff_stats.hit == 0);
    CHECK("Fehlschlag: Geschoss ist verschwunden", in_flight(whiff) == 0);

    simcore_destroy(ground);
    simcore_destroy(whiff);
}

static void test_determinism(void) {
    simcore_world_t *first = range_world();
    simcore_world_t *second = range_world();
    CHECK("Determinismus: zwei gleiche Welten", first != NULL && second != NULL);
    if (!first || !second) {
        return;
    }

    fire(first, SHOOTER, NEAR_TARGET);
    fire(second, SHOOTER, NEAR_TARGET);
    fire(first, SHOOTER, WHIFF_TARGET);
    fire(second, SHOOTER, WHIFF_TARGET);
    tick_to(first, 7);
    tick_to(second, 7);
    simcore_projectile_view_t left = { 0 };
    simcore_projectile_view_t right = { 0 };
    simcore_get_projectile(first, 0, &left);
    simcore_get_projectile(second, 0, &right);
    CHECK("Determinismus: gleiche Flughoehe nach sieben Ticks",
          left.height == right.height && left.x == right.x && left.y == right.y);
    CHECK("Determinismus: gleicher Hash mitten im Flug", hashes_equal(first, second));

    tick_to(first, 60);
    tick_to(second, 60);
    simcore_shot_stats_t one = stats_of(first);
    simcore_shot_stats_t two = stats_of(second);
    CHECK("Determinismus: gleiche Trefferlage",
          one.hit == two.hit && one.landed == two.landed
          && one.missed == two.missed && one.last_ticks == two.last_ticks);
    CHECK("Determinismus: gleicher Hash nach dem Flug", hashes_equal(first, second));
    CHECK("Determinismus: Treffer und Fehlschlag zusammen", one.hit == 1 && one.missed == 1);

    simcore_destroy(first);
    simcore_destroy(second);
}

static void test_save_midflight(void) {
    simcore_world_t *world = range_world();
    CHECK("Save: Welt fuer den Flug", world != NULL);
    if (!world) {
        return;
    }
    fire(world, SHOOTER, NEAR_TARGET);
    tick_to(world, 3);

    size_t size = 0;
    CHECK("Save: Groesse abfragbar", simcore_save_size(world, &size) == SIMCORE_OK);
    uint8_t *buffer = size ? malloc(size) : NULL;
    CHECK("Save: Puffer steht", buffer != NULL && size > 0);
    if (!buffer) {
        simcore_destroy(world);
        return;
    }
    CHECK("Save: Schreiben gelingt", simcore_save(world, buffer, size) == SIMCORE_OK);

    simcore_world_t *loaded = NULL;
    simcore_create(&loaded);
    CHECK("Save: Laden gelingt", simcore_load(loaded, buffer, size) == SIMCORE_OK);
    CHECK("Save: geladener Flug hat denselben Hash", hashes_equal(world, loaded));
    CHECK("Save: das Geschoss fliegt nach dem Laden weiter", in_flight(loaded) == 1);

    tick_to(world, 30);
    tick_to(loaded, 30);
    CHECK("Save: Trefferlage nach dem Laden gleich", stats_of(loaded).last_ticks == stats_of(world).last_ticks);
    CHECK("Save: Hash nach dem Flug gleich", hashes_equal(world, loaded));

    free(buffer);
    simcore_destroy(world);
    simcore_destroy(loaded);
}

static void test_limits_and_errors(void) {
    simcore_world_t *world = range_world();
    CHECK("Grenzen: Welt steht", world != NULL);
    if (!world) {
        return;
    }

    CHECK("Grenzen: unbekanntes Ziel wird abgewiesen",
          fire_result(world, SHOOTER, 99) == SIMCORE_ERR_SITE_NOT_FOUND);
    CHECK("Grenzen: Schuss auf sich selbst wird abgewiesen",
          fire_result(world, SHOOTER, SHOOTER) == SIMCORE_ERR_INVALID_ARG);

    /* Acht Geschosse gleichzeitig sind erlaubt, das neunte nicht. */
    int accepted = 0;
    for (int i = 0; i < 8; ++i) {
        if (fire(world, SHOOTER, FAR_TARGET) == SIMCORE_OK) {
            accepted += 1;
        }
    }
    CHECK("Grenzen: acht Geschosse gleichzeitig", accepted == 8);
    CHECK("Grenzen: das neunte wird abgewiesen",
          fire_result(world, SHOOTER, FAR_TARGET) == SIMCORE_ERR_PROJECTILE_LIMIT);

    tick_to(world, 60);
    simcore_shot_stats_t stats = stats_of(world);
    CHECK("Grenzen: alle acht sind angekommen", stats.fired == 8
          && stats.hit + stats.landed + stats.missed == 8);
    CHECK("Grenzen: danach ist wieder Platz", fire(world, SHOOTER, NEAR_TARGET) == SIMCORE_OK);

    simcore_destroy(world);
}

void run_projectile_tests(void) {
    test_shot_is_state();
    test_ground_and_whiff();
    test_determinism();
    test_save_midflight();
    test_limits_and_errors();
}
