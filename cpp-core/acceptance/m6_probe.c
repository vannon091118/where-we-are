/* M6.5: ein headless Lauf über alle M6-Kernmechaniken. Die Probe schreibt nur
   beobachtete Kernwerte; sie führt keine zweite Simulation und keine eigene
   Passierbarkeitsregel ein. */
#include "test_harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int ok;
    int route_steps;
    int route_deterministic;
    int route_hash_same;
    int agent_count;
    int distinct_homes;
    int moving;
    int progress_start;
    int progress_after;
    int agent_hash_same;
    int wear_value;
    int wear_level;
    int cost_before;
    int cost_after;
    int picked;
    int capacity;
    int overload_status;
    int source_after;
    int delivered;
    int target_after;
    int cargo_after;
    int save_hash_same;
    char save_hash[65];
} probe_t;

static void hex_hash(const uint8_t raw[32], char out[65]) {
    static const char digits[] = "0123456789abcdef";
    for (int i = 0; i < 32; ++i) {
        out[i * 2] = digits[raw[i] >> 4];
        out[i * 2 + 1] = digits[raw[i] & 15];
    }
    out[64] = '\0';
}

static int open_cell(simcore_world_t *world, int32_t col, int32_t row) {
    int32_t c[1] = { 0 };
    int32_t r[1] = { 0 };
    uint32_t count = 0;
    return simcore_walk_route(world, col, row, col, row, c, r, 1, &count)
        == SIMCORE_OK && count == 1;
}

static int find_pair(simcore_world_t *world, int32_t *from_col,
                     int32_t *from_row) {
    simcore_field_view_t field = { 0 };
    if (simcore_get_field_terrain(world, &field) != SIMCORE_OK) return 0;
    for (int32_t dy = 0; dy < 20; ++dy) {
        for (int32_t dx = 0; dx < 20; ++dx) {
            int32_t col = field.settlement_x + dx;
            int32_t row = field.settlement_y + dy;
            if (open_cell(world, col, row) && open_cell(world, col + 1, row)) {
                *from_col = col;
                *from_row = row;
                return 1;
            }
        }
    }
    return 0;
}

static int query_agents(simcore_world_t *world, probe_t *p) {
    int32_t cols[20];
    int32_t rows[20];
    for (int i = 0; i < 20; ++i) {
        simcore_agent_view_t agent = { 0 };
        if (simcore_get_agent(world, (uint32_t)i, &agent) != SIMCORE_OK) {
            return 0;
        }
        cols[i] = agent.col;
        rows[i] = agent.row;
    }
    p->distinct_homes = 1;
    for (int i = 0; i < 20; ++i) {
        for (int j = i + 1; j < 20; ++j) {
            if (cols[i] == cols[j] && rows[i] == rows[j]) {
                p->distinct_homes = 0;
            }
        }
    }
    p->agent_count = 20;
    return 1;
}

