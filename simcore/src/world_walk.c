/* M6.1: begehbarer Weg aus der Kern-Wahrheit. Die Route ist eine Query:
   kein Zustand, kein Save und kein Hash. Der Host pfadet nicht selbst. */
#include "world_internal.h"

#include <string.h>

#define WALK_CELLS (SIMCORE_REGION_FIELD_COLS * SIMCORE_REGION_FIELD_ROWS)

static int walk_cell_index(int32_t col, int32_t row) {
    return row * SIMCORE_REGION_FIELD_COLS + col;
}

static int walk_cell_blocked(const simcore_world_t *world, int32_t col, int32_t row) {
    if (!world_field_buildable(world, col, row)) {
        return 1;
    }
    if (!world_room_cell_walkable(world, col, row)) {
        return 1;
    }
    for (uint32_t i = 0; i < world->site_count; ++i) {
        int32_t span_w = 0;
        int32_t span_h = 0;
        const simcore_site_t *site = &world->sites[i];
        world_site_span(site->type_id, &span_w, &span_h);
        if (col >= site->x && col < site->x + span_w
            && row >= site->y && row < site->y + span_h) {
            return 1;
        }
    }
    return 0;
}

/* Feste Nachbarordnung Nord, Ost, Süd, West: derselbe Zustand ergibt auf jeder
   Maschine denselben kürzesten Weg. */
static const int32_t WALK_DC[4] = { 0, 1, 0, -1 };
static const int32_t WALK_DR[4] = { -1, 0, 1, 0 };

simcore_result_t simcore_walk_route(const simcore_world_t *world,
                                    int32_t from_col, int32_t from_row,
                                    int32_t to_col, int32_t to_row,
                                    int32_t *out_cols, int32_t *out_rows,
                                    uint32_t step_capacity,
                                    uint32_t *out_count) {
    if (!out_count || !out_cols || !out_rows || step_capacity == 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    *out_count = 0;
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) return ready;
    if (from_col < 0 || from_row < 0 || to_col < 0 || to_row < 0
        || from_col >= SIMCORE_REGION_FIELD_COLS
        || from_row >= SIMCORE_REGION_FIELD_ROWS
        || to_col >= SIMCORE_REGION_FIELD_COLS
        || to_row >= SIMCORE_REGION_FIELD_ROWS) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (walk_cell_blocked(world, from_col, from_row)
        || walk_cell_blocked(world, to_col, to_row)) {
        return SIMCORE_ERR_NO_PATH;
    }

    int32_t start = walk_cell_index(from_col, from_row);
    int32_t target = walk_cell_index(to_col, to_row);
    int32_t parent[WALK_CELLS];
    int32_t queue[WALK_CELLS];
    uint8_t seen[WALK_CELLS];
    memset(parent, -1, sizeof(parent));
    memset(seen, 0, sizeof(seen));
    int32_t head = 0;
    int32_t tail = 0;
    queue[tail++] = start;
    seen[start] = 1;
    parent[start] = start;
    while (head < tail && !seen[target]) {
        int32_t current = queue[head++];
        int32_t col = current % SIMCORE_REGION_FIELD_COLS;
        int32_t row = current / SIMCORE_REGION_FIELD_COLS;
        for (int i = 0; i < 4; ++i) {
            int32_t next_col = col + WALK_DC[i];
            int32_t next_row = row + WALK_DR[i];
            if (next_col < 0 || next_row < 0
                || next_col >= SIMCORE_REGION_FIELD_COLS
                || next_row >= SIMCORE_REGION_FIELD_ROWS) {
                continue;
            }
            int32_t next = walk_cell_index(next_col, next_row);
            if (seen[next] || walk_cell_blocked(world, next_col, next_row)) {
                continue;
            }
            seen[next] = 1;
            parent[next] = current;
            queue[tail++] = next;
        }
    }
    if (!seen[target]) return SIMCORE_ERR_NO_PATH;

    int32_t count = 0;
    for (int32_t at = target; at != start; at = parent[at]) {
        ++count;
    }
    ++count;
    if ((uint32_t)count > step_capacity) return SIMCORE_ERR_OVERFLOW;
    int32_t at = target;
    for (int32_t i = count - 1; i >= 0; --i) {
        out_cols[i] = at % SIMCORE_REGION_FIELD_COLS;
        out_rows[i] = at / SIMCORE_REGION_FIELD_COLS;
        at = parent[at];
    }
    *out_count = (uint32_t)count;
    return SIMCORE_OK;
}
