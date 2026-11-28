#include "simcore.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Zeilenprotokoll für die Abnahme im Browser.
   Ein Kommando pro Zeile, eine JSON-Antwort pro Zeile. Kein Zustand außer
   dem einen Weltobjekt und der Liste der angelegten Sites. */

#define MAX_TRACKED_SITES 32

static uint32_t tracked_ids[MAX_TRACKED_SITES];
static int tracked_count = 0;

static void emit_status(simcore_result_t result) {
    printf("{\"status\":%d}\n", (int)result);
}

static void emit_hash(simcore_world_t *world) {
    uint8_t hash[32];
    if (simcore_get_hash(world, hash) != SIMCORE_OK) {
        printf("{\"error\":\"hash\"}\n");
        return;
    }
    char hex[65];
    for (int i = 0; i < 32; ++i) {
        snprintf(hex + (i * 2), 3, "%02x", (unsigned)hash[i]);
    }
    printf("{\"hash\":\"%s\"}\n", hex);
}

static void emit_state(simcore_world_t *world) {
    int64_t tick = 0;
    int64_t day = 0;
    if (simcore_get_tick(world, &tick) != SIMCORE_OK
        || simcore_get_day(world, &day) != SIMCORE_OK) {
        printf("{\"error\":\"tick\"}\n");
        return;
    }
    uint32_t hunger = 0;
    simcore_get_hunger_events(world, &hunger);
    uint32_t selected = 0;
    simcore_get_selected_citizen(world, &selected);
    int64_t totals[SIMCORE_RES_COUNT];
    memset(totals, 0, sizeof(totals));
    printf("{\"tick\":%" PRId64 ",\"day\":%" PRId64 ",\"hunger\":%" PRIu32 ",\"selected\":%" PRIu32 ",\"sites\":[",
           tick, day, hunger, selected);
    for (int i = 0; i < tracked_count; ++i) {
        uint32_t type_id = 0;
        int32_t x = 0;
        int32_t y = 0;
        if (simcore_get_site_info(world, tracked_ids[i], &type_id, &x, &y) != SIMCORE_OK) {
            continue;
        }
        if (i > 0) {
            printf(",");
        }
        printf("{\"id\":%" PRIu32 ",\"type\":%" PRIu32 ",\"x\":%" PRId32 ",\"y\":%" PRId32 ",\"lots\":[",
               tracked_ids[i], type_id, x, y);
        for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
            int64_t amount = 0;
            simcore_get_site_resource(world, tracked_ids[i], (simcore_resource_t)resource, &amount);
            totals[resource] += amount;
            printf("%s%" PRId64, resource ? "," : "", amount);
        }
        printf("]}");
    }
    printf("],\"totals\":[");
    for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
        printf("%s%" PRId64, resource ? "," : "", totals[resource]);
    }
    printf("],\"rooms\":[");
    uint32_t rooms = 0;
    simcore_get_room_count(world, &rooms);
    for (uint32_t i = 0; i < rooms; ++i) {
        simcore_room_view_t view = { 0 };
        if (simcore_get_room(world, i, &view) != SIMCORE_OK) {
            continue;
        }
        printf("%s{\"id\":%u,\"type\":%d,\"col\":%d,\"row\":%d,\"w\":%d,\"h\":%d}",
               i ? "," : "", view.id, view.type, view.col, view.row, view.width, view.height);
    }
    printf("],\"citizens\":[");
    uint32_t citizens = 0;
    simcore_get_citizen_count(world, &citizens);
    for (uint32_t i = 0; i < citizens; ++i) {
        simcore_citizen_view_t view = { 0 };
        if (simcore_get_citizen(world, i, &view) != SIMCORE_OK) {
            continue;
        }
        printf("%s{\"id\":%" PRIu32 ",\"hunger\":%" PRId32 ",\"rest\":%" PRId32
               ",\"action\":%" PRId32 ",\"ticksLeft\":%" PRId32
               ",\"workplace\":%" PRIu32 ",\"cycles\":%" PRIu32 ",\"recipe\":%" PRIu32 "}",
               i ? "," : "", view.id, view.hunger, view.rest, view.action, view.ticks_left,
               view.workplace, view.work_cycles, view.work_recipe);
    }
    printf("],\"world\":{");

    uint32_t home = 0;
    uint32_t claims = 0;
    simcore_get_home_region(world, &home);
    simcore_get_claim_count(world, &claims);
    /* Heimat als Region-Kennung 1..12, nicht als Index. */
    printf("\"home\":%" PRIu32 ",\"claims\":%" PRIu32 ",\"regions\":[", home + 1u, claims);
    uint32_t regions = 0;
    simcore_get_region_count(world, &regions);
    for (uint32_t i = 0; i < regions; ++i) {
        simcore_region_view_t view = { 0 };
        if (simcore_get_region(world, i, &view) != SIMCORE_OK) {
            continue;
        }
        printf("%s{\"id\":%" PRIu32 ",\"col\":%" PRId32 ",\"row\":%" PRId32
               ",\"climate\":%" PRId32 ",\"terrain\":%" PRId32
               ",\"wood\":%" PRId32 ",\"stone\":%" PRId32 ",\"ore\":%" PRId32
               ",\"food\":%" PRId32 ",\"population\":%" PRIu32
               ",\"garrison\":%" PRIu32 ",\"faction\":%" PRId32
               ",\"claimCost\":%" PRId32 ",\"neighbour\":%" PRId32
               ",\"sites\":%" PRId32 "}",
               i ? "," : "", view.id, view.col, view.row, view.climate, view.terrain,
               view.wood, view.stone, view.ore, view.food, view.population,
               view.garrison, view.faction, view.claim_cost, view.neighbour_of_player,
               view.sites);
    }
    printf("],\"caravans\":[");
    uint32_t caravans = 0;
    simcore_get_caravan_count(world, &caravans);
    for (uint32_t i = 0; i < caravans; ++i) {
        simcore_caravan_view_t view = { 0 };
        if (simcore_get_caravan(world, i, &view) != SIMCORE_OK) {
            continue;
        }
        printf("%s{\"id\":%" PRIu32 ",\"from\":%" PRId32 ",\"to\":%" PRId32
               ",\"progress\":%" PRId32 "}",
               i ? "," : "", view.id, view.from, view.to, view.progress);
    }
    printf("],\"events\":[");
    uint32_t events = 0;
    simcore_get_event_count(world, &events);
    for (uint32_t i = 0; i < events; ++i) {
        simcore_event_view_t view = { 0 };
        if (simcore_get_event(world, i, &view) != SIMCORE_OK) {
            continue;
        }
        printf("%s{\"tick\":%" PRId64 ",\"kind\":%" PRId32 ",\"region\":%" PRId32 "}",
               i ? "," : "", view.tick, view.kind, view.region);
    }
    /* Vorgeschichte: dieselbe Liste bei gleichem Seed, vor und nach dem Laden. */
    int32_t year = 0;
    simcore_get_history_year(world, &year);
    printf("],\"year\":%" PRId32 ",\"history\":[", year);
    uint32_t history = 0;
    simcore_get_history_count(world, &history);
    for (uint32_t i = 0; i < history; ++i) {
        simcore_history_view_t view = { 0 };
        if (simcore_get_history(world, i, &view) != SIMCORE_OK) {
            continue;
        }
        printf("%s{\"year\":%" PRId32 ",\"kind\":%" PRId32 ",\"region\":%" PRId32
               ",\"faction\":%" PRId32 "}",
               i ? "," : "", view.year, view.kind, view.region, view.faction);
    }
    printf("]}}\n");
}

