/* Hilfen des Langzeit-Benchmarks: Ausgabe, Signatur, Karte und Grenzen.

   Getrennt vom Ablauf, damit die Messdatei lesbar bleibt. Es gibt keinen
   zweiten Zustand; alles liest die Kern-Views. */
#define _POSIX_C_SOURCE 199309L

#include "longterm_bench.h"

#include <inttypes.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#include <direct.h>
#define LT_MAKE_DIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#define LT_MAKE_DIR(path) mkdir(path, 0777)
#endif

FILE *g_report = NULL;
char g_lt_extreme_trace_path[LT_PATH_MAX];
char g_lt_war_path[LT_PATH_MAX];
char g_lt_war_ledger_path[LT_PATH_MAX];
char g_lt_extreme_report_path[LT_PATH_MAX];

int configure_extreme_artifact_paths(const char *directory) {
    if (!directory || !*directory) {
        return 0;
    }
    LT_MAKE_DIR("artifacts");
    if (strcmp(directory, "artifacts") != 0) {
        LT_MAKE_DIR(directory);
    }
    int trace = snprintf(g_lt_extreme_trace_path, sizeof(g_lt_extreme_trace_path),
                         "%s/longterm-extreme-trace.csv", directory);
    int war = snprintf(g_lt_war_path, sizeof(g_lt_war_path),
                       "%s/longterm-extreme-war.csv", directory);
    int ledger = snprintf(g_lt_war_ledger_path, sizeof(g_lt_war_ledger_path),
                          "%s/longterm-extreme-war-ledger.csv", directory);
    int report = snprintf(g_lt_extreme_report_path, sizeof(g_lt_extreme_report_path),
                          "%s/longterm-extreme-report.md", directory);
    return trace > 0 && trace < (int)sizeof(g_lt_extreme_trace_path)
        && war > 0 && war < (int)sizeof(g_lt_war_path)
        && ledger > 0 && ledger < (int)sizeof(g_lt_war_ledger_path)
        && report > 0 && report < (int)sizeof(g_lt_extreme_report_path);
}

void emit(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    if (g_report) {
        va_start(args, format);
        vfprintf(g_report, format, args);
        va_end(args);
    }
}

int64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000000 + (int64_t)ts.tv_nsec;
}

simcore_world_t *new_world(uint64_t seed) {
    simcore_world_t *world = NULL;
    simcore_config_t config = {
        seed, 10, 144, 42000, SIMCORE_RES_BERRY, 875, 1000, 400, 700, 300
    };
    if (simcore_create(&world) != SIMCORE_OK || simcore_init(world, &config) != SIMCORE_OK) {
        return NULL;
    }
    return world;
}

uint64_t signature_of(const simcore_world_t *world) {
    uint64_t value = UINT64_C(1469598103934665603);
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_view_t view = { 0 };
        if (simcore_get_region(world, i, &view) != SIMCORE_OK) {
            return 0;
        }
        value = (value ^ (uint64_t)(uint32_t)view.faction) * UINT64_C(1099511628211);
        value = (value ^ view.population) * UINT64_C(1099511628211);
        value = (value ^ (uint64_t)(uint32_t)view.wood) * UINT64_C(1099511628211);
        value = (value ^ (uint64_t)(uint32_t)view.stone) * UINT64_C(1099511628211);
        value = (value ^ (uint64_t)(uint32_t)view.ore) * UINT64_C(1099511628211);
        value = (value ^ (uint64_t)(uint32_t)view.food) * UINT64_C(1099511628211);
    }
    return value;
}

void accumulate(run_result_t *result, const simcore_longterm_view_t *view) {
    if (result->population_start == 0) {
        result->population_start = view->population_start;
    }
    result->population_end = view->population_end;
    result->wars += view->wars;
    result->conquests += view->conquests;
    result->secessions += view->secessions;
    result->foundings += view->foundings;
    result->settlements += view->settlements;
    result->migrations += view->migrations;
    result->trades += view->trades;
    result->disasters += view->disasters;
    result->extinctions += view->extinctions;
    result->world_events += view->world_events;
    result->war_loot += view->war_loot;
    result->war_damage += view->war_damage;
    result->hungry_wars += view->hungry_wars;
    memcpy(result->regions, view->regions, sizeof(result->regions));
    result->dominant = view->dominant;
}

const char *module_name(uint32_t modules) {
    static char text[64];
    text[0] = '\0';
    if (modules == 0) {
        return "Basis";
    }
    if (modules & (uint32_t)SIMCORE_LONGTERM_ENVIRONMENT) strcat(text, "Umwelt+Welt ");
    if (modules & (uint32_t)SIMCORE_LONGTERM_NPC_ACTIONS) strcat(text, "NPC ");
    if (modules & (uint32_t)SIMCORE_LONGTERM_CARAVANS) strcat(text, "Handel ");
    if (modules & (uint32_t)SIMCORE_LONGTERM_FACTION_EVENTS) strcat(text, "Frak");
    return text;
}