int main(int argc, char **argv) {
    probe_t p;
    memset(&p, 0, sizeof(p));
    simcore_world_t *world = new_world(606);
    if (!world) return 1;
    int built = add_site(world, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_site(world, 2, SIMCORE_SITE_TREE, 0, 0)
        && add_lot(world, 1, SIMCORE_RES_BERRY, 100);
    for (int id = 1; id <= 20 && built; ++id) {
        built = add_citizen(world, id, 950, 900);
    }
    int32_t from_col = 0;
    int32_t from_row = 0;
    int pair = built && find_pair(world, &from_col, &from_row);
    if (!pair) {
        simcore_destroy(world);
        return 1;
    }

    int32_t route_a_col[8] = { 0 };
    int32_t route_a_row[8] = { 0 };
    int32_t route_b_col[8] = { 0 };
    int32_t route_b_row[8] = { 0 };
    uint32_t route_a = 0;
    uint32_t route_b = 0;
    uint8_t before[32] = { 0 };
    uint8_t after[32] = { 0 };
    p.ok = simcore_get_hash(world, before) == SIMCORE_OK
        && simcore_walk_route(world, from_col, from_row, from_col + 1,
                              from_row, route_a_col, route_a_row, 8,
                              &route_a) == SIMCORE_OK
        && simcore_walk_route(world, from_col, from_row, from_col + 1,
                              from_row, route_b_col, route_b_row, 8,
                              &route_b) == SIMCORE_OK
        && simcore_get_hash(world, after) == SIMCORE_OK
        && route_a == 2 && route_b == 2
        && route_a_col[0] == from_col && route_a_col[1] == from_col + 1;
    p.route_steps = (int)route_a;
    p.route_deterministic = route_a == route_b
        && memcmp(route_a_col, route_b_col, sizeof(route_a_col)) == 0
        && memcmp(route_a_row, route_b_row, sizeof(route_a_row)) == 0;
    p.route_hash_same = memcmp(before, after, sizeof(before)) == 0;

    p.agent_hash_same = simcore_get_hash(world, before) == SIMCORE_OK;
    p.ok = p.ok && query_agents(world, &p)
        && simcore_get_hash(world, after) == SIMCORE_OK;
    p.agent_hash_same = p.agent_hash_same
        && memcmp(before, after, sizeof(before)) == 0;
    p.ok = p.ok && p.agent_count == 20 && p.distinct_homes == 1;

    simcore_agent_view_t moving_agent = { 0 };
    p.ok = p.ok && tick_to(world, 1)
        && simcore_get_agent(world, 0, &moving_agent) == SIMCORE_OK
        && moving_agent.action == SIMCORE_CITIZEN_TO_FOOD
        && moving_agent.moving == 1;
    p.moving = moving_agent.moving;
    p.progress_start = moving_agent.progress_milli;
    p.ok = p.ok && tick_to(world, 1)
        && simcore_get_agent(world, 0, &moving_agent) == SIMCORE_OK;
    p.progress_after = moving_agent.progress_milli;
    p.ok = p.ok && p.progress_after > p.progress_start;

    uint32_t base_cost = 0;
    uint32_t worn_cost = 0;
    p.ok = p.ok && simcore_walk_cost(world, from_col, from_row, from_col + 1,
                                     from_row, &base_cost) == SIMCORE_OK;
    for (int i = 0; i < 100 && p.ok; ++i) {
        uint32_t trace = 0;
        p.ok = simcore_walk_trace(world, from_col, from_row, from_col + 1,
                                  from_row, &trace) == SIMCORE_OK;
    }
    uint32_t wear = 0;
    int32_t level = 0;
    p.ok = p.ok
        && simcore_get_wear(world, from_col, from_row, &wear, &level)
           == SIMCORE_OK
        && simcore_walk_cost(world, from_col, from_row, from_col + 1,
                             from_row, &worn_cost) == SIMCORE_OK;
    p.wear_value = (int)wear;
    p.wear_level = level;
    p.cost_before = (int)base_cost;
    p.cost_after = (int)worn_cost;
    p.ok = p.ok && wear == 100 && level == 3 && worn_cost < base_cost;

    int64_t load_out = 0;
    int64_t rejected = 0;
    int64_t dropped = 0;
    int64_t source_before = 0;
    int64_t target_after = 0;
    int overload = 0;
    p.ok = p.ok
        && simcore_get_site_resource(world, 1, SIMCORE_RES_BERRY, &source_before)
           == SIMCORE_OK
        && simcore_transport_pickup(world, 1, 1, SIMCORE_RES_BERRY, 6, &load_out)
           == SIMCORE_OK
        && simcore_get_site_resource(world, 1, SIMCORE_RES_BERRY, &source_before)
           == SIMCORE_OK
        && simcore_transport_pickup(world, 1, 1, SIMCORE_RES_BERRY, 5, &rejected)
           == SIMCORE_ERR_TOO_HEAVY;
    p.ok = p.ok && load_out == 6;
    overload = (int)simcore_transport_pickup(world, 1, 1, SIMCORE_RES_BERRY, 5,
                                             &rejected);
    p.overload_status = overload;
    p.ok = p.ok && overload == SIMCORE_ERR_TOO_HEAVY && rejected == 0;
    int32_t cargo_resource = -1;
    int64_t cargo_amount = 0;
    int64_t capacity = 0;
    p.ok = p.ok
        && simcore_get_cargo(world, 1, &cargo_resource, &cargo_amount, &capacity)
           == SIMCORE_OK
        && capacity == 10 && cargo_amount == 6;
    p.capacity = (int)capacity;
    p.picked = (int)cargo_amount;
    p.source_after = (int)source_before;
    p.ok = p.ok
        && simcore_transport_dropoff(world, 1, 2, &dropped) == SIMCORE_OK
        && dropped == 6
        && simcore_get_site_resource(world, 2, SIMCORE_RES_BERRY, &target_after)
           == SIMCORE_OK
        && target_after == 6
        && simcore_get_cargo(world, 1, &cargo_resource, &cargo_amount, &capacity)
           == SIMCORE_OK
        && cargo_amount == 0;
    p.delivered = (int)dropped;
    p.target_after = (int)target_after;
    p.cargo_after = (int)cargo_amount;
    p.ok = p.ok && p.delivered == 6 && p.target_after == 6 && p.cargo_after == 0;

    size_t size = 0;
    p.ok = p.ok && simcore_save_size(world, &size) == SIMCORE_OK && size > 0;
    uint8_t *blob = p.ok ? malloc(size) : NULL;
    simcore_world_t *loaded = p.ok ? new_world(606) : NULL;
    uint8_t current[32] = { 0 };
    uint8_t loaded_hash[32] = { 0 };
    p.ok = p.ok && simcore_get_hash(world, current) == SIMCORE_OK;
    if (p.ok && blob && loaded) {
        p.ok = simcore_save(world, blob, size) == SIMCORE_OK
            && simcore_load(loaded, blob, size) == SIMCORE_OK
            && simcore_get_hash(loaded, loaded_hash) == SIMCORE_OK;
    } else {
        p.ok = 0;
    }
    if (p.ok) hex_hash(loaded_hash, p.save_hash);
    p.save_hash_same = p.ok && memcmp(current, loaded_hash, sizeof(current)) == 0;
    p.ok = p.ok && p.save_hash_same;

    FILE *file = argc > 1 ? fopen(argv[1], "wb") : NULL;
    if (file) {
        fprintf(file, "{\n  \"slice\": \"M6.5\",\n");
        fprintf(file, "  \"route\": {\"steps\": %d, \"deterministic\": %s, "
                "\"hashUnchanged\": %s},\n", p.route_steps,
                p.route_deterministic ? "true" : "false",
                p.route_hash_same ? "true" : "false");
        fprintf(file, "  \"agents\": {\"count\": %d, \"distinctHomes\": %s, "
                "\"moving\": %d, \"progressStart\": %d, \"progressAfter\": %d, "
                "\"hashUnchanged\": %s},\n", p.agent_count,
                p.distinct_homes ? "true" : "false", p.moving,
                p.progress_start, p.progress_after,
                p.agent_hash_same ? "true" : "false");
        fprintf(file, "  \"wear\": {\"runs\": 100, \"value\": %d, "
                "\"level\": %d, \"costBefore\": %d, \"costAfter\": %d},\n",
                p.wear_value, p.wear_level, p.cost_before, p.cost_after);
        fprintf(file, "  \"transport\": {\"picked\": %d, \"capacity\": %d, "
                "\"overloadStatus\": %d, \"sourceAfter\": %d, "
                "\"delivered\": %d, \"targetAfter\": %d, \"cargoAfter\": %d},\n",
                p.picked, p.capacity, p.overload_status, p.source_after,
                p.delivered, p.target_after, p.cargo_after);
        fprintf(file, "  \"save\": {\"hashSame\": %s, \"hash\": \"%s\"}\n",
                p.save_hash_same ? "true" : "false", p.save_hash);
        fprintf(file, "}\n");
        fclose(file);
    } else {
        p.ok = 0;
    }
    free(blob);
    if (loaded) simcore_destroy(loaded);
    simcore_destroy(world);
    return p.ok ? 0 : 1;
}
