/* Gemeinsame Testhilfen: Zähler, Prüfmakro und Welt-Aufbau. */
#ifndef SIMCORE_TEST_HARNESS_H
#define SIMCORE_TEST_HARNESS_H

#include "simcore.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int tests_passed;
extern int tests_failed;

#define CHECK(name, expression) do { \
    printf("TEST: %s ... ", (name)); \
    if (expression) { \
        puts("PASS"); \
        tests_passed++; \
    } else { \
        puts("FAIL"); \
        tests_failed++; \
    } \
} while (0)

int run_core_tests(void);
void run_needs_tests(void);
void run_world_tests(void);
void run_build_tests(void);
void run_population_tests(void);
void run_work_tests(void);
void run_select_tests(void);
void run_recipe_tests(void);
void run_store_tests(void);
void run_perf_tests(void);
void run_projectile_tests(void);
void run_migration_tests(void);
void run_pressure_tests(void);
void run_knowledge_tests(void);
void run_skill_tests(void);
void run_raid_tests(void);
void run_npc_tests(void);
void run_longterm_tests(void);
void run_world_start_tests(void);
void run_new_world_tests(void);
void run_world_save_tests(void);
void run_world_save_legacy_tests(void);
void run_longterm_world_tests(void);
void run_walk_tests(void);
void run_agent_tests(void);
void run_wear_tests(void);
void run_transport_tests(void);
void run_field_tests(void);
void run_aridity_tests(void);
void run_sha256_tests(void);


#define CHECK(name, expression) do { \
    printf("TEST: %s ... ", (name)); \
    if (expression) { \
        puts("PASS"); \
        tests_passed++; \
    } else { \
        puts("FAIL"); \
        tests_failed++; \
    } \
} while (0)

/* inline: nicht jede Testdatei baut eine Welt mit Tagesration. */
static inline simcore_world_t *new_world(uint64_t seed) {
    simcore_world_t *world = NULL;
    simcore_config_t config = {
        seed, 10, 144, 42000, SIMCORE_RES_BERRY, 875, 1000, 400, 700, 300
    };
    if (simcore_create(&world) != SIMCORE_OK) {
        return NULL;
    }
    if (simcore_init(world, &config) != SIMCORE_OK) {
        simcore_destroy(world);
        return NULL;
    }
    return world;
}

static inline int add_site(simcore_world_t *world, int id, int type, int x, int y) {
    simcore_command_t_payload command = { SIMCORE_CMD_CREATE_SITE, id, type, x, y };
    simcore_result_t result = simcore_dispatch(world, &command);
    if (result == SIMCORE_OK) return 1;
    /* Die Tests nennen oft nur einen Punkt; seit D-74 hat jede Stätte einen
       Footprint. Bei Überlappung sucht die Testhilfe den nächsten freien
       Platz, damit die Testabsicht (eine Stätte) erhalten bleibt. */
    if (result != SIMCORE_ERR_SITE_BLOCKED) return 0;
    for (int row = 0; row < SIMCORE_REGION_FIELD_ROWS; ++row) {
        for (int col = 0; col < SIMCORE_REGION_FIELD_COLS; ++col) {
            simcore_command_t_payload retry = { SIMCORE_CMD_CREATE_SITE, id, type, col, row };
            if (simcore_dispatch(world, &retry) == SIMCORE_OK) return 1;
        }
    }
    return 0;
}

static inline int add_lot(simcore_world_t *world, int site, int resource, int amount) {
    simcore_command_t_payload command = { SIMCORE_CMD_ADD_LOT, site, resource, amount, 0 };
    return simcore_dispatch(world, &command) == SIMCORE_OK;
}

static inline int set_yield(simcore_world_t *world, int site, int resource, int amount, int cap) {
    simcore_command_t_payload command = { SIMCORE_CMD_SET_SITE_YIELD, site, resource, amount, cap };
    return simcore_dispatch(world, &command) == SIMCORE_OK;
}

static inline int hunger_of(simcore_world_t *world) {
    uint32_t events = 0;
    if (simcore_get_hunger_events(world, &events) != SIMCORE_OK) {
        return -1;
    }
    return (int)events;
}

static inline int tick_to(simcore_world_t *world, int ticks) {
    return simcore_tick(world, ticks) == SIMCORE_OK;
}

static inline int add_citizen(simcore_world_t *world, int id, int hunger, int rest) {
    simcore_command_t_payload command = { SIMCORE_CMD_CREATE_CITIZEN, id, hunger, rest, 0 };
    return simcore_dispatch(world, &command) == SIMCORE_OK;
}

static inline int citizen(simcore_world_t *world, int index, simcore_citizen_view_t *view) {
    return simcore_get_citizen(world, (uint32_t)index, view) == SIMCORE_OK;
}

static inline int transfer_lot(simcore_world_t *world, int from, int to, int resource, int amount) {
    simcore_command_t_payload command = { SIMCORE_CMD_TRANSFER_LOT, from, to, resource, amount };
    return simcore_dispatch(world, &command) == SIMCORE_OK;
}

static inline int hashes_equal(simcore_world_t *left, simcore_world_t *right) {
    uint8_t left_hash[32];
    uint8_t right_hash[32];
    return simcore_get_hash(left, left_hash) == SIMCORE_OK
        && simcore_get_hash(right, right_hash) == SIMCORE_OK
        && memcmp(left_hash, right_hash, sizeof(left_hash)) == 0;
}


#endif /* SIMCORE_TEST_HARNESS_H */
