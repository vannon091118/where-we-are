#include "test_harness.h"

/* Können: wächst aus Arbeit, trägt die Fähigkeit, überlebt Laden und gated die
   Herstellung. Die Erwartungen stehen in content/practice.json. */

#define RECIPE_LOCKED 21
#define RECIPE_FREE 22
#define DISCOVERY_SHAFT 3
/* Ein Zyklus ist fertig, wenn 100 Fortschrittspunkte zusammen sind; satt gibt es
   zwei je Takt. */
#define ONE_CYCLE_TICKS 50
#define DAY_TICKS 144

static int define_shaft(simcore_world_t *world, uint32_t id, uint32_t requires,
                        int32_t domain) {
    simcore_recipe_t recipe = {
        id, SIMCORE_SITE_TREE, -1, SIMCORE_RES_BRANCH, 1000,
        SIMCORE_RES_WOOD_LOG, 1000, domain, requires
    };
    return simcore_define_recipe(world, &recipe) == SIMCORE_OK;
}

/* Bestand einer Stätte, wie ihn der Kern meldet. */
static int64_t lot(simcore_world_t *world, uint32_t site, int resource) {
    int64_t amount = -1;
    if (simcore_get_site_resource(world, site, (simcore_resource_t)resource, &amount)
        != SIMCORE_OK) {
        return -1;
    }
    return amount;
}

static int define_discovery(simcore_world_t *world, uint32_t id, int32_t domain) {
    simcore_discovery_t discovery = {
        id, domain, 1, 0, 0, -1, 0
    };
    return simcore_define_discovery(world, &discovery) == SIMCORE_OK;
}

static int craft(simcore_world_t *world, int citizen_id, int recipe_id) {
    simcore_command_t_payload command = { SIMCORE_CMD_ASSIGN_RECIPE, citizen_id, recipe_id, 0, 0 };
    return simcore_dispatch(world, &command);
}

static int knowledge_of(simcore_world_t *world, simcore_knowledge_view_t *view) {
    return simcore_get_knowledge(world, view) == SIMCORE_OK;
}

/* Der Tageswurf trifft nicht immer: bis zu acht Tage, dann muss er stehen. */
static int discover(simcore_world_t *world, uint32_t id) {
    simcore_knowledge_view_t view = { 0 };
    for (int day = 0; day < 8; ++day) {
        if (!tick_to(world, DAY_TICKS) || !knowledge_of(world, &view)) {
            return 0;
        }
        if (view.last == id) {
            return 1;
        }
    }
    return 0;
}

