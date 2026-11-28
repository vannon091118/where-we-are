/* Weltkarte: vorgespielte Geschichte, Regionen aus dem Seed, Karawanen aus dem
   Tick, Ereignisse, Ansprüche und Persistenz nach Save/Load. */
#include "test_harness.h"

static int same_regions(simcore_world_t *left, simcore_world_t *right) {
    uint32_t count = 0;
    if (simcore_get_region_count(left, &count) != SIMCORE_OK) return 0;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_region_view_t a = {0};
        simcore_region_view_t b = {0};
        if (simcore_get_region(left, i, &a) != SIMCORE_OK) return 0;
        if (simcore_get_region(right, i, &b) != SIMCORE_OK) return 0;
        if (a.id != b.id || a.terrain != b.terrain || a.climate != b.climate
            || a.population != b.population || a.garrison != b.garrison
            || a.wood != b.wood || a.stone != b.stone || a.ore != b.ore
            || a.food != b.food || a.faction != b.faction) {
            return 0;
        }
    }
    return 1;
}

static int same_history(simcore_world_t *left, simcore_world_t *right) {
    uint32_t a = 0;
    uint32_t b = 0;
    if (simcore_get_history_count(left, &a) != SIMCORE_OK) return 0;
    if (simcore_get_history_count(right, &b) != SIMCORE_OK) return 0;
    if (a != b || a == 0) return 0;
    for (uint32_t i = 0; i < a; ++i) {
        simcore_history_view_t x = {0};
        simcore_history_view_t y = {0};
        if (simcore_get_history(left, i, &x) != SIMCORE_OK) return 0;
        if (simcore_get_history(right, i, &y) != SIMCORE_OK) return 0;
        if (x.year != y.year || x.kind != y.kind || x.region != y.region || x.faction != y.faction) {
            return 0;
        }
    }
    return 1;
}

static uint32_t civ_regions(simcore_world_t *world, int32_t faction) {
    uint32_t count = 0;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_view_t view = {0};
        if (simcore_get_region(world, i, &view) == SIMCORE_OK && view.faction == faction) {
            count += 1u;
        }
    }
    return count;
}

static int home_borders_powers(simcore_world_t *world, uint32_t home) {
    simcore_region_view_t probe = {0};
    if (simcore_get_region(world, home, &probe) != SIMCORE_OK) return 0;
    int powers = 0;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_view_t other = {0};
        if (simcore_get_region(world, i, &other) != SIMCORE_OK) return 0;
        int adjacent = (probe.col == other.col
                && (probe.row - other.row == 1 || other.row - probe.row == 1))
            || (probe.row == other.row
                && (probe.col - other.col == 1 || other.col - probe.col == 1));
        if (adjacent && other.faction >= SIMCORE_FACTION_CROWN
            && other.faction <= SIMCORE_FACTION_MARCH) {
            powers += 1;
        }
    }
    return powers >= 2;
}

static int caravan_moves(simcore_world_t *world) {
    simcore_caravan_view_t before = {0};
    simcore_caravan_view_t after = {0};
    if (simcore_get_caravan(world, 0, &before) != SIMCORE_OK) return 0;
    if (!tick_to(world, 7)) return 0;
    if (simcore_get_caravan(world, 0, &after) != SIMCORE_OK) return 0;
    return before.from == after.from && before.to == after.to && before.progress != after.progress;
}

static int events_arrive(simcore_world_t *world) {
    uint32_t before = 0;
    uint32_t after = 0;
    simcore_event_view_t event = {0};
    if (simcore_get_event_count(world, &before) != SIMCORE_OK) return 0;
    if (!tick_to(world, 288)) return 0;
    if (simcore_get_event_count(world, &after) != SIMCORE_OK) return 0;
    if (simcore_get_event(world, 0, &event) != SIMCORE_OK) return 0;
    return before == 0 && after == 1 && event.region >= 1 && event.region <= SIMCORE_MAX_REGIONS
        && event.kind >= 0 && event.kind < SIMCORE_EVENT_KINDS;
}