static char faction_char(const simcore_world_t *world, uint32_t index) {
    simcore_region_view_t view = { 0 };
    if (simcore_get_region(world, index, &view) != SIMCORE_OK) {
        return '?';
    }
    switch (view.faction) {
    case SIMCORE_FACTION_PLAYER: return 's';
    case SIMCORE_FACTION_CROWN: return 'K';
    case SIMCORE_FACTION_HAVEN: return 'H';
    case SIMCORE_FACTION_MARCH: return 'M';
    default: return '.';
    }
}

void print_map(const simcore_world_t *world) {
    uint32_t home = 0;
    simcore_get_home_region(world, &home);
    for (uint32_t row = 0; row < SIMCORE_REGION_ROWS; ++row) {
        emit("  ");
        for (uint32_t col = 0; col < SIMCORE_REGION_COLS; ++col) {
            uint32_t index = row * SIMCORE_REGION_COLS + col;
            emit(" %c ", index == home ? 'S' : faction_char(world, index));
        }
        emit("\n");
    }
    emit("  K Krone · H Hafen · M Mark · S Siedlung · s eigenes Land · . frei\n");
}

int regions_in_bounds(const simcore_world_t *world, uint32_t *out_player) {
    uint32_t player = 0;
    int ok = 1;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_view_t view = { 0 };
        ok = ok && simcore_get_region(world, i, &view) == SIMCORE_OK;
        if (!ok) {
            break;
        }
        if (view.faction == SIMCORE_FACTION_PLAYER) {
            player += 1u;
        }
        ok = ok && view.population >= LT_MIN_POP && view.population <= LT_MAX_POP
            && view.wood >= LT_MIN_RES && view.wood <= LT_MAX_RES
            && view.stone >= LT_MIN_RES && view.stone <= LT_MAX_RES
            && view.ore >= LT_MIN_RES && view.ore <= LT_MAX_RES
            && view.food >= LT_MIN_RES && view.food <= LT_MAX_RES
            && view.sites >= 0 && view.sites <= 4
            && view.garrison >= 3 && view.garrison <= 12;
    }
    if (out_player) {
        *out_player = player;
    }
    return ok;
}

int check_bounds_for_seed(uint64_t seed, int32_t years, uint32_t modules,
                          uint32_t *out_player, uint64_t *out_signature) {
    simcore_world_t *world = new_world(seed);
    simcore_longterm_view_t view = { 0 };
    int ok = world
        && simcore_longterm_run(world, 0, years, modules, &view) == SIMCORE_OK
        && regions_in_bounds(world, out_player);
    if (out_signature && ok) {
        *out_signature = signature_of(world);
    }
    simcore_destroy(world);
    return ok;
}


