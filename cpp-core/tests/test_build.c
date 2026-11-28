/* Bauen: Räume auf dem Bauraster. Kosten, Belegung, Grenzen, Wiederholung und
   Persistenz. Jede Zahl kommt aus dem Kern; die Erwartungen sind bewusst klein. */
#include "test_harness.h"

static int build_room(simcore_world_t *world, int id, int type, int col, int row) {
    simcore_command_t_payload command = { SIMCORE_CMD_BUILD_ROOM, id, type, col, row };
    return simcore_dispatch(world, &command) == SIMCORE_OK;
}

static simcore_result_t build_status(simcore_world_t *world, int id, int type, int col, int row) {
    simcore_command_t_payload command = { SIMCORE_CMD_BUILD_ROOM, id, type, col, row };
    return simcore_dispatch(world, &command);
}

static int64_t lot(simcore_world_t *world, int site, int resource) {
    int64_t amount = 0;
    if (simcore_get_site_resource(world, (uint32_t)site, (simcore_resource_t)resource, &amount)
        != SIMCORE_OK) {
        return -1;
    }
    return amount;
}

static int rooms_equal(simcore_world_t *left, simcore_world_t *right) {
    uint32_t a = 0;
    uint32_t b = 0;
    if (simcore_get_room_count(left, &a) != SIMCORE_OK) return 0;
    if (simcore_get_room_count(right, &b) != SIMCORE_OK) return 0;
    if (a != b) return 0;
    for (uint32_t i = 0; i < a; ++i) {
        simcore_room_view_t x = {0};
        simcore_room_view_t y = {0};
        if (simcore_get_room(left, i, &x) != SIMCORE_OK) return 0;
        if (simcore_get_room(right, i, &y) != SIMCORE_OK) return 0;
        if (x.id != y.id || x.type != y.type || x.col != y.col || x.row != y.row
            || x.width != y.width || x.height != y.height) {
            return 0;
        }
    }
    return 1;
}

