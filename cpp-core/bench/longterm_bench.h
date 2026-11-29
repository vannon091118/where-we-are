#ifndef LONGTERM_BENCH_H
#define LONGTERM_BENCH_H

#include "simcore.h"

#include <stdint.h>
#include <stdio.h>

#define LT_MIN_POP 5
#define LT_MAX_POP 2000
#define LT_MIN_RES 5
#define LT_MAX_RES 150
#define LT_PATH_MAX 512

extern char g_lt_extreme_trace_path[LT_PATH_MAX];
extern char g_lt_war_path[LT_PATH_MAX];
extern char g_lt_war_ledger_path[LT_PATH_MAX];
extern char g_lt_extreme_report_path[LT_PATH_MAX];
int configure_extreme_artifact_paths(const char *directory);

typedef struct {
    int32_t regions[SIMCORE_FACTION_COUNT];
    int32_t dominant;
    int32_t dominant_changes;
    uint32_t population_start;
    uint32_t population_end;
    uint32_t wars;
    uint32_t conquests;
    uint32_t secessions;
    uint32_t foundings;
    uint32_t settlements;
    uint32_t migrations;
    uint32_t trades;
    uint32_t disasters;
    uint32_t extinctions;
    uint32_t world_events;
    uint32_t war_loot;
    uint32_t war_damage;
    uint32_t hungry_wars;
    uint64_t signature;
    uint64_t ns;
    uint8_t hash[32];
    int valid;
} run_result_t;

extern FILE *g_report;

void emit(const char *format, ...);
int64_t now_ns(void);
simcore_world_t *new_world(uint64_t seed);
uint64_t signature_of(const simcore_world_t *world);
void accumulate(run_result_t *result, const simcore_longterm_view_t *view);
const char *module_name(uint32_t modules);
void print_map(const simcore_world_t *world);
int regions_in_bounds(const simcore_world_t *world, uint32_t *out_player);
int check_bounds_for_seed(uint64_t seed, int32_t years, uint32_t modules,
                          uint32_t *out_player, uint64_t *out_signature);
/* Prüflauf mit einem Satz je Jahr: Summen, Kette und Zähler werden gegengeprüft. */
int audit_trace(uint64_t seed, int32_t years, uint64_t start_year,
                uint64_t *out_digest, uint32_t *out_records);
int region_balance_ok(const simcore_longterm_region_record_t *row);
/* Extrempfad: nur die Summe muss stimmen; der Krieg darf die normalen
   Vorratsgrenzen ueberschreiten, statt Folgen auf 0 zu klemmen. */
int region_balance_ok_exact(const simcore_longterm_region_record_t *row);
int write_region_csv(const simcore_longterm_region_record_t *rows, uint32_t count);

#endif /* LONGTERM_BENCH_H */