int audit_trace(uint64_t seed, int32_t years, uint64_t start_year,
                uint64_t *out_digest, uint32_t *out_records) {
    simcore_world_t *world = new_world(seed);
    simcore_longterm_record_t *records = years > 0
        ? (simcore_longterm_record_t *)calloc((size_t)years, sizeof(*records))
        : NULL;
    uint32_t region_count = years > 0
        ? (uint32_t)years * (uint32_t)SIMCORE_MAX_REGIONS : 0u;
    int overlap_year = -1;
    simcore_longterm_region_record_t *regions = region_count > 0
        ? (simcore_longterm_region_record_t *)calloc(region_count, sizeof(*regions))
        : NULL;
    simcore_longterm_view_t view = { 0 };
    if (out_digest) *out_digest = 0;
    if (out_records) *out_records = 0;
    if (!world || (years > 0 && (!records || !regions))) {
        free(regions);
        free(records);
        simcore_destroy(world);
        return 0;
    }
    int64_t start = now_ns();
    simcore_result_t status = simcore_longterm_run_regions(
        world, (int32_t)start_year, years, SIMCORE_LONGTERM_ALL, &view,
        records, (uint32_t)years, regions, region_count);
    uint64_t trace_ns = (uint64_t)(now_ns() - start);
    uint32_t wars = 0, trades = 0, disasters = 0, migrations = 0;
    uint32_t world_events = 0, war_loot = 0, war_damage = 0, hungry_wars = 0;
    int regions_ok = 1;
    for (uint32_t i = 0; i < region_count && regions_ok; ++i) {
        regions_ok = region_balance_ok(&regions[i]);
    }
    for (int32_t i = 0; i < years && overlap_year < 0; ++i) {
        int environment = 0;
        for (uint32_t r = 0; r < SIMCORE_MAX_REGIONS && !environment; ++r) {
            const simcore_longterm_region_record_t *row =
                &regions[(size_t)i * SIMCORE_MAX_REGIONS + r];
            for (uint32_t res = 0; res < SIMCORE_LONGTERM_REGION_RESOURCES; ++res) {
                if (row->resources_cause[SIMCORE_LONGTERM_CAUSE_WEATHER][res] != 0
                    || row->resources_cause[SIMCORE_LONGTERM_CAUSE_DISASTER][res] != 0) {
                    environment = 1;
                    break;
                }
            }
        }
        if (records[i].world_events > 0 && records[i].wars > 0
            && records[i].trades > 0 && records[i].migrations > 0 && environment) {
            overlap_year = records[i].year;
        }
    }
    int ok = status == SIMCORE_OK
        && view.years_run == (uint32_t)years
        && view.region_years == (uint32_t)years * SIMCORE_MAX_REGIONS
        && view.module_years == (uint32_t)years * 4u
        && view.trace_digest != 0;
    for (int32_t i = 0; ok && i < years; ++i) {
        ok = records[i].year == (int32_t)start_year + i + 1
            && records[i].region_hash != 0 && records[i].chain != 0
            && (i == 0 || records[i].chain != records[i - 1].chain);
        wars += records[i].wars;
        trades += records[i].trades;
        disasters += records[i].disasters;
        migrations += records[i].migrations;
        world_events += records[i].world_events;
        war_loot += records[i].war_loot;
        war_damage += records[i].war_damage;
        hungry_wars += records[i].hungry_wars;
    }
    ok = ok && records[years - 1].chain == view.trace_digest
        && records[years - 1].population == view.population_end
        && wars == view.wars && trades == view.trades
        && disasters == view.disasters && migrations == view.migrations
        && world_events == view.world_events && war_loot == view.war_loot
        && war_damage == view.war_damage && hungry_wars == view.hungry_wars
        && regions_ok;
    emit("\n## Prüfpfad (Seed %" PRIu64 ")\n\n", seed);
    emit("- %d Jahressätze, %" PRIu32 " Regionen-Jahre, %" PRIu32
         " Modul-Jahre\n", years, view.region_years, view.module_years);
    emit("- Zähler aus Sätzen: %" PRIu32 " Kriege, %" PRIu32 " Handel, %" PRIu32
         " Umwelt, %" PRIu32 " Wanderungen, %" PRIu32 " Weltlagen, %" PRIu32
         " Beute, %" PRIu32 " Kriegsschaden, %" PRIu32 " hungrige Sieger\n",
         wars, trades, disasters, migrations, world_events, war_loot, war_damage,
         hungry_wars);
    emit("- Überlappung: %s%d\n", overlap_year >= 0 ? "Jahr " : "keine (",
         overlap_year >= 0 ? overlap_year : 0);
    if (overlap_year < 0) {
        emit(")\n");
    }
    emit("- Prüfkette: `%016" PRIx64 "`\n", view.trace_digest);
    emit("- Trace-Lauf: **%" PRIu64 " ms** (Materialisierung; Messwert oben ohne Spur)\n",
         trace_ns / 1000000u);
    /* Die Spur bleibt nicht im Speicher: sie liegt als Tabelle neben dem
       Bericht, eine Zeile je Jahr. Wer die Kette nachrechnen will, hat sie. */
    FILE *trace = fopen("artifacts/longterm-trace.csv", "w");
    int wrote_trace = 0;
    if (trace && years > 0) {
        fprintf(trace, "year,population,dominant,factions_alive,wars,conquests,"
                       "secessions,foundings,settlements,migrations,trades,disasters,"
                       "extinctions,world_events,war_loot,war_damage,hungry_wars,"
                       "region_hash,chain\n");
        for (int32_t i = 0; i < years; ++i) {
            const simcore_longterm_record_t *r = &records[i];
            fprintf(trace, "%d,%" PRIu32 ",%d,%" PRIu32 ",%" PRIu32 ",%" PRIu32
                           ",%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%" PRIu32
                           ",%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%" PRIu32
                           ",%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%016" PRIx64
                           ",%016" PRIx64 "\n",
                    r->year, r->population, r->dominant, r->factions_alive,
                    r->wars, r->conquests, r->secessions, r->foundings,
                    r->settlements, r->migrations, r->trades, r->disasters,
                    r->extinctions, r->world_events, r->war_loot, r->war_damage,
                    r->hungry_wars, r->region_hash, r->chain);
        }
        fclose(trace);
        wrote_trace = 1;
        emit("- Spur: `artifacts/longterm-trace.csv` (%d Zeilen)\n", years);
    } else {
        emit("- Spur: nicht schreibbar\n");
    }
    int wrote_regions = write_region_csv(regions, region_count);
    if (wrote_regions) {
        emit("- Regionsspur: `artifacts/longterm-regions.csv` (%" PRIu32 " Zeilen)\n",
             region_count);
    } else {
        emit("- Regionsspur: nicht schreibbar\n");
    }
    ok = ok && wrote_trace && wrote_regions && regions_ok
        && overlap_year >= 0 && hungry_wars > 0;
    emit("- TRACE: %s\n", ok ? "PASS" : "FAIL");
    if (out_digest) *out_digest = view.trace_digest;
    if (out_records) *out_records = view.years_run;
    free(regions);
    free(records);
    simcore_destroy(world);
    return ok;
}
