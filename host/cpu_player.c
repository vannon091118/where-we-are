/* CPU-Spieler: rekrutiert, verteilt Arbeit, baut, beansprucht Land und
   schreibt die Langzeit-Welt fort. Jede Aktion ist ein Kern-Command. */
#include "cpu_player.h"
#include "generated_content.h"

#include <stdbool.h>
#include <stdint.h>

/* Obergrenze der Welt; die CPU rekrutiert nur, solange die Nahrung reicht. */
#define HOST_CPU_POP_CAP 30

static int cpu_claim_timer = 0;
static int cpu_year_timer = 0;
static int cpu_build_timer = 0;

void host_playthrough_cpu_reset(void) {
    cpu_claim_timer = 0;
    cpu_year_timer = 0;
    cpu_build_timer = 0;
}

void host_playthrough_cpu_step(simcore_world_t *world) {
    if (!world) return;
    uint32_t citizens = 0;
    if (simcore_get_citizen_count(world, &citizens) != SIMCORE_OK) return;
    simcore_provisions_view_t provisions = { 0 };
    simcore_get_provisions(world, &provisions);
    uint32_t possible = 0;
    int64_t ration = 0;
    int64_t food = 0;
    if (citizens < HOST_CPU_POP_CAP
        && simcore_plan_recruit(world, &possible, &ration) == SIMCORE_OK
        && possible > 0
        && simcore_get_resource(world, HOST_FOOD_RESOURCE, &food) == SIMCORE_OK
        && food > ration * ((int64_t)citizens + 1) * 5) {
        uint32_t arrived = 0;
        simcore_recruit(world, 1, &arrived);
    }
    static const int32_t work_types[] = {
        SIMCORE_SITE_BUSH, SIMCORE_SITE_TREE, SIMCORE_SITE_STONE_SCATTER,
        SIMCORE_SITE_ORE_NODE, SIMCORE_SITE_COAL_NODE
    };
    static const uint32_t share[] = { 50, 25, 15, 5, 5 };
    uint32_t have[5] = { 0 };
    for (uint32_t i = 0; i < citizens; ++i) {
        simcore_citizen_view_t citizen = { 0 };
        if (simcore_get_citizen(world, i, &citizen) != SIMCORE_OK) continue;
        if (citizen.workplace == 0) continue;
        for (size_t s = 0; s < HOST_SITE_COUNT; ++s) {
            if (HOST_SITES[s].id != citizen.workplace) continue;
            for (size_t t = 0; t < 5; ++t) {
                if (HOST_SITES[s].type == work_types[t]) ++have[t];
            }
        }
    }
    for (uint32_t i = 0; i < citizens; ++i) {
        simcore_citizen_view_t citizen = { 0 };
        if (simcore_get_citizen(world, i, &citizen) != SIMCORE_OK) continue;
        if (citizen.workplace != 0) continue;
        int32_t pick = 0;
        uint32_t best = 0;
        for (size_t t = 0; t < 5; ++t) {
            uint32_t target = (citizens * share[t] + 99) / 100;
            if (target == 0) target = 1;
            if (have[t] >= target) continue;
            if (target - have[t] > best) {
                best = target - have[t];
                pick = (int32_t)t;
            }
        }
        bool assigned = false;
        for (size_t s = 0; s < HOST_SITE_COUNT && !assigned; ++s) {
            if ((int32_t)HOST_SITES[s].type != work_types[pick]) continue;
            simcore_command_t_payload cmd = {
                SIMCORE_CMD_ASSIGN_WORK, citizen.id, HOST_SITES[s].id, 0, 0
            };
            if (simcore_dispatch(world, &cmd) == SIMCORE_OK) {
                ++have[pick];
                assigned = true;
            }
        }
    }
    if (provisions.level >= 1) {
        int moved = 0;
        for (uint32_t i = 0; i < citizens && moved < 4; ++i) {
            simcore_citizen_view_t citizen = { 0 };
            if (simcore_get_citizen(world, i, &citizen) != SIMCORE_OK) continue;
            if (citizen.workplace == 0) continue;
            int32_t type = -1;
            for (size_t s = 0; s < HOST_SITE_COUNT; ++s) {
                if (HOST_SITES[s].id == citizen.workplace)
                    type = HOST_SITES[s].type;
            }
            if (type == SIMCORE_SITE_BUSH || type < 0) continue;
            uint32_t bush = 0;
            for (size_t s = 0; s < HOST_SITE_COUNT; ++s) {
                if (HOST_SITES[s].type == SIMCORE_SITE_BUSH) {
                    bush = HOST_SITES[s].id;
                    break;
                }
            }
            if (bush == 0) break;
            simcore_command_t_payload cmd = {
                SIMCORE_CMD_ASSIGN_WORK, citizen.id, bush, 0, 0
            };
            if (simcore_dispatch(world, &cmd) == SIMCORE_OK) ++moved;
        }
    }
    if (++cpu_claim_timer >= 60) {
        cpu_claim_timer = 0;
        uint32_t regions = 0;
        simcore_get_region_count(world, &regions);
        for (uint32_t r = 0; r < regions; ++r) {
            simcore_region_view_t region = { 0 };
            if (simcore_get_region(world, r, &region) != SIMCORE_OK) continue;
            if (region.faction != SIMCORE_FACTION_NEUTRAL
                || !region.neighbour_of_player) continue;
            if (simcore_claim_region(world, region.id) == SIMCORE_OK) break;
        }
    }
    if (++cpu_build_timer >= 120) {
        cpu_build_timer = 0;
        uint32_t rooms = 0, next_room = 1;
        simcore_get_room_count(world, &rooms);
        for (uint32_t i = 0; i < rooms; ++i) {
            simcore_room_view_t room = { 0 };
            if (simcore_get_room(world, i, &room) == SIMCORE_OK
                && room.id >= next_room) next_room = room.id + 1;
        }
        for (int dy = -8; dy <= 8; ++dy) {
            bool built = false;
            for (int dx = -8; dx <= 8 && !built; ++dx) {
                int col = SIMCORE_FIELD_SETTLEMENT_X + dx;
                int row = SIMCORE_FIELD_SETTLEMENT_Y + dy;
                if (simcore_plan_room(world, SIMCORE_ROOM_HOUSE, col, row,
                                      NULL, NULL) != SIMCORE_OK) continue;
                simcore_command_t_payload cmd = {
                    SIMCORE_CMD_BUILD_ROOM, next_room, SIMCORE_ROOM_HOUSE,
                    col, row
                };
                built = simcore_dispatch(world, &cmd) == SIMCORE_OK;
            }
            if (built) break;
        }
    }
    if (++cpu_year_timer >= 360) {
        cpu_year_timer = 0;
        int64_t day = 0;
        simcore_longterm_view_t view = { 0 };
        if (simcore_get_day(world, &day) == SIMCORE_OK) {
            simcore_longterm_run(world, (int32_t)(day / 360), 1,
                                 SIMCORE_LONGTERM_ALL, &view);
        }
    }
}