static void emit_savecheck(simcore_world_t *world) {
    size_t size = 0;
    if (simcore_save_size(world, &size) != SIMCORE_OK) {
        printf("{\"error\":\"size\"}\n");
        return;
    }
    uint8_t *buffer = (uint8_t *)malloc(size);
    if (!buffer) {
        printf("{\"error\":\"memory\"}\n");
        return;
    }
    int equal = 0;
    if (simcore_save(world, buffer, size) == SIMCORE_OK) {
        simcore_world_t *copy = NULL;
        simcore_config_t config = { 0u, 10, 144, 42000, SIMCORE_RES_BERRY, 875, 1000, 400, 700, 300 };
        if (simcore_create(&copy) == SIMCORE_OK) {
            if (simcore_init(copy, &config) == SIMCORE_OK
                && simcore_load(copy, buffer, size) == SIMCORE_OK) {
                uint8_t left[32];
                uint8_t right[32];
                if (simcore_get_hash(world, left) == SIMCORE_OK
                    && simcore_get_hash(copy, right) == SIMCORE_OK
                    && memcmp(left, right, sizeof(left)) == 0) {
                    equal = 1;
                }
            }
            simcore_destroy(copy);
        }
    }
    free(buffer);
    printf("{\"size\":%zu,\"equal\":%d}\n", size, equal);
}