/* Welt mit Lager, Baum und einer arbeitenden Person. */
static simcore_world_t *work_world(uint64_t seed) {
    simcore_world_t *world = new_world(seed);
    if (!world) {
        return NULL;
    }
    int ready = add_site(world, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_site(world, 2, SIMCORE_SITE_TREE, 2, 0)
        && add_lot(world, 1, SIMCORE_RES_BERRY, 4000000)
        && add_lot(world, 1, SIMCORE_RES_BRANCH, 500000)
        && add_lot(world, 2, SIMCORE_RES_BRANCH, 500000)
        && add_citizen(world, 1, 0, 1000)
        && simcore_assign_workplace(world, 1, 2) == SIMCORE_OK;
    if (!ready) {
        simcore_destroy(world);
        return NULL;
    }
    return world;
}

void run_skill_tests(void) {
    simcore_world_t *world = work_world(4242);
    simcore_knowledge_view_t before = { 0 };
    CHECK("Ohne Arbeit steht das Können auf null",
        world && knowledge_of(world, &before)
        && before.skill[SIMCORE_DOMAIN_FORAGING - 1] == 0);

    /* Ein Punkt je 24 Zyklen: 24 * 50 Takt sind der erste Punkt. */
    CHECK("Arbeit mehrt das Können der Domäne",
        world && tick_to(world, ONE_CYCLE_TICKS * 40)
        && knowledge_of(world, &before)
        && before.skill[SIMCORE_DOMAIN_FORAGING - 1] >= 1
        && before.skill[SIMCORE_DOMAIN_FORAGING - 1] <= 100);

    /* Die Fähigkeit ist Können plus Poolbeitrag, gedeckelt wie im Dokument. */
    int64_t from_pool = before.pools[SIMCORE_DOMAIN_FORAGING - 1] / 2000;
    if (from_pool > 25) {
        from_pool = 25;
    }
    simcore_recipe_view_t forged = { 0 };
    CHECK("Fähigkeit ist Können plus Beitrag des Pools",
        world && define_shaft(world, RECIPE_FREE, 0, SIMCORE_DOMAIN_FORAGING)
        && simcore_get_recipe(world, RECIPE_FREE, &forged) == SIMCORE_OK
        && forged.domain == SIMCORE_DOMAIN_FORAGING
        && forged.skill == before.skill[SIMCORE_DOMAIN_FORAGING - 1]
        && forged.ability == forged.skill + (int32_t)from_pool);

    /* Gesperrtes Rezept: die Erkenntnis fehlt, also gibt es keine Zuweisung. */
    simcore_world_t *gate = work_world(4343);
    CHECK("Rezept ohne erkannte Voraussetzung ist gesperrt",
        gate && define_shaft(gate, RECIPE_LOCKED, DISCOVERY_SHAFT, SIMCORE_DOMAIN_EXTRACTION)
        && craft(gate, 1, RECIPE_LOCKED) == SIMCORE_ERR_RECIPE_LOCKED);
    simcore_recipe_view_t locked = { 0 };
    CHECK("Die Rezeptauskunft nennt Sperre und Voraussetzung",
        gate && simcore_get_recipe(gate, RECIPE_LOCKED, &locked) == SIMCORE_OK
        && locked.unlocked == 0 && locked.requires == DISCOVERY_SHAFT);

    /* Tage Arbeit: der Kandidat steht an der Schwelle, der Wurf trifft. */
    CHECK("Erst die Erkenntnis macht das Rezept herstellbar",
        gate && define_discovery(gate, DISCOVERY_SHAFT, SIMCORE_DOMAIN_FORAGING)
        && discover(gate, DISCOVERY_SHAFT)
        && craft(gate, 1, RECIPE_LOCKED) == SIMCORE_OK);
    CHECK("Die Rezeptauskunft meldet die Freischaltung",
        gate && simcore_get_recipe(gate, RECIPE_LOCKED, &locked) == SIMCORE_OK
        && locked.unlocked == 1);

    /* Rezept ohne Voraussetzung: der Ertrag bleibt genau die Rezeptmenge. */
    simcore_world_t *plain = work_world(4444);
    CHECK("Rezept ohne Voraussetzung liefert unverändert seine Menge",
        plain && define_shaft(plain, RECIPE_FREE, 0, SIMCORE_DOMAIN_EXTRACTION)
        && craft(plain, 1, RECIPE_FREE) == SIMCORE_OK
        && tick_to(plain, ONE_CYCLE_TICKS)
        && lot(plain, 1, SIMCORE_RES_WOOD_LOG) == 1000);

    /* Erkanntes Rezept: Können und Pool heben den Ertrag spürbar. */
    simcore_world_t *better = work_world(4545);
    int prepared = better
        && define_shaft(better, RECIPE_LOCKED, DISCOVERY_SHAFT, SIMCORE_DOMAIN_EXTRACTION)
        && define_discovery(better, DISCOVERY_SHAFT, SIMCORE_DOMAIN_FORAGING)
        && discover(better, DISCOVERY_SHAFT)
        && craft(better, 1, RECIPE_LOCKED) == SIMCORE_OK
        && tick_to(better, ONE_CYCLE_TICKS * 40);
    CHECK("Erkanntes Rezept fällt besser aus als seine Menge",
        prepared && lot(better, 1, SIMCORE_RES_WOOD_LOG) > 1000);

    /* Können ist erarbeitet, nicht abgeleitet: es steht im Save. */
    simcore_knowledge_view_t worked = { 0 };
    size_t size = 0;
    uint8_t *save = NULL;
    simcore_world_t *loaded = new_world(0);
    int saved = world && knowledge_of(world, &worked)
        && simcore_save_size(world, &size) == SIMCORE_OK
        && (save = (uint8_t *)malloc(size)) != NULL
        && simcore_save(world, save, size) == SIMCORE_OK
        && loaded && simcore_load(loaded, save, size) == SIMCORE_OK;
    simcore_knowledge_view_t restored = { 0 };
    CHECK("Können überlebt Save und Laden",
        saved && knowledge_of(loaded, &restored)
        && restored.skill[SIMCORE_DOMAIN_FORAGING - 1]
            == worked.skill[SIMCORE_DOMAIN_FORAGING - 1]
        && restored.skill[SIMCORE_DOMAIN_FORAGING - 1] > 0
        && hashes_equal(world, loaded));

    free(save);
    simcore_destroy(world);
    simcore_destroy(loaded);
    simcore_destroy(gate);
    simcore_destroy(plain);
    simcore_destroy(better);
}
