#include "simcore.h"
#include "state_json.h"
#include "longterm_json.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Zeilenprotokoll für die Abnahme im Browser.
   Ein Kommando pro Zeile, eine JSON-Antwort pro Zeile. Kein Zustand außer
   dem einen Weltobjekt und der Liste der angelegten Sites. */

#define MAX_TRACKED_SITES 32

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
            state_reset_tracking();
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
            if (result == SIMCORE_OK) {
                state_track_site((uint32_t)id);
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
            /* recipe <Id> <Stättentyp> <Werkzeug> <Material> <Menge> <Ergebnis>
               <Ertrag> <Domäne> <Erkenntnis> — die Erkenntnis 0 heißt ohne. */
            long long id = 0, site_type = 0, tool = -1, input = -1, input_amount = 0;
            long long output = 0, output_amount = 0, domain = 0, requires = 0;
            sscanf(line, "%23s %lld %lld %lld %lld %lld %lld %lld %lld %lld",
                   name, &id, &site_type, &tool, &input, &input_amount, &output,
                   &output_amount, &domain, &requires);
            simcore_recipe_t recipe = {
                (uint32_t)id, (int32_t)site_type, (int32_t)tool, (int32_t)input,
                input_amount, (int32_t)output, output_amount, (int32_t)domain,
                (uint32_t)requires
            };
            emit_status(simcore_define_recipe(world, &recipe));
        } else if (strcmp(name, "recipe_input") == 0) {
            /* recipe_input <Rezept> <Rohstoff> <Menge> — Zusatzmaterial, das
               der Kern zusammen mit dem Hauptmaterial prüft und bucht. */
            long long recipe = 0, resource = -1, amount = 0;
            sscanf(line, "%23s %lld %lld %lld", name, &recipe, &resource, &amount);
            emit_status(simcore_add_recipe_input(world, (uint32_t)recipe,
                                                 (int32_t)resource, amount));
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
        } else if (handle_site_command(world, name, line)) {
        } else if (strcmp(name, "fire") == 0) {
            long long from = 0, target = 0, speed = 0;
            sscanf(line, "%23s %lld %lld %lld", name, &from, &target, &speed);
            simcore_command_t_payload command = {
                SIMCORE_CMD_FIRE, from, target, speed, 0
            };
            emit_status(simcore_dispatch(world, &command));
        } else if (strcmp(name, "watch") == 0) {
            long long archers = 0;
            sscanf(line, "%23s %lld", name, &archers);
            simcore_result_t status = simcore_set_watch(world, (uint32_t)((archers > 0) ? archers : 0));
            emit_status(status);
        } else if (strcmp(name, "peace") == 0 || strcmp(name, "anschluss") == 0) {
            emit_status(simcore_make_peace(world));
        } else if (strcmp(name, "threat") == 0) {
            simcore_threat_view_t view = { 0 };
            simcore_result_t status = simcore_get_threat(world, &view);
            printf("{\"status\":%d,\"active\":%d,\"state\":%d,\"wave\":%d,"
                   "\"region\":%d,\"from\":%d,\"target\":%d,\"distance\":%d,"
                   "\"travelled\":%d,\"arrivesDay\":%d,\"strength\":%d,"
                   "\"archers\":%d,\"losses\":%d,\"price\":%d,\"paid\":%d,"
                   "\"periodDays\":%d}\n",
                   (int)status, view.active, view.state, view.wave, view.region,
                   view.from, view.target, view.distance, view.travelled,
                   view.arrives_day, view.strength, view.archers, view.losses,
                   view.price, view.paid, view.period_days);
        } else if (strcmp(name, "migrate") == 0) {
            long long want = 0;
            sscanf(line, "%23s %lld", name, &want);
            uint32_t arrived = 0;
            simcore_result_t status = simcore_recruit(
                world, (uint32_t)((want > 0) ? want : 0), &arrived);
            printf("{\"status\":%d,\"arrived\":%u}\n", (int)status, arrived);
        } else if (strcmp(name, "migration") == 0) {
            uint32_t possible = 0;
            int64_t ration = 0;
            simcore_result_t status = simcore_plan_recruit(world, &possible, &ration);
            printf("{\"status\":%d,\"possible\":%u,\"ration\":%" PRId64 "}\n",
                   (int)status, possible, ration);
        } else if (strcmp(name, "pressure") == 0) {
            simcore_pressure_view_t view = { 0 };
            simcore_status_view_t status = { 0 };
            simcore_result_t ready = simcore_get_pressure(world, &view);
            simcore_get_status(world, &status);
            printf("{\"status\":%d,\"expansion\":%d,\"stagnation\":%d,\"claims\":%d,"
                   "\"open\":%d,\"threat\":%d,\"defense\":%d,\"idle\":%d,"
                   "\"supply\":%" PRId64 ",\"conquered\":%d,\"faction\":%d,"
                   "\"gameOver\":%d}\n",
                   (int)ready, view.expansion_level, view.stagnation_level, view.claims,
                   view.open_neighbours, view.threat, view.defense, view.idle_days,
                   view.supply_milli, status.status, status.faction, status.game_over);
        } else if (strcmp(name, "discovery") == 0) {
            /* discovery <Id> <Domäne> <Schwelle> <Halbwert> <Bedarf> <Material> <Menge> */
            long long id = 0, domain = 0, threshold = 0, half = 0;
            long long requires = 0, input = -1, amount = 0;
            sscanf(line, "%23s %lld %lld %lld %lld %lld %lld %lld",
                   name, &id, &domain, &threshold, &half, &requires, &input, &amount);
            simcore_discovery_t discovery = {
                (uint32_t)id, (int32_t)domain, threshold, half, (uint32_t)requires,
                (int32_t)input, amount
            };
            emit_status(simcore_define_discovery(world, &discovery));
        } else if (strcmp(name, "knowledge") == 0) {
            emit_knowledge(world);
        } else if (strcmp(name, "rooms") == 0) {
            emit_rooms();
        } else if (strcmp(name, "plan") == 0) {
            long long type = 0, col = 0, row = 0;
            sscanf(line, "%23s %lld %lld %lld", name, &type, &col, &row);
            int32_t branch = 0;
            int32_t stone = 0;
            simcore_result_t status = simcore_plan_room(world, (int32_t)type,
                                                        (int32_t)col, (int32_t)row,
                                                        &branch, &stone);
            emit_plan((int32_t)type, (int32_t)col, (int32_t)row, (int32_t)status,
                      branch, stone);
        } else if (strcmp(name, "plans") == 0) {
            long long type = 0;
            sscanf(line, "%23s %lld", name, &type);
            emit_plans(world, (int32_t)type);
        } else if (strcmp(name, "hash") == 0) {
            emit_hash(world);
        } else if (strcmp(name, "state") == 0) {
            emit_state(world);
        } else if (strcmp(name, "longterm") == 0
                   || strcmp(name, "longterm_trace") == 0) {
            /* longterm <Startjahr> <Jahre> <Module> [Offset] [Anzahl]
               Die Spur wird nur auf Wunsch materialisiert; die Bilanz trägt
               auch ohne Spur einen verketteten Prüfwert. */
            long long start = 0, years = 0, modules = 0;
            long long offset = 0, limit = 50;
            int trace = strcmp(name, "longterm_trace") == 0;
            int fields = trace
                ? sscanf(line, "%23s %lld %lld %lld %lld %lld", name, &start, &years,
                         &modules, &offset, &limit)
                : sscanf(line, "%23s %lld %lld %lld", name, &start, &years, &modules);
            if (fields < 4 || years < 0 || years > SIMCORE_LONGTERM_MAX_YEARS) {
                emit_status(SIMCORE_ERR_INVALID_ARG);
            } else {
                simcore_longterm_record_t *records = years > 0
                    ? calloc((size_t)years, sizeof(*records)) : NULL;
                if (years > 0 && !records) {
                    printf("{\"error\":\"memory\"}\n");
                } else {
                    simcore_longterm_view_t view = { 0 };
                    simcore_result_t status = trace
                        ? simcore_longterm_run_traced(world, (int32_t)start, (int32_t)years,
                                                      (uint32_t)modules, &view, records,
                                                      (uint32_t)years)
                        : simcore_longterm_run(world, (int32_t)start, (int32_t)years,
                                               (uint32_t)modules, &view);
                    if (status != SIMCORE_OK) {
                        emit_status(status);
                    } else if (!trace) {
                        emit_longterm_view(&view);
                    } else {
                        if (offset < 0) offset = 0;
                        if (offset > view.years_run) offset = view.years_run;
                        if (limit < 0) limit = 0;
                        if (limit > 1000) limit = 1000;
                        emit_longterm_trace(&view, records, view.years_run,
                                            (uint32_t)offset, (uint32_t)limit);
                    }
                }
                free(records);
            }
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
