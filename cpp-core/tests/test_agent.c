/* M6.2: Agentenpositionen sind eine Kern-Query. Der Test prüft 20 Personen,
   feste Hauszellen, Route, Fortschritt und dass die Query den Hash nicht ändert. */
#include "test_harness.h"

#define AGENT_COUNT 20

static int agent_hash(simcore_world_t *world, uint8_t out[32]) {
    return simcore_get_hash(world, out) == SIMCORE_OK;
}

void run_agent_tests(void) {
    simcore_world_t *world = new_world(602);
    int built = world != NULL;
    for (int id = 1; id <= AGENT_COUNT && built; ++id) {
        built = add_citizen(world, id, 950, 900);
    }
    CHECK("twenty agents are created", built);

    simcore_agent_view_t first[AGENT_COUNT];
    uint8_t before[32];
    uint8_t after[32];
    int hashed = built && agent_hash(world, before);
    int queried = hashed;
    for (int i = 0; i < AGENT_COUNT && queried; ++i) {
        queried = simcore_get_agent(world, (uint32_t)i, &first[i]) == SIMCORE_OK;
    }
    CHECK("every agent has a kernel position", queried);
    CHECK("agent queries leave the hash untouched",
          queried && agent_hash(world, after)
          && memcmp(before, after, sizeof(before)) == 0);

    int distinct = queried;
    for (int i = 0; i < AGENT_COUNT && distinct; ++i) {
        for (int j = i + 1; j < AGENT_COUNT; ++j) {
            if (first[i].col == first[j].col && first[i].row == first[j].row) {
                distinct = 0;
                break;
            }
        }
    }
    CHECK("the twenty home cells are distinct", distinct);

    simcore_world_t *housed = new_world(20261128);
    int housed_ready = housed
        && add_site(housed, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(housed, 1, SIMCORE_RES_BRANCH, 40)
        && add_lot(housed, 1, SIMCORE_RES_STONE, 40);
    simcore_command_t_payload house = {
        SIMCORE_CMD_BUILD_ROOM, 1, SIMCORE_ROOM_HOUSE, 64, 40
    };
    int house_built = housed_ready
        && simcore_dispatch(housed, &house) == SIMCORE_OK;
    simcore_agent_view_t resident = { 0 };
    int resident_ok = house_built && add_citizen(housed, 1, 950, 900)
        && simcore_get_agent(housed, 0, &resident) == SIMCORE_OK
        && resident.col == 65 && resident.row == 41;
    int32_t cols[4] = { 0 };
    int32_t rows[4] = { 0 };
    uint32_t steps = 0;
    CHECK("a housed idle agent stays inside and reaches the door",
          resident_ok
          && simcore_walk_route(housed, resident.col, resident.row,
                                65, 42, cols, rows, 4, &steps) == SIMCORE_OK
          && steps >= 2);
    if (housed) simcore_destroy(housed);

    simcore_agent_view_t again = { 0 };
    CHECK("agent position is deterministic",
          queried && simcore_get_agent(world, 0, &again) == SIMCORE_OK
          && again.col == first[0].col && again.row == first[0].row
          && again.dir == first[0].dir);

    simcore_world_t *moving = new_world(603);
    int prepared = moving
        && add_site(moving, 1, SIMCORE_SITE_STORE_TENT, 0, 0)
        && add_lot(moving, 1, SIMCORE_RES_BERRY, 42000)
        && add_citizen(moving, 1, 950, 900);
    CHECK("a hungry agent has a store", prepared);

    simcore_agent_view_t pose = { 0 };
    int walking = prepared
        && tick_to(moving, 1)
        && simcore_get_agent(moving, 0, &pose) == SIMCORE_OK
        && pose.action == SIMCORE_CITIZEN_TO_FOOD
        && pose.moving == 1;
    CHECK("a hungry agent starts walking", walking);
    int32_t first_progress = pose.progress_milli;
    int advanced = walking && tick_to(moving, 1)
        && simcore_get_agent(moving, 0, &pose) == SIMCORE_OK
        && pose.progress_milli > first_progress;
    CHECK("the kernel advances the route progress", advanced);
    CHECK("the walking agent follows an adjacent route edge",
          advanced && pose.col >= 0 && pose.row >= 0
          && pose.col < SIMCORE_REGION_FIELD_COLS
          && pose.row < SIMCORE_REGION_FIELD_ROWS
          && abs(pose.next_col - pose.col) + abs(pose.next_row - pose.row) == 1);

    if (moving) simcore_destroy(moving);
    if (world) simcore_destroy(world);
}
