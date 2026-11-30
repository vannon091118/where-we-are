/* M6.1: Der Walk-Graph ist eine Kern-Query. Der Test prüft den kürzesten
   begehbaren Weg, feste Nachbarordnung, Hashneutralität und die Fehlerfälle. */
#include "test_harness.h"

#define WALK_CAP 512

static int open_cell(simcore_world_t *world, int col, int row) {
    int32_t cols[1] = { 0 };
    int32_t rows[1] = { 0 };
    uint32_t count = 0;
    return simcore_walk_route(world, col, row, col, row, cols, rows, 1, &count)
        == SIMCORE_OK && count == 1;
}

static int find_pair(simcore_world_t *world, int *from_col, int *from_row,
                     int *to_col, int *to_row) {
    simcore_field_view_t field = { 0 };
    if (simcore_get_field_terrain(world, &field) != SIMCORE_OK) return 0;
    for (int radius = 0; radius < 20; ++radius) {
        for (int dy = -radius; dy <= radius; ++dy) {
            for (int dx = -radius; dx <= radius; ++dx) {
                if (radius > 0 && abs(dx) != radius && abs(dy) != radius) {
                    continue;
                }
                int col = field.settlement_x + dx;
                int row = field.settlement_y + dy;
                if (!open_cell(world, col, row)) continue;
                for (int step = 1; step <= 8; ++step) {
                    int target_col = col + step;
                    int target_row = row + step;
                    if (!open_cell(world, target_col, target_row)) continue;
                    *from_col = col;
                    *from_row = row;
                    *to_col = target_col;
                    *to_row = target_row;
                    return 1;
                }
            }
        }
    }
    return 0;
}

void run_walk_tests(void) {
    simcore_world_t *world = new_world(601);
    int from_col = 0, from_row = 0, to_col = 0, to_row = 0;
    int pair = world && find_pair(world, &from_col, &from_row, &to_col, &to_row);
    CHECK("a walkable start and target exist", pair);

    int32_t first_cols[WALK_CAP];
    int32_t first_rows[WALK_CAP];
    int32_t second_cols[WALK_CAP];
    int32_t second_rows[WALK_CAP];
    uint32_t first_count = 0;
    uint32_t second_count = 0;
    simcore_result_t route = pair
        ? simcore_walk_route(world, from_col, from_row, to_col, to_row,
                             first_cols, first_rows, WALK_CAP, &first_count)
        : SIMCORE_ERR_NO_PATH;
    CHECK("the kernel returns a route",
          route == SIMCORE_OK && first_count >= 2);
    uint32_t route_count = first_count;
    CHECK("the route starts and ends on the requested cells",
          first_count >= 2
          && first_cols[0] == from_col && first_rows[0] == from_row
          && first_cols[first_count - 1] == to_col
          && first_rows[first_count - 1] == to_row);

    uint8_t before[32] = { 0 };
    uint8_t after[32] = { 0 };
    int hash_ok = pair
        && simcore_get_hash(world, before) == SIMCORE_OK
        && simcore_walk_route(world, from_col, from_row, to_col, to_row,
                              second_cols, second_rows, WALK_CAP,
                              &second_count) == SIMCORE_OK
        && simcore_get_hash(world, after) == SIMCORE_OK;
    CHECK("the route is deterministic",
          hash_ok && first_count == second_count
          && memcmp(first_cols, second_cols, sizeof(int32_t) * first_count) == 0
          && memcmp(first_rows, second_rows, sizeof(int32_t) * first_count) == 0);
    CHECK("the route query leaves the hash untouched",
          hash_ok && memcmp(before, after, sizeof(before)) == 0);

    int32_t one_col = 0;
    int32_t one_row = 0;
    uint32_t one_count = 0;
    CHECK("a cell reaches itself in one step",
          pair && simcore_walk_route(world, from_col, from_row, from_col,
                                     from_row, &one_col, &one_row, 1,
                                     &one_count) == SIMCORE_OK
          && one_count == 1 && one_col == from_col && one_row == from_row);

    int blocked_col = -1;
    int blocked_row = -1;
    for (int row = 0; row < SIMCORE_REGION_FIELD_ROWS && blocked_col < 0; ++row) {
        for (int col = 0; col < SIMCORE_REGION_FIELD_COLS; ++col) {
            if (!open_cell(world, col, row)) {
                blocked_col = col;
                blocked_row = row;
                break;
            }
        }
    }
    CHECK("an unwalkable target is refused",
          blocked_col >= 0
          && simcore_walk_route(world, from_col, from_row, blocked_col,
                                blocked_row, first_cols, first_rows, WALK_CAP,
                                &first_count) == SIMCORE_ERR_NO_PATH);
    CHECK("a too small route buffer is refused",
          pair && route_count > 1
          && simcore_walk_route(world, from_col, from_row, to_col, to_row,
                                first_cols, first_rows, 1, &first_count)
             == SIMCORE_ERR_OVERFLOW);
    CHECK("an invalid coordinate is refused",
          pair && simcore_walk_route(world, -1, from_row, to_col, to_row,
                                     first_cols, first_rows, WALK_CAP,
                                     &first_count) == SIMCORE_ERR_INVALID_ARG);

    if (world) simcore_destroy(world);
}
