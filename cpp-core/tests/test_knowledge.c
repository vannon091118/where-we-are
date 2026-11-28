/* Wissen und Erkenntnis: ein gemeinsamer Pool je Domäne, Tageswurf, Erkenntnis.

   Geprüft über die öffentliche API. Der Kern kennt keine Zahlen aus content/;
   Rezepte und Kandidaten meldet der Test selbst an. Geprüft wird die Regel:
   Wissen entsteht nur aus Arbeit, Domänen bleiben getrennt, der Pool wird nie
   verbraucht, Material kostet das Experiment, und alles überlebt Save und Load. */
#include "test_harness.h"

#define DAY 144
#define STORE 1
#define TREE 2
#define RECIPE_CHOP 10
#define DISCOVERY_SHAFT 1
#define DISCOVERY_LATE 2

static int assign_work(simcore_world_t *world, int citizen_id, int site_id) {
    simcore_command_t_payload command = { SIMCORE_CMD_ASSIGN_WORK, citizen_id, site_id, 0, 0 };
    return simcore_dispatch(world, &command);
}

static int craft(simcore_world_t *world, int citizen_id, int recipe_id) {
    simcore_command_t_payload command = { SIMCORE_CMD_ASSIGN_RECIPE, citizen_id, recipe_id, 0, 0 };
    return simcore_dispatch(world, &command);
}

static int define_chop(simcore_world_t *world) {
    simcore_recipe_t recipe = {
        RECIPE_CHOP, SIMCORE_SITE_TREE, -1, SIMCORE_RES_BRANCH, 10000,
        SIMCORE_RES_WOOD_LOG, 1000, SIMCORE_DOMAIN_EXTRACTION, 0
    };
    return simcore_define_recipe(world, &recipe) == SIMCORE_OK;
}

static int define_discovery(simcore_world_t *world, uint32_t id, int64_t threshold,
                            uint32_t requires, int input, int64_t amount) {
    simcore_discovery_t discovery = {
        id, SIMCORE_DOMAIN_EXTRACTION, threshold, 0, requires, input, amount
    };
    return simcore_define_discovery(world, &discovery) == SIMCORE_OK;
}

static int64_t lot_of(simcore_world_t *world, int site, int resource) {
    int64_t amount = -1;
    if (simcore_get_site_resource(world, (uint32_t)site, (simcore_resource_t)resource, &amount)
        != SIMCORE_OK) {
        return -1;
    }
    return amount;
}

static int cycles_of(simcore_world_t *world, int index) {
    simcore_citizen_view_t view = { 0 };
    if (!citizen(world, index, &view)) {
        return -1;
    }
    return (int)view.work_cycles;
}

static simcore_knowledge_view_t knowledge_of(simcore_world_t *world) {
    simcore_knowledge_view_t view = { 0 };
    simcore_get_knowledge(world, &view);
    return view;
}

/* Siedlung ohne Mahlzeiten: nur Arbeit zählt, kein Hunger dazwischen. Lager
   mit Ästen, Wald mit Ästen, fünf Personen. */