void run_build_tests(void) {
    simcore_world_t *world = new_world(20261128);
    uint32_t count = 0;
    simcore_room_view_t room = {0};

    CHECK("a settlement can be founded for building",
        world && add_site(world, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(world, 1, SIMCORE_RES_BRANCH, 40)
        && add_lot(world, 1, SIMCORE_RES_STONE, 40));

    CHECK("a house stands on the grid",
        build_room(world, 1, SIMCORE_ROOM_HOUSE, 20, 20)
        && simcore_get_room_count(world, &count) == SIMCORE_OK && count == 1
        && simcore_get_room(world, 0, &room) == SIMCORE_OK
        && room.id == 1 && room.type == SIMCORE_ROOM_HOUSE
        && room.col == 20 && room.row == 20 && room.width == 3 && room.height == 3);

    CHECK("the house was paid from the store",
        lot(world, 1, SIMCORE_RES_BRANCH) == 36 && lot(world, 1, SIMCORE_RES_STONE) == 37);

    CHECK("a built field is occupied",
        simcore_room_occupied(world, 20, 20) == SIMCORE_OK
        && simcore_room_occupied(world, 22, 22) == SIMCORE_OK
        && simcore_room_occupied(world, 23, 20) == SIMCORE_ERR_ROOM_BLOCKED);

    uint8_t before[32];
    uint8_t after[32];
    simcore_get_hash(world, before);
    CHECK("a second room on the same field is refused",
        build_status(world, 2, SIMCORE_ROOM_STORAGE, 21, 21) == SIMCORE_ERR_ROOM_BLOCKED
        && build_status(world, 2, SIMCORE_ROOM_ROAD, 22, 22) == SIMCORE_ERR_ROOM_BLOCKED
        && build_status(world, 2, SIMCORE_ROOM_ROAD, 20, 20) == SIMCORE_ERR_ROOM_BLOCKED
        && simcore_get_room_count(world, &count) == SIMCORE_OK && count == 1);
    simcore_get_hash(world, after);
    CHECK("a refused room changes nothing",
        memcmp(before, after, sizeof(before)) == 0
        && lot(world, 1, SIMCORE_RES_BRANCH) == 36);

    CHECK("a room may touch the built one without overlapping",
        build_room(world, 2, SIMCORE_ROOM_ROAD, 23, 20)
        && build_room(world, 3, SIMCORE_ROOM_WORKSHOP, 20, 23)
        && simcore_get_room_count(world, &count) == SIMCORE_OK && count == 3);

    CHECK("the grid ends at the region border",
        build_status(world, 4, SIMCORE_ROOM_HOUSE, SIMCORE_REGION_FIELD_COLS - 1, 10)
            == SIMCORE_ERR_ROOM_BLOCKED
        && build_status(world, 4, SIMCORE_ROOM_HOUSE, -1, 10) == SIMCORE_ERR_INVALID_ARG
        && build_status(world, 4, SIMCORE_ROOM_FIELD, 10, SIMCORE_REGION_FIELD_ROWS - 1)
            == SIMCORE_ERR_ROOM_BLOCKED);

    CHECK("a room id is not reused",
        build_status(world, 2, SIMCORE_ROOM_ROAD, 30, 30) == SIMCORE_ERR_ROOM_EXISTS);

    CHECK("an unknown room type is refused",
        build_status(world, 9, SIMCORE_ROOM_TYPE_COUNT, 40, 40) == SIMCORE_ERR_INVALID_ARG
        && build_status(world, 0, SIMCORE_ROOM_HOUSE, 40, 40) == SIMCORE_ERR_INVALID_ARG);

    /* Persistenz: Räume und Belegung überleben Save und Load. */
    size_t size = 0;
    int restored = 0;
    if (simcore_save_size(world, &size) == SIMCORE_OK) {
        uint8_t *buffer = (uint8_t *)malloc(size);
        if (buffer) {
            simcore_world_t *copy = new_world(1);
            if (copy && simcore_save(world, buffer, size) == SIMCORE_OK
                && simcore_load(copy, buffer, size) == SIMCORE_OK) {
                restored = rooms_equal(world, copy) && hashes_equal(world, copy)
                    && simcore_room_occupied(copy, 20, 20) == SIMCORE_OK
                    && simcore_room_occupied(copy, 22, 22) == SIMCORE_OK
                    && simcore_room_occupied(copy, 23, 23) == SIMCORE_OK
                    && simcore_room_occupied(copy, 30, 30) == SIMCORE_ERR_ROOM_BLOCKED;
            }
            simcore_destroy(copy);
            free(buffer);
        }
    }
    CHECK("rooms survive save and load", restored);

    /* Zu wenig Vorrat: der Bau wird abgelehnt und ändert nichts. */
    simcore_world_t *poor = new_world(20261128);
    CHECK("a poor settlement is founded",
        poor && add_site(poor, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(poor, 1, SIMCORE_RES_BRANCH, 3) && add_lot(poor, 1, SIMCORE_RES_STONE, 3));
    CHECK("building without material is refused",
        build_status(poor, 1, SIMCORE_ROOM_WORKSHOP, 10, 10) == SIMCORE_ERR_INSUFFICIENT_RESOURCE
        && simcore_get_room_count(poor, &count) == SIMCORE_OK && count == 0
        && lot(poor, 1, SIMCORE_RES_BRANCH) == 3
        && simcore_room_occupied(poor, 10, 10) == SIMCORE_ERR_ROOM_BLOCKED);

    simcore_world_t *bare = new_world(20261128);
    CHECK("without a store nothing can be built",
        bare && build_status(bare, 1, SIMCORE_ROOM_HOUSE, 12, 12) == SIMCORE_ERR_SITE_NOT_FOUND
        && simcore_get_room_count(bare, &count) == SIMCORE_OK && count == 0);

    /* Trockenlauf: dieselbe Regel, ohne den Zustand anzufassen. */
    simcore_world_t *planner = new_world(20261128);
    int32_t branch = 0;
    int32_t stone = 0;
    simcore_room_type_view_t type_view = {0};
    CHECK("a planning settlement is founded",
        planner && add_site(planner, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(planner, 1, SIMCORE_RES_BRANCH, 9) && add_lot(planner, 1, SIMCORE_RES_STONE, 9));
    CHECK("room types carry their own size and price",
        simcore_get_room_type(SIMCORE_ROOM_WORKSHOP, &type_view) == SIMCORE_OK
        && type_view.width == 4 && type_view.height == 3
        && type_view.cost_branch == 5 && type_view.cost_stone == 4
        && simcore_get_room_type(SIMCORE_ROOM_TYPE_COUNT, &type_view) == SIMCORE_ERR_INVALID_ARG);
    CHECK("a dry run names the price of a valid cell",
        simcore_plan_room(planner, SIMCORE_ROOM_HOUSE, 20, 20, &branch, &stone) == SIMCORE_OK
        && branch == 4 && stone == 3);
    CHECK("a dry run changes neither rooms nor material",
        build_status(planner, 1, SIMCORE_ROOM_HOUSE, 20, 20) == SIMCORE_OK
        && lot(planner, 1, SIMCORE_RES_BRANCH) == 5
        && lot(planner, 1, SIMCORE_RES_STONE) == 6);
    CHECK("the dry run sees the room that was just built",
        simcore_plan_room(planner, SIMCORE_ROOM_HOUSE, 21, 21, NULL, NULL)
        == SIMCORE_ERR_ROOM_BLOCKED
        && simcore_plan_room(planner, SIMCORE_ROOM_HOUSE, 40, 40, NULL, NULL) == SIMCORE_OK);
    CHECK("a dry run past the border or with an unknown type is refused",
        simcore_plan_room(planner, SIMCORE_ROOM_WORKSHOP, SIMCORE_REGION_FIELD_COLS - 2, 10, NULL, NULL)
        == SIMCORE_ERR_ROOM_BLOCKED
        && simcore_plan_room(planner, 99, 40, 40, NULL, NULL) == SIMCORE_ERR_INVALID_ARG);
    /* Nach dem zweiten Haus ist das Holz weg: der Trockenlauf sagt es vorher. */
    CHECK("a dry run after spending names the missing material",
        build_status(planner, 2, SIMCORE_ROOM_HOUSE, 40, 40) == SIMCORE_OK
        && simcore_plan_room(planner, SIMCORE_ROOM_WORKSHOP, 50, 50, NULL, NULL)
        == SIMCORE_ERR_INSUFFICIENT_RESOURCE);
    CHECK("without a store the dry run says so",
        bare && simcore_plan_room(bare, SIMCORE_ROOM_HOUSE, 12, 12, NULL, NULL)
        == SIMCORE_ERR_SITE_NOT_FOUND);

    simcore_destroy(world);
    simcore_destroy(poor);
    simcore_destroy(bare);
    simcore_destroy(planner);
}
