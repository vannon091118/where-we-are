/* Zustandsausgabe des Kerns als JSON-Zeile.
   Eine Zeile je Abfrage; die Seite liest sie, ohne selbst zu rechnen. */
#include "state_json.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

/* Wie viele Stätten die Zustandszeile führt. */
#define MAX_TRACKED_SITES 32

static uint32_t tracked_ids[MAX_TRACKED_SITES];
static int tracked_count = 0;

void emit_status(simcore_result_t result) {
    printf("{\"status\":%d}\n", (int)result);
}

void emit_hash(simcore_world_t *world) {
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

void emit_state(simcore_world_t *world) {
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
    simcore_provisions_view_t provisions = { 0 };
    simcore_get_provisions(world, &provisions);
    uint32_t possible = 0;
    int64_t ration = 0;
    simcore_plan_recruit(world, &possible, &ration);
    simcore_pressure_view_t pressure = { 0 };
    simcore_get_pressure(world, &pressure);
    simcore_status_view_t status = { 0 };
    simcore_get_status(world, &status);
    simcore_knowledge_view_t knowledge = { 0 };
    simcore_get_knowledge(world, &knowledge);
    printf("{\"tick\":%" PRId64 ",\"day\":%" PRId64 ",\"hunger\":%" PRIu32
           ",\"region\":{\"cols\":%d,\"rows\":%d}"
           ",\"selected\":%" PRIu32 ",\"provisions\":{\"level\":%" PRId32
           ",\"missing\":%" PRId64 ",\"hungry\":%" PRIu32 ",\"critical\":%" PRIu32
           ",\"citizens\":%" PRIu32 ",\"deaths\":%" PRIu32 ",\"arrivals\":%" PRIu32
           ",\"fed\":%" PRId64
           "},\"migration\":{\"possible\":%" PRIu32 ",\"ration\":%" PRId64
           "},\"pressure\":{\"expansion\":%" PRId32 ",\"stagnation\":%" PRId32
           ",\"claims\":%" PRId32 ",\"open\":%" PRId32 ",\"threat\":%" PRId32
           ",\"defense\":%" PRId32 ",\"idle\":%" PRId32 ",\"supply\":%" PRId64
           "},\"status\":{\"state\":%" PRId32 ",\"faction\":%" PRId32
           ",\"gameOver\":%" PRId32 "},\"knowledge\":{\"known\":%" PRIu32
           ",\"events\":%" PRIu32
           ",\"last\":%" PRIu32 ",\"pools\":[",
           tick, day, hunger, SIMCORE_REGION_FIELD_COLS, SIMCORE_REGION_FIELD_ROWS,
           selected, provisions.level, provisions.missing_milli,
           provisions.hungry, provisions.critical, provisions.citizens,
           provisions.deaths, provisions.arrivals, provisions.fed_milli, possible, ration,
           pressure.expansion_level, pressure.stagnation_level, pressure.claims,
           pressure.open_neighbours, pressure.threat, pressure.defense,
           pressure.idle_days, pressure.supply_milli, status.status, status.faction,
           status.game_over, knowledge.known, knowledge.events, knowledge.last);
    for (int32_t domain = 0; domain < SIMCORE_DOMAIN_COUNT; ++domain) {
        printf("%s%" PRId64, domain ? "," : "", knowledge.pools[domain]);
    }
    /* Können getrennt vom Pool: der Pool ist Wissen, das Können ist Übung. */
    printf("],\"skill\":[");
    for (int32_t domain = 0; domain < SIMCORE_DOMAIN_COUNT; ++domain) {
        printf("%s%" PRId32, domain ? "," : "", knowledge.skill[domain]);
    }
    /* Rezepte als Lesart: frei oder gesperrt, mit Können und Fähigkeit. Die
       Seite muss dafür nichts nachrechnen und nichts raten. */
    printf("]}");
    /* Überfall: wo der Zug steht, was er fordert, was Wachen halten. Alles
       Lesart aus dem Kern; die Seite rechnet nichts nach. */
    simcore_threat_view_t threat = { 0 };
    simcore_get_threat(world, &threat);
    printf(",\"threat\":{\"active\":%" PRId32 
       ",\"state\":%" PRId32 
       ",\"wave\":%" PRId32 
       ",\"faction\":%" PRId32 
       ",\"region\":%" PRId32 
       ",\"from\":%" PRId32 
       ",\"target\":%" PRId32 
       ",\"distance\":%" PRId32 
       ",\"travelled\":%" PRId32 
       ",\"arrivesDay\":%" PRId32 
       ",\"strength\":%" PRId32 
       ",\"archers\":%" PRId32 
       ",\"losses\":%" PRId32 
       ",\"price\":%" PRId32 
       ",\"paid\":%" PRId32 
       ",\"periodDays\":%" PRId32 "}",
           threat.active, threat.state, threat.wave, threat.faction, threat.region,
           threat.from, threat.target, threat.distance, threat.travelled,
           threat.arrives_day, threat.strength, threat.archers, threat.losses,
           threat.price, threat.paid, threat.period_days);
    printf(",\"recipes\":[");
    uint32_t recipes = 0;
    simcore_get_recipe_count(world, &recipes);
    for (uint32_t i = 0; i < recipes; ++i) {
        uint32_t id = 0;
        if (simcore_get_recipe_id(world, i, &id) != SIMCORE_OK) {
            continue;
        }
        simcore_recipe_view_t view = { 0 };
        if (simcore_get_recipe(world, id, &view) != SIMCORE_OK) {
            continue;
        }
        printf("%s{\"id\":%u,\"domain\":%d,\"skill\":%d,\"ability\":%d,"
               "\"unlocked\":%d,\"requires\":%u}",
               i ? "," : "", view.id, view.domain, view.skill, view.ability,
               view.unlocked, view.requires);
    }
    printf("],\"sites\":[");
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
        /* Geschosse: was gerade fliegt und wie die Abschüsse ausgingen. */
    simcore_shot_stats_t shots = { 0 };
    simcore_get_shot_stats(world, &shots);
    /* Die Welt ist hier zu Ende; Geschosse stehen neben ihr im Zustand. */
    printf("]},\"shot\":{\"fired\":%" PRIu32 ",\"hit\":%" PRIu32 ",\"landed\":%" PRIu32
           ",\"missed\":%" PRIu32 ",\"lastTarget\":%" PRIu32 ",\"lastResult\":%" PRId32
           ",\"lastTicks\":%" PRId32 "},\"shots\":[",
           shots.fired, shots.hit, shots.landed, shots.missed,
           shots.last_target, shots.last_result, shots.last_ticks);
    uint32_t flying = 0;
    simcore_get_projectile_count(world, &flying);
    for (uint32_t i = 0; i < flying; ++i) {
        simcore_projectile_view_t view = { 0 };
        if (simcore_get_projectile(world, i, &view) != SIMCORE_OK) {
            continue;
        }
        printf("%s{\"id\":%" PRIu32 ",\"target\":%" PRIu32
               ",\"x\":%" PRId32 ",\"y\":%" PRId32 ",\"height\":%" PRId32
               ",\"ticks\":%" PRId32 ",\"flight\":%" PRId32 "}",
               i ? "," : "", view.id, view.target, view.x, view.y,
               view.height, view.ticks, view.flight);
    }
    printf("]}\n");
}


/* Wissen als eigene Abfrage: Pools, Kandidaten, Schwelle und Tageschance. Die
   Seite liest daraus, was neu ist und woran es noch fehlt. */
void emit_knowledge(simcore_world_t *world) {
    simcore_knowledge_view_t knowledge = { 0 };
    if (simcore_get_knowledge(world, &knowledge) != SIMCORE_OK) {
        printf("{\"error\":\"knowledge\"}\n");
        return;
    }
    printf("{\"knowledge\":{\"known\":%" PRIu32 ",\"events\":%" PRIu32
           ",\"last\":%" PRIu32 ",\"candidates\":%" PRIu32 ",\"pools\":[",
           knowledge.known, knowledge.events, knowledge.last, knowledge.candidates);
    for (int32_t domain = 0; domain < SIMCORE_DOMAIN_COUNT; ++domain) {
        printf("%s%" PRId64, domain ? "," : "", knowledge.pools[domain]);
    }
    printf("],\"discoveries\":[");
    for (uint32_t i = 0; i < knowledge.candidates; ++i) {
        simcore_discovery_view_t view = { 0 };
        if (simcore_get_discovery(world, i, &view) != SIMCORE_OK) {
            continue;
        }
        printf("%s{\"id\":%" PRIu32 ",\"domain\":%" PRId32
               ",\"pool\":%" PRId64 ",\"threshold\":%" PRId64
               ",\"chance\":%" PRId64 ",\"requires\":%" PRIu32
               ",\"known\":%" PRId32 "}",
               i ? "," : "", view.id, view.domain, view.pool, view.threshold,
               view.probability_milli, view.requires, view.known);
    }
    printf("]}}\n");
}

void state_reset_tracking(void) { tracked_count = 0; }

void state_track_site(uint32_t id) {
    if (tracked_count < MAX_TRACKED_SITES) {
        tracked_ids[tracked_count++] = id;
    }
}

void emit_rooms(void) {
    printf("{\"rooms\":[");
    for (int32_t type = 0; type < SIMCORE_ROOM_TYPE_COUNT; ++type) {
        simcore_room_type_view_t view = { 0 };
        if (simcore_get_room_type(type, &view) != SIMCORE_OK) {
            continue;
        }
        printf("%s{\"type\":%d,\"width\":%d,\"height\":%d,\"branch\":%d,\"stone\":%d}",
               type ? "," : "", view.type, view.width, view.height,
               view.cost_branch, view.cost_stone);
    }
    printf("]}\n");
}

void emit_plan(int32_t type, int32_t col, int32_t row, int32_t status,
               int32_t branch, int32_t stone) {
    simcore_room_type_view_t view = { 0 };
    int known = simcore_get_room_type(type, &view) == SIMCORE_OK;
    printf("{\"plan\":{\"ok\":%d,\"status\":%d,\"type\":%d,\"col\":%d,\"row\":%d,"
           "\"width\":%d,\"height\":%d,\"branch\":%d,\"stone\":%d}}\n",
           status == SIMCORE_OK ? 1 : 0, status, type, col, row,
           known ? view.width : 0, known ? view.height : 0, branch, stone);
}

/* Ein Zeichen je Feld: '.' baubar, 'o' belegt oder außerhalb, 'm' Material
   fehlt, 's' kein Lager, '?' anderer Grund. Die Seite malt nur nach. */
void emit_plans(const simcore_world_t *world, int32_t type) {
    simcore_room_type_view_t view = { 0 };
    if (simcore_get_room_type(type, &view) != SIMCORE_OK) {
        printf("{\"error\":\"type\"}\n");
        return;
    }
    printf("{\"plans\":{\"type\":%d,\"width\":%d,\"height\":%d,\"branch\":%d,"
           "\"stone\":%d,\"cols\":%d,\"rows\":%d,\"cells\":\"",
           type, view.width, view.height, view.cost_branch, view.cost_stone,
           SIMCORE_REGION_FIELD_COLS, SIMCORE_REGION_FIELD_ROWS);
    for (int32_t row = 0; row < SIMCORE_REGION_FIELD_ROWS; ++row) {
        for (int32_t col = 0; col < SIMCORE_REGION_FIELD_COLS; ++col) {
            simcore_result_t status = simcore_plan_room(world, type, col, row, NULL, NULL);
            char cell = '.';
            if (status == SIMCORE_ERR_ROOM_BLOCKED) {
                cell = 'o';
            } else if (status == SIMCORE_ERR_INSUFFICIENT_RESOURCE) {
                cell = 'm';
            } else if (status == SIMCORE_ERR_SITE_NOT_FOUND) {
                cell = 's';
            } else if (status != SIMCORE_OK) {
                cell = '?';
            }
            putchar(cell);
        }
    }
    printf("\"}}\n");
}