static simcore_world_t *workshop(uint64_t seed, int citizens) {
    simcore_world_t *world = NULL;
    simcore_config_t config = { seed, 10, DAY, 0, SIMCORE_RES_BERRY, 875, 1000, 400, 700, 300 };
    if (simcore_create(&world) != SIMCORE_OK) {
        return NULL;
    }
    if (simcore_init(world, &config) != SIMCORE_OK) {
        simcore_destroy(world);
        return NULL;
    }
    int built = add_site(world, STORE, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_site(world, TREE, SIMCORE_SITE_TREE, 3, 0)
        && add_lot(world, STORE, SIMCORE_RES_BRANCH, 200000)
        && add_lot(world, TREE, SIMCORE_RES_BRANCH, 200000);
    for (int id = 1; built && id <= citizens; ++id) {
        built = add_citizen(world, id, 100, 900);
    }
    if (!built) {
        simcore_destroy(world);
        return NULL;
    }
    return world;
}

void run_knowledge_tests(void) {
    /* Ein frischer Stand weiß nichts: Pools leer, keine Kandidaten. */
    simcore_world_t *fresh = workshop(202, 1);
    simcore_knowledge_view_t empty = knowledge_of(fresh);
    CHECK("Ein frischer Stand hat einen leeren Pool",
        fresh && empty.known == 0 && empty.events == 0 && empty.candidates == 0
        && empty.pools[SIMCORE_DOMAIN_FORAGING - 1] == 0
        && empty.pools[SIMCORE_DOMAIN_EXTRACTION - 1] == 0);

    /* Ohne Arbeit wächst nichts — auch nicht mit Kandidaten im Spiel. */
    simcore_world_t *idle = workshop(202, 2);
    int idle_ready = idle && define_discovery(idle, DISCOVERY_SHAFT, 50, 0, -1, 0)
        && tick_to(idle, DAY * 3);
    simcore_knowledge_view_t idle_view = knowledge_of(idle);
    CHECK("Ohne Arbeit entsteht kein Wissen",
        idle_ready && idle_view.pools[SIMCORE_DOMAIN_FORAGING - 1] == 0
        && idle_view.pools[SIMCORE_DOMAIN_EXTRACTION - 1] == 0
        && idle_view.known == 0);

    /* Arbeit am Ort mehrt den Pool der Tätigkeit: ohne Rezept Handsammlung. */
    simcore_world_t *forage = workshop(303, 1);
    int forage_ready = forage && assign_work(forage, 1, TREE) == SIMCORE_OK
        && tick_to(forage, DAY);
    simcore_knowledge_view_t forage_view = knowledge_of(forage);
    int cycles = cycles_of(forage, 0);
    /* Jeder Arbeitstakt zählt zwei Einheiten: der Pool ist gerade, wächst mit
       der Arbeit und bleibt in der Domäne der Tätigkeit. */
    int64_t forage_pool = forage_view.pools[SIMCORE_DOMAIN_FORAGING - 1];
    CHECK("Arbeit ohne Rezept mehrt die Handsammlung",
        forage_ready && cycles > 0 && forage_pool > 0 && forage_pool % 2 == 0
        && forage_pool >= (int64_t)cycles * 2 && forage_pool <= 2LL * DAY
        && forage_view.pools[SIMCORE_DOMAIN_EXTRACTION - 1] == 0);

    /* Mit Rezept schreibt dieselbe Arbeit in die Domäne des Rezepts. */
    simcore_world_t *chop = workshop(303, 1);
    int chop_ready = chop && define_chop(chop) && craft(chop, 1, RECIPE_CHOP) == SIMCORE_OK
        && tick_to(chop, DAY);
    simcore_knowledge_view_t chop_view = knowledge_of(chop);
    int64_t chop_pool = chop_view.pools[SIMCORE_DOMAIN_EXTRACTION - 1];
    CHECK("Arbeit mit Rezept mehrt dessen Domäne",
        chop_ready && cycles_of(chop, 0) > 0 && chop_pool > 0 && chop_pool % 2 == 0
        && chop_pool <= 2LL * DAY && chop_view.pools[SIMCORE_DOMAIN_FORAGING - 1] == 0);

    /* Unter der Schwelle wird nichts erkannt, auch nicht nach vielen Tagen. */
    simcore_world_t *low = workshop(404, 1);
    int low_ready = low && define_chop(low) && craft(low, 1, RECIPE_CHOP) == SIMCORE_OK
        && define_discovery(low, DISCOVERY_SHAFT, 100000000, 0, -1, 0)
        && tick_to(low, DAY * 20);
    CHECK("Unter der Schwelle wird nichts erkannt",
        low_ready && knowledge_of(low).known == 0
        && knowledge_of(low).last == 0);

    /* Über der Schwelle fällt die Erkenntnis am Tageswechsel, nicht mittendrin. */
    simcore_world_t *early = workshop(404, 1);
    int early_ready = early && define_chop(early) && craft(early, 1, RECIPE_CHOP) == SIMCORE_OK
        && define_discovery(early, DISCOVERY_SHAFT, 50, 0, -1, 0);
    int mid_day = 0;
    if (early_ready && tick_to(early, 40)) {
        simcore_knowledge_view_t now = knowledge_of(early);
        mid_day = now.pools[SIMCORE_DOMAIN_EXTRACTION - 1] >= 50
            && now.known == 0 && now.events == 0;
    }
    CHECK("Vor dem Tageswechsel bleibt die Erkenntnis aus", early_ready && mid_day);

    /* Der Wurf ist deterministisch: gleicher Seed, gleicher Tag, gleiche Wahl. */
    simcore_world_t *left = workshop(505, 2);
    simcore_world_t *right = workshop(505, 2);
    int twin_ready = left && right && define_chop(left) && define_chop(right)
        && define_discovery(left, DISCOVERY_SHAFT, 50, 0, -1, 0)
        && define_discovery(right, DISCOVERY_SHAFT, 50, 0, -1, 0)
        && craft(left, 1, RECIPE_CHOP) == SIMCORE_OK && craft(left, 2, RECIPE_CHOP) == SIMCORE_OK
        && craft(right, 1, RECIPE_CHOP) == SIMCORE_OK && craft(right, 2, RECIPE_CHOP) == SIMCORE_OK
        && tick_to(left, DAY * 30) && tick_to(right, DAY * 30);
    CHECK("Der Tageswurf ist deterministisch",
        twin_ready && hashes_equal(left, right)
        && knowledge_of(left).last == knowledge_of(right).last);

    /* Irgendwann kommt sie: über dreißig Tage fällt mindestens eine. */
    simcore_knowledge_view_t twin_view = knowledge_of(left);
    CHECK("Über der Schwelle kommt die Erkenntnis",
        twin_ready && twin_view.known > 0 && twin_view.events == twin_view.known
        && twin_view.last == DISCOVERY_SHAFT);

    /* Wissen wird nie verbraucht: der Pool bleibt nach der Erkenntnis stehen. */
    CHECK("Der Pool bleibt nach der Erkenntnis erhalten",
        twin_ready && twin_view.pools[SIMCORE_DOMAIN_EXTRACTION - 1] > 50);

    /* Die Erkenntnis kostet Material aus dem Lager, sonst nichts. */
    simcore_world_t *plain = workshop(606, 1);
    simcore_world_t *cost = workshop(606, 1);
    int cost_ready = plain && cost && define_chop(plain) && define_chop(cost)
        && craft(plain, 1, RECIPE_CHOP) == SIMCORE_OK && craft(cost, 1, RECIPE_CHOP) == SIMCORE_OK
        && define_discovery(cost, DISCOVERY_SHAFT, 50, 0, SIMCORE_RES_BRANCH, 5000)
        && tick_to(plain, DAY * 30) && tick_to(cost, DAY * 30);
    int discovered = cost_ready && knowledge_of(cost).known == 1;
    /* Beide Läufe verbrauchen Äste fürs Rezept; der Unterschied ist genau das
       Experiment. */
    CHECK("Die Erkenntnis kostet Material aus dem Lager",
        cost_ready && discovered
        && lot_of(plain, STORE, SIMCORE_RES_BRANCH) - lot_of(cost, STORE, SIMCORE_RES_BRANCH)
            == 5000);
    CHECK("Wissen ist kein Können: die Arbeit bleibt dieselbe",
        cost_ready && discovered && cycles_of(plain, 0) == cycles_of(cost, 0)
        && lot_of(plain, STORE, SIMCORE_RES_WOOD_LOG) == lot_of(cost, STORE, SIMCORE_RES_WOOD_LOG));

    /* Fehlt das Material, bleibt der Kandidat und der Tag ist vertan. */
    simcore_world_t *missing = workshop(707, 1);
    int missing_ready = missing && define_chop(missing) && craft(missing, 1, RECIPE_CHOP) == SIMCORE_OK
        && define_discovery(missing, DISCOVERY_SHAFT, 50, 0, SIMCORE_RES_STONE, 5000)
        && tick_to(missing, DAY * 30);
    CHECK("Ohne Material bleibt der Kandidat offen",
        missing_ready && knowledge_of(missing).known == 0
        && knowledge_of(missing).pools[SIMCORE_DOMAIN_EXTRACTION - 1] > 50);

    /* Eine offene Voraussetzung blockiert den Kandidaten. */
    simcore_world_t *blocked = workshop(808, 1);
    int blocked_ready = blocked && define_chop(blocked) && craft(blocked, 1, RECIPE_CHOP) == SIMCORE_OK
        && define_discovery(blocked, DISCOVERY_LATE, 50, DISCOVERY_SHAFT, -1, 0)
        && tick_to(blocked, DAY * 30);
    CHECK("Ohne Voraussetzung wird ein Folgeschritt nicht erkannt",
        blocked_ready && knowledge_of(blocked).known == 0);

    /* Die Anmeldung selbst: doppelte Kennung und falsche Domäne werden abgewiesen. */
    simcore_world_t *rules = workshop(909, 1);
    simcore_discovery_t twice = {
        DISCOVERY_SHAFT, SIMCORE_DOMAIN_EXTRACTION, 100, 0, 0, -1, 0
    };
    simcore_discovery_t wrong = { 9, 0, 100, 0, 0, -1, 0 };
    CHECK("Doppelte Kennung und falsche Domäne werden abgewiesen",
        rules && simcore_define_discovery(rules, &twice) == SIMCORE_OK
        && simcore_define_discovery(rules, &twice) == SIMCORE_ERR_DISCOVERY_EXISTS
        && simcore_define_discovery(rules, &wrong) == SIMCORE_ERR_INVALID_ARG);

    /* Wissen ist Zustand: es überlebt Save und Laden. */
    size_t size = 0;
    uint8_t *buffer = NULL;
    int written = twin_ready && simcore_save_size(left, &size) == SIMCORE_OK
        && (buffer = (uint8_t *)malloc(size)) != NULL
        && simcore_save(left, buffer, size) == SIMCORE_OK;
    simcore_world_t *loaded = workshop(505, 2);
    int restored = written && loaded && simcore_load(loaded, buffer, size) == SIMCORE_OK;
    simcore_knowledge_view_t loaded_view = knowledge_of(loaded);
    CHECK("Wissen überlebt Save und Laden",
        restored && hashes_equal(left, loaded)
        && loaded_view.known == knowledge_of(left).known
        && loaded_view.last == knowledge_of(left).last
        && loaded_view.pools[SIMCORE_DOMAIN_EXTRACTION - 1]
            == knowledge_of(left).pools[SIMCORE_DOMAIN_EXTRACTION - 1]);
    free(buffer);

    if (fresh) simcore_destroy(fresh);
    if (idle) simcore_destroy(idle);
    if (forage) simcore_destroy(forage);
    if (chop) simcore_destroy(chop);
    if (low) simcore_destroy(low);
    if (early) simcore_destroy(early);
    if (left) simcore_destroy(left);
    if (right) simcore_destroy(right);
    if (plain) simcore_destroy(plain);
    if (cost) simcore_destroy(cost);
    if (missing) simcore_destroy(missing);
    if (blocked) simcore_destroy(blocked);
    if (rules) simcore_destroy(rules);
    if (loaded) simcore_destroy(loaded);
}
