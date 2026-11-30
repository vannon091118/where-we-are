/* M6.3: Wegeverschleiß ist Weltzustand. Ein Trace schreibt, die Route liest
   nur. Vier Stufen, sinkende Wegkosten, Save/Load und Hash bleiben konsistent. */
#include "test_harness.h"

static int wear_open(simcore_world_t *world, int col, int row) {
    int32_t c[1] = { 0 };
    int32_t r[1] = { 0 };
    uint32_t count = 0;
    return simcore_walk_route(world, col, row, col, row, c, r, 1, &count)
        == SIMCORE_OK && count == 1;
}

static int find_pair(simcore_world_t *world, int *from_col, int *from_row) {
    simcore_field_view_t field = { 0 };
    if (simcore_get_field_terrain(world, &field) != SIMCORE_OK) return 0;
    for (int dy = 0; dy < 12; ++dy) {
        for (int dx = 0; dx < 12; ++dx) {
            int col = field.settlement_x + dx;
            int row = field.settlement_y + dy;
            if (wear_open(world, col, row) && wear_open(world, col + 1, row)) {
                *from_col = col;
                *from_row = row;
                return 1;
            }
        }
    }
    return 0;
}

void run_wear_tests(void) {
    simcore_world_t *world = new_world(604);
    int from_col = 0, from_row = 0;
    int pair = world && find_pair(world, &from_col, &from_row);
    CHECK("a short walkable pair exists", pair);

    uint32_t base_cost = 0;
    uint32_t trace_count = 0;
    uint8_t before[32] = { 0 };
    uint8_t after[32] = { 0 };
    int ready = pair
        && simcore_walk_cost(world, from_col, from_row, from_col + 1,
                            from_row, &base_cost) == SIMCORE_OK
        && simcore_get_hash(world, before) == SIMCORE_OK
        && simcore_walk_trace(world, from_col, from_row, from_col + 1,
                              from_row, &trace_count) == SIMCORE_OK
        && trace_count == 2;
    CHECK("one walk writes two field steps", ready);

    for (int i = 0; i < 99 && ready; ++i) {
        ready = simcore_walk_trace(world, from_col, from_row, from_col + 1,
                                   from_row, &trace_count) == SIMCORE_OK;
    }
    uint32_t wear = 0;
    int32_t level = 0;
    int worn = ready
        && simcore_get_wear(world, from_col, from_row, &wear, &level)
           == SIMCORE_OK
        && wear == 100 && level == 3;
    CHECK("one hundred walks reach the fourth wear stage", worn);

    uint32_t worn_cost = 0;
    int cheaper = worn
        && simcore_walk_cost(world, from_col, from_row, from_col + 1,
                            from_row, &worn_cost) == SIMCORE_OK
        && worn_cost < base_cost;
    CHECK("worn way costs less", cheaper);
    CHECK("wear changes the hash", simcore_get_hash(world, after) == SIMCORE_OK
          && memcmp(before, after, sizeof(before)) != 0);

    size_t size = 0;
    int round_trip = worn && simcore_save_size(world, &size) == SIMCORE_OK
        && size > 0;
    uint8_t *blob = round_trip ? malloc(size) : NULL;
    simcore_world_t *loaded = round_trip ? new_world(604) : NULL;
    uint8_t loaded_hash[32] = { 0 };
    round_trip = round_trip && blob && loaded
        && simcore_save(world, blob, size) == SIMCORE_OK
        && simcore_load(loaded, blob, size) == SIMCORE_OK
        && simcore_get_hash(loaded, loaded_hash) == SIMCORE_OK;
    uint32_t loaded_wear = 0;
    int32_t loaded_level = 0;
    int restored = round_trip
        && memcmp(after, loaded_hash, sizeof(after)) == 0
        && simcore_get_wear(loaded, from_col, from_row, &loaded_wear,
                            &loaded_level) == SIMCORE_OK
        && loaded_wear == 100 && loaded_level == 3;
    CHECK("wear survives save and load with the same hash", restored);
    CHECK("wear rejects an unknown field",
          simcore_get_wear(world, -1, 0, &wear, &level)
          == SIMCORE_ERR_INVALID_ARG);

    free(blob);
    if (loaded) simcore_destroy(loaded);
    if (world) simcore_destroy(world);
}