int main(void) {
    char line[256];
    simcore_world_t *world = NULL;

    while (fgets(line, sizeof(line), stdin)) {
        char name[24] = {0};
        if (sscanf(line, "%23s", name) != 1) {
            continue;
        }

        if (strcmp(name, "init") == 0) {
            long long seed = 0;
            long long tick_length = 10;
            long long ticks_per_day = 144;
            long long food_per_day = 42000;
            long long food_resource = SIMCORE_RES_BERRY;
            long long ration = 875;
            long long hunger_per_day = 1000;
            long long rest_per_day = 400;
            long long eat_threshold = 700;
            long long rest_threshold = 300;
            sscanf(line, "%23s %lld %lld %lld %lld %lld %lld %lld %lld %lld %lld", name, &seed,
                   &tick_length, &ticks_per_day, &food_per_day, &food_resource, &ration,
                   &hunger_per_day, &rest_per_day, &eat_threshold, &rest_threshold);
            if (world) {
                simcore_destroy(world);
                world = NULL;
            }
            tracked_count = 0;
            if (simcore_create(&world) != SIMCORE_OK) {
                printf("{\"status\":-2}\n");
                fflush(stdout);
                continue;
            }
            simcore_config_t config = {
                (uint64_t)seed, (int32_t)tick_length, (int32_t)ticks_per_day,
                (int64_t)food_per_day, (int32_t)food_resource,
                (int64_t)ration, (int32_t)hunger_per_day, (int32_t)rest_per_day,
                (int32_t)eat_threshold, (int32_t)rest_threshold
            };
            emit_status(simcore_init(world, &config));
        } else if (!world) {
            printf("{\"status\":-3}\n");
        } else if (strcmp(name, "create") == 0) {
            long long id = 0, type_id = 0, x = 0, y = 0;
            sscanf(line, "%23s %lld %lld %lld %lld", name, &id, &type_id, &x, &y);
            simcore_command_t_payload command = {
                SIMCORE_CMD_CREATE_SITE, id, type_id, x, y
            };
            simcore_result_t result = simcore_dispatch(world, &command);
            if (result == SIMCORE_OK && tracked_count < MAX_TRACKED_SITES) {
                tracked_ids[tracked_count++] = (uint32_t)id;
            }
            emit_status(result);
        } else if (strcmp(name, "add") == 0) {
            long long site = 0, resource = 0, amount = 0;
            sscanf(line, "%23s %lld %lld %lld", name, &site, &resource, &amount);
            simcore_command_t_payload command = {
                SIMCORE_CMD_ADD_LOT, site, resource, amount, 0
            };
            emit_status(simcore_dispatch(world, &command));
        } else if (strcmp(name, "consume") == 0) {
            long long site = 0, resource = 0, amount = 0;
            sscanf(line, "%23s %lld %lld %lld", name, &site, &resource, &amount);
            simcore_command_t_payload command = {
                SIMCORE_CMD_CONSUME_LOT, site, resource, amount, 0
            };
            emit_status(simcore_dispatch(world, &command));
        } else if (strcmp(name, "transfer") == 0) {
            long long from = 0, to = 0, resource = 0, amount = 0;
            sscanf(line, "%23s %lld %lld %lld %lld", name, &from, &to, &resource, &amount);
            simcore_command_t_payload command = {
                SIMCORE_CMD_TRANSFER_LOT, from, to, resource, amount
            };
            emit_status(simcore_dispatch(world, &command));
        } else if (strcmp(name, "citizen") == 0) {
            long long id = 0, hunger = 0, rest = 1000;
            sscanf(line, "%23s %lld %lld %lld", name, &id, &hunger, &rest);
            simcore_command_t_payload command = {
                SIMCORE_CMD_CREATE_CITIZEN, id, hunger, rest, 0
            };
            emit_status(simcore_dispatch(world, &command));
        } else if (strcmp(name, "yield") == 0) {
            long long site = 0, resource = 0, amount = 0, cap = 0;
            sscanf(line, "%23s %lld %lld %lld %lld", name, &site, &resource, &amount, &cap);
            simcore_command_t_payload command = {
                SIMCORE_CMD_SET_SITE_YIELD, site, resource, amount, cap
            };
            emit_status(simcore_dispatch(world, &command));
        } else if (strcmp(name, "tick") == 0) {
            long long count = 1;
            sscanf(line, "%23s %lld", name, &count);
            emit_status(simcore_tick(world, (int32_t)count));
        } else if (strcmp(name, "work") == 0) {
            long long person = 0, site = 0;
            sscanf(line, "%23s %lld %lld", name, &person, &site);
            simcore_command_t_payload command = {
                SIMCORE_CMD_ASSIGN_WORK, person, site, 0, 0
            };
            emit_status(simcore_dispatch(world, &command));
        } else if (strcmp(name, "recipe") == 0) {
            /* recipe <Id> <Stättentyp> <Werkzeug> <Material> <Menge> <Ergebnis> <Ertrag> */
            long long id = 0, site_type = 0, tool = -1, input = -1, input_amount = 0;
            long long output = 0, output_amount = 0;
            sscanf(line, "%23s %lld %lld %lld %lld %lld %lld %lld",
                   name, &id, &site_type, &tool, &input, &input_amount, &output, &output_amount);
            simcore_recipe_t recipe = {
                (uint32_t)id, (int32_t)site_type, (int32_t)tool, (int32_t)input,
                input_amount, (int32_t)output, output_amount
            };
            emit_status(simcore_define_recipe(world, &recipe));
        } else if (strcmp(name, "craft") == 0) {
            long long person = 0, recipe = 0;
            sscanf(line, "%23s %lld %lld", name, &person, &recipe);
            simcore_command_t_payload command = {
                SIMCORE_CMD_ASSIGN_RECIPE, person, recipe, 0, 0
            };
            emit_status(simcore_dispatch(world, &command));
        } else if (strcmp(name, "select") == 0) {
            long long person = 0;
            sscanf(line, "%23s %lld", name, &person);
            simcore_command_t_payload command = {
                SIMCORE_CMD_SELECT, person, 0, 0, 0
            };
            emit_status(simcore_dispatch(world, &command));
        } else if (strcmp(name, "claim") == 0) {
            long long region = 0;
            sscanf(line, "%23s %lld", name, &region);
            simcore_command_t_payload command = {
                SIMCORE_CMD_CLAIM_REGION, region, 0, 0, 0
            };
            emit_status(simcore_dispatch(world, &command));
        } else if (strcmp(name, "build") == 0) {
            long long room = 0, type = 0, col = 0, row = 0;
            sscanf(line, "%23s %lld %lld %lld %lld", name, &room, &type, &col, &row);
            simcore_command_t_payload command = {
                SIMCORE_CMD_BUILD_ROOM, room, type, col, row
            };
            emit_status(simcore_dispatch(world, &command));
        } else if (strcmp(name, "hash") == 0) {
            emit_hash(world);
        } else if (strcmp(name, "state") == 0) {
            emit_state(world);
        } else if (strcmp(name, "savecheck") == 0) {
            emit_savecheck(world);
        } else if (strcmp(name, "quit") == 0) {
            break;
        } else {
            printf("{\"status\":-1}\n");
        }
        fflush(stdout);
    }

    if (world) {
        simcore_destroy(world);
    }
    return 0;
}
