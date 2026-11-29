/* Prüfungen der eigenständigen Arbeitssuche.

   Die Personen wählen ihre Stätte selbst; die Regel liest Weltlage und
   Fraktionstendenz. Geprüft werden: Aus-Zustand, Zuweisung am Tageswechsel,
   Tendenz je Volk, Vorrang des Hungers, fehlende Stätten, Determinismus und
   Save/Load. */
#include "test_harness.h"

#define NPC_SITE_FIRST 2
#define NPC_SITE_TREE 2
#define NPC_SITE_BUSH 3
#define NPC_SITE_STONE 4
#define NPC_SITE_ORE 5
#define NPC_SITE_COAL 6

static simcore_world_t *npc_world(uint64_t seed, int32_t tendency, int64_t food,
                                  int64_t material, int tree_yield, int autonomy) {
    simcore_world_t *world = new_world(seed);
    if (!world) {
        return NULL;
    }
    int ok = add_site(world, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(world, 1, SIMCORE_RES_BERRY, food)
        && add_lot(world, 1, SIMCORE_RES_BRANCH, material)
        && add_lot(world, 1, SIMCORE_RES_STONE, material)
        && add_lot(world, 1, SIMCORE_RES_IRON_ORE, material)
        && add_lot(world, 1, SIMCORE_RES_COAL, material);
    static const int32_t types[5] = {
        SIMCORE_SITE_TREE, SIMCORE_SITE_BUSH, SIMCORE_SITE_STONE_SCATTER,
        SIMCORE_SITE_ORE_NODE, SIMCORE_SITE_COAL_NODE
    };
    static const int32_t resources[5] = {
        SIMCORE_RES_BRANCH, SIMCORE_RES_BERRY, SIMCORE_RES_STONE,
        SIMCORE_RES_IRON_ORE, SIMCORE_RES_COAL
    };
    for (int index = 0; index < 5; ++index) {
        int id = NPC_SITE_FIRST + index;
        int32_t yield_amount = (id == NPC_SITE_TREE) ? tree_yield : 5000;
        ok = ok && add_site(world, id, types[index], 20 + index * 10, 20)
            && add_lot(world, id, resources[index], 50000)
            && set_yield(world, id, resources[index], yield_amount, 120000);
    }
    for (int index = 0; index < 6; ++index) {
        ok = ok && add_citizen(world, index + 1, 0, 900);
    }
    if (!ok) {
        simcore_destroy(world);
        return NULL;
    }
    if (autonomy) {
        simcore_set_npc_autonomy(world, 1);
    }
    simcore_set_npc_tendency(world, tendency);
    return world;
}

static int assigned(const simcore_world_t *world) {
    uint32_t count = 0;
    if (simcore_get_citizen_count(world, &count) != SIMCORE_OK) {
        return -1;
    }
    int total = 0;
    for (uint32_t index = 0; index < count; ++index) {
        simcore_citizen_view_t view = { 0 };
        if (simcore_get_citizen(world, index, &view) == SIMCORE_OK && view.workplace != 0) {
            total += 1;
        }
    }
    return total;
}

static int workers_at_type(const simcore_world_t *world, int32_t type) {
    uint32_t count = 0;
    if (simcore_get_citizen_count(world, &count) != SIMCORE_OK) {
        return -1;
    }
    int total = 0;
    for (uint32_t index = 0; index < count; ++index) {
        simcore_citizen_view_t view = { 0 };
        if (simcore_get_citizen(world, index, &view) != SIMCORE_OK || view.workplace == 0) {
            continue;
        }
        uint32_t site_type = 0;
        int32_t x = 0;
        int32_t y = 0;
        if (simcore_get_site_info(world, view.workplace, &site_type, &x, &y) == SIMCORE_OK
            && (int32_t)site_type == type) {
            total += 1;
        }
    }
    return total;
}

static int stone_workers(const simcore_world_t *world) {
    int stone = workers_at_type(world, SIMCORE_SITE_STONE_SCATTER);
    int ore = workers_at_type(world, SIMCORE_SITE_ORE_NODE);
    int coal = workers_at_type(world, SIMCORE_SITE_COAL_NODE);
    return (stone < 0 || ore < 0 || coal < 0) ? -1 : stone + ore + coal;
}

static int run_npc(int32_t tendency, int64_t food, int64_t material, int tree_yield,
                   int* out_food, int* out_stone, int* out_wood) {
    simcore_world_t *world = npc_world(31, tendency, food, material, tree_yield, 1);
    int ok = world && tick_to(world, 144);
    if (ok && out_food) *out_food = workers_at_type(world, SIMCORE_SITE_BUSH);
    if (ok && out_stone) *out_stone = stone_workers(world);
    if (ok && out_wood) *out_wood = workers_at_type(world, SIMCORE_SITE_TREE);
    simcore_destroy(world);
    return ok;
}

static int npc_off_is_quiet(void) {
    simcore_world_t *world = npc_world(41, SIMCORE_FACTION_CROWN, 500000, 0, 0, 0);
    simcore_npc_view_t view = { 0 };
    int ok = world && tick_to(world, 144) && assigned(world) == 0
        && simcore_get_npc(world, &view) == SIMCORE_OK
        && view.enabled == 0 && view.decisions == 0;
    simcore_destroy(world);
    return ok;
}

static int npc_assigns_on_day_boundary(void) {
    simcore_world_t *world = npc_world(42, SIMCORE_FACTION_NEUTRAL, 500000, 500000, 0, 1);
    int ok = world && tick_to(world, 143) && assigned(world) == 0;
    simcore_npc_view_t view = { 0 };
    ok = ok && tick_to(world, 1) && assigned(world) == 6
        && simcore_get_npc(world, &view) == SIMCORE_OK
        && view.decisions == 6 && view.unemployed == 0;
    simcore_destroy(world);
    return ok;
}

static int npc_tendency_shapes_choice(void) {
    int food = 0, stone = 0, wood = 0;
    /* Krone bei gedecktem Vorrat: Stein und Erz, nicht Beeren. */
    if (!run_npc(SIMCORE_FACTION_CROWN, 500000, 0, 5000, &food, &stone, &wood)
        || stone < 4 || food > 1) {
        return 0;
    }
    /* Hafen bei knappem Vorrat: Beeren. */
    if (!run_npc(SIMCORE_FACTION_HAVEN, 0, 0, 5000, &food, &stone, &wood)
        || food < 4) {
        return 0;
    }
    /* Mark bei gedecktem Vorrat: Holz. */
    if (!run_npc(SIMCORE_FACTION_MARCH, 500000, 0, 5000, &food, &stone, &wood)
        || wood < 4) {
        return 0;
    }
    return 1;
}

static int npc_hunger_beats_tendency(void) {
    int food = 0, stone = 0, wood = 0;
    /* Dieselbe Krone, aber leerer Vorrat und gedeckte Werkstoffe: der Mangel
       führt an die Stauden, obwohl die Krone sonst Stein bevorzugt. */
    return run_npc(SIMCORE_FACTION_CROWN, 0, 500000, 5000, &food, &stone, &wood)
        && food >= 4 && stone == 0;
}

static int npc_tendency_from_world(void) {
    simcore_world_t *first = new_world(77);
    simcore_world_t *second = npc_world(77, 0, 500000, 0, 5000, 1);
    simcore_npc_view_t left = { 0 };
    simcore_npc_view_t right = { 0 };
    int ok = first && second
        && simcore_get_npc(first, &left) == SIMCORE_OK
        && simcore_get_npc(second, &right) == SIMCORE_OK
        && left.resolved != SIMCORE_FACTION_PLAYER
        && left.resolved >= SIMCORE_FACTION_NEUTRAL
        && left.resolved <= SIMCORE_FACTION_MARCH
        && left.resolved == right.resolved
        && right.tendency == 0;
    simcore_destroy(first);
    simcore_destroy(second);
    return ok;
}

static int npc_without_sites_is_idle(void) {
    simcore_world_t *world = new_world(88);
    simcore_npc_view_t view = { 0 };
    int ok = world && add_site(world, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(world, 1, SIMCORE_RES_BERRY, 500000)
        && add_citizen(world, 1, 0, 900) && add_citizen(world, 2, 0, 900)
        && simcore_set_npc_autonomy(world, 1) == SIMCORE_OK
        && tick_to(world, 144)
        && assigned(world) == 0
        && simcore_get_npc(world, &view) == SIMCORE_OK
        && view.idle == 2 && view.unemployed == 2;
    simcore_destroy(world);
    return ok;
}

static int npc_is_deterministic(void) {
    simcore_world_t *left = npc_world(99, SIMCORE_FACTION_HAVEN, 0, 500000, 5000, 1);
    simcore_world_t *right = npc_world(99, SIMCORE_FACTION_HAVEN, 0, 500000, 5000, 1);
    simcore_npc_view_t left_view = { 0 };
    simcore_npc_view_t right_view = { 0 };
    int ok = left && right && tick_to(left, 2000) && tick_to(right, 2000)
        && hashes_equal(left, right)
        && simcore_get_npc(left, &left_view) == SIMCORE_OK
        && simcore_get_npc(right, &right_view) == SIMCORE_OK
        && left_view.decisions == right_view.decisions
        && left_view.switches == right_view.switches;
    simcore_destroy(left);
    simcore_destroy(right);
    return ok;
}

static int npc_survives_save_and_load(void) {
    simcore_world_t *world = npc_world(123, SIMCORE_FACTION_CROWN, 0, 0, 5000, 1);
    simcore_world_t *loaded = new_world(0);
    size_t size = 0;
    uint8_t *buffer = NULL;
    int ok = world && loaded && tick_to(world, 300)
        && simcore_save_size(world, &size) == SIMCORE_OK && size > 0
        && (buffer = (uint8_t *)malloc(size)) != NULL
        && simcore_save(world, buffer, size) == SIMCORE_OK
        && simcore_load(loaded, buffer, size) == SIMCORE_OK
        && simcore_set_npc_autonomy(loaded, 1) == SIMCORE_OK
        && simcore_set_npc_tendency(loaded, SIMCORE_FACTION_CROWN) == SIMCORE_OK
        && tick_to(world, 300) && tick_to(loaded, 300)
        && hashes_equal(world, loaded);
    free(buffer);
    simcore_destroy(world);
    simcore_destroy(loaded);
    return ok;
}

static int npc_switches_from_empty_site(void) {
    simcore_world_t *world = npc_world(55, SIMCORE_FACTION_MARCH, 500000, 0, 0, 1);
    int64_t left = 0;
    simcore_npc_view_t view = { 0 };
    int ok = world && tick_to(world, 144) && workers_at_type(world, SIMCORE_SITE_TREE) >= 4
        && simcore_get_site_resource(world, NPC_SITE_TREE, SIMCORE_RES_BRANCH, &left) == SIMCORE_OK;
    if (ok) {
        simcore_command_t_payload consume = {
            SIMCORE_CMD_CONSUME_LOT, NPC_SITE_TREE, SIMCORE_RES_BRANCH, left, 0
        };
        ok = simcore_dispatch(world, &consume) == SIMCORE_OK
            && tick_to(world, 144)
            && workers_at_type(world, SIMCORE_SITE_TREE) == 0
            && simcore_get_npc(world, &view) == SIMCORE_OK
            && view.switches >= 4 && view.unemployed == 0;
    }
    simcore_destroy(world);
    return ok;
}

void run_npc_tests(void) {
    CHECK("npc: off by default leaves nobody assigned", npc_off_is_quiet());
    CHECK("npc: day boundary assigns every free person", npc_assigns_on_day_boundary());
    CHECK("npc: faction tendency shapes the choice", npc_tendency_shapes_choice());
    CHECK("npc: hunger beats faction tendency", npc_hunger_beats_tendency());
    CHECK("npc: tendency resolves from the neighbourhood", npc_tendency_from_world());
    CHECK("npc: no work site means idle, not a fake job", npc_without_sites_is_idle());
    CHECK("npc: decisions are deterministic", npc_is_deterministic());
    CHECK("npc: chosen workplaces survive save and load", npc_survives_save_and_load());
    CHECK("npc: an empty site forces a switch", npc_switches_from_empty_site());
}