void run_world_tests(void) {
    uint32_t count = 0;
    uint32_t home = 0;
    uint32_t claims = 0;
    int32_t years = 0;
    uint32_t events = 0;
    simcore_history_view_t entry = {0};
    int64_t stone = 0;
    simcore_region_view_t region = {0};

    simcore_world_t *world = new_world(20261128);
    simcore_world_t *same = new_world(20261128);
    simcore_world_t *other = new_world(7);

    CHECK("world has twelve regions",
        world && same && other
        && simcore_get_region_count(world, &count) == SIMCORE_OK && count == SIMCORE_MAX_REGIONS);
    CHECK("the world was pre-simulated for sixty years",
        simcore_get_history_year(world, &years) == SIMCORE_OK && years == SIMCORE_HISTORY_YEARS
        && simcore_get_history_count(world, &events) == SIMCORE_OK && events > 0);
    CHECK("history ends where the player arrives",
        simcore_get_history(world, 0, &entry) == SIMCORE_OK
        && entry.kind == SIMCORE_HISTORY_ARRIVAL
        && entry.year == SIMCORE_HISTORY_YEARS
        && entry.region >= 1 && entry.region <= SIMCORE_MAX_REGIONS);
    CHECK("the same seed replays the same history", same_history(world, same));
    CHECK("three powers survive the years",
        civ_regions(world, SIMCORE_FACTION_CROWN) >= 2 && civ_regions(world, SIMCORE_FACTION_CROWN) <= 6
        && civ_regions(world, SIMCORE_FACTION_HAVEN) >= 2 && civ_regions(world, SIMCORE_FACTION_HAVEN) <= 6
        && civ_regions(world, SIMCORE_FACTION_MARCH) >= 2 && civ_regions(world, SIMCORE_FACTION_MARCH) <= 6);
    CHECK("home region is free land between the powers",
        simcore_get_home_region(world, &home) == SIMCORE_OK
        && simcore_get_region(world, home, &region) == SIMCORE_OK
        && region.faction == SIMCORE_FACTION_PLAYER
        && region.neighbour_of_player == 0
        && home_borders_powers(world, home)
        && region.garrison <= 12);
    CHECK("same seed gives the same world", same_regions(world, same));
    CHECK("another seed gives another world", !same_regions(world, other));
    CHECK("regions carry terrain and wealth",
        simcore_get_region(world, 0, &region) == SIMCORE_OK
        && region.terrain >= 0 && region.terrain < SIMCORE_TERRAIN_COUNT
        && region.climate >= 0 && region.climate < SIMCORE_CLIMATE_COUNT
        && region.wood > 0 && region.stone > 0 && region.ore >= 0 && region.food > 0
        && region.population > 0 && region.garrison > 0);

    CHECK("caravans move with the clock", caravan_moves(world));

    simcore_world_t *calendar = new_world(20261128);
    CHECK("events arrive every second day", events_arrive(calendar));

    /* Expansion: Nachbarregion, stark genug, bezahlt. */
    simcore_world_t *expand = new_world(20261128);
    CHECK("build a settlement to expand from",
        expand && add_site(expand, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(expand, 1, SIMCORE_RES_STONE, 200)
        && add_lot(expand, 1, SIMCORE_RES_BERRY, 200000));
    for (int id = 1; id <= 12; ++id) {
        add_citizen(expand, id, 100, 900);
    }

    uint32_t candidate = 0;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_view_t probe = {0};
        if (simcore_get_region(expand, i, &probe) == SIMCORE_OK
            && probe.faction != SIMCORE_FACTION_PLAYER && probe.neighbour_of_player
            && probe.garrison <= 12 && probe.claim_cost <= 200) {
            candidate = probe.id;
            break;
        }
    }
    CHECK("a neighbour region is available", candidate > 0);

    uint32_t far = 0;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_view_t probe = {0};
        if (simcore_get_region(expand, i, &probe) == SIMCORE_OK
            && probe.faction != SIMCORE_FACTION_PLAYER && !probe.neighbour_of_player) {
            far = probe.id;
            break;
        }
    }
    CHECK("a far region exists", far > 0);
    CHECK("a far region cannot be claimed",
        far > 0 && simcore_claim_region(expand, far) == SIMCORE_ERR_REGION_FAR);
    CHECK("own region is not claimable",
        simcore_claim_region(expand, home + 1) == SIMCORE_ERR_REGION_OWNED);

    uint32_t cost = 0;
    if (candidate > 0) {
        simcore_get_region(expand, candidate - 1, &region);
        cost = (uint32_t)region.claim_cost;
    }
    CHECK("claim changes ownership",
        candidate > 0 && simcore_claim_region(expand, candidate) == SIMCORE_OK
        && simcore_get_region(expand, candidate - 1, &region) == SIMCORE_OK
        && region.faction == SIMCORE_FACTION_PLAYER
        && simcore_get_claim_count(expand, &claims) == SIMCORE_OK && claims == 1);
    CHECK("claim was paid from the store",
        simcore_get_site_resource(expand, 1, SIMCORE_RES_STONE, &stone) == SIMCORE_OK
        && stone == 200 - (int64_t)cost);
    CHECK("claim is not repeatable",
        simcore_claim_region(expand, candidate) == SIMCORE_ERR_REGION_OWNED);

    /* Persistenz: Besitz und Kartenstand überleben Save und Load. */
    size_t size = 0;
    int restored = 0;
    if (simcore_save_size(expand, &size) == SIMCORE_OK) {
        uint8_t *buffer = (uint8_t *)malloc(size);
        if (buffer) {
            simcore_world_t *copy = new_world(1);
            if (copy && simcore_save(expand, buffer, size) == SIMCORE_OK
                && simcore_load(copy, buffer, size) == SIMCORE_OK) {
                simcore_region_view_t loaded = {0};
                uint32_t loaded_home = 0;
                restored = same_regions(expand, copy)
                    && simcore_get_home_region(copy, &loaded_home) == SIMCORE_OK
                    && loaded_home == home
                    && simcore_get_region(copy, candidate - 1, &loaded) == SIMCORE_OK
                    && loaded.faction == SIMCORE_FACTION_PLAYER
                    && hashes_equal(expand, copy);
            }
            simcore_destroy(copy);
            free(buffer);
        }
    }
    CHECK("world survives save and load", restored);

    /* Zu wenig Steine: der Anspruch wird abgelehnt und ändert nichts. */
    simcore_world_t *poor = new_world(20261128);
    CHECK("build a poor settlement",
        poor && add_site(poor, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(poor, 1, SIMCORE_RES_BERRY, 200000));
    for (int id = 1; id <= 12; ++id) {
        add_citizen(poor, id, 100, 900);
    }
    CHECK("claim without stone is refused",
        candidate > 0 && simcore_claim_region(poor, candidate) == SIMCORE_ERR_INSUFFICIENT_RESOURCE
        && simcore_get_region(poor, candidate - 1, &region) == SIMCORE_OK
        && region.faction != SIMCORE_FACTION_PLAYER);

    /* Zu wenige Bürger: die Garnison ist zu stark. */
    simcore_world_t *weak = new_world(20261128);
    CHECK("build a weak settlement",
        weak && add_site(weak, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(weak, 1, SIMCORE_RES_STONE, 200)
        && add_lot(weak, 1, SIMCORE_RES_BERRY, 200000));
    CHECK("claim against a strong garrison is refused",
        candidate > 0 && simcore_claim_region(weak, candidate) == SIMCORE_ERR_REGION_TOO_STRONG);

    simcore_destroy(world);
    simcore_destroy(same);
    simcore_destroy(other);
    simcore_destroy(calendar);
    simcore_destroy(expand);
    simcore_destroy(poor);
    simcore_destroy(weak);
}
