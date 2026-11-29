/* Langzeit-Benchmark: 100 bis 10.000 Jahre, Module sequenziell zugeschaltet.

   Das Werkzeug misst keine Ticks, sondern Jahre auf der Regionsebene. Es
   prüft Determinismus, Chunking, Streuung über Seeds, Grenzen und den
   Spielerbesitz; es zeigt den Modulaufbau und die Karte. Der Bericht geht
   zusätzlich nach artifacts/longterm-report.md.

   Aufruf: ./build/longterm_bench [Seeds] [Jahre] [JahreJeStufe] */
#include "longterm_bench.h"

#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <direct.h>
#define MAKE_DIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#define MAKE_DIR(path) mkdir(path, 0777)
#endif

#define LT_REPORT "artifacts/longterm-report.md"

static run_result_t run_seed(uint64_t seed, int32_t years, uint32_t modules,
                             int32_t chunk_years) {
    run_result_t result;
    memset(&result, 0, sizeof(result));
    simcore_world_t *world = new_world(seed);
    if (!world) {
        return result;
    }
    int32_t chunk = chunk_years > 0 ? chunk_years : years;
    int32_t done = 0;
    int32_t previous_dominant = -1;
    int64_t start = now_ns();
    int ok = 1;
    while (done < years) {
        int32_t step = years - done < chunk ? years - done : chunk;
        simcore_longterm_view_t view = { 0 };
        if (simcore_longterm_run(world, done, step, modules, &view) != SIMCORE_OK) {
            ok = 0;
            break;
        }
        accumulate(&result, &view);
        if (previous_dominant >= 0 && view.dominant != previous_dominant) {
            result.dominant_changes += 1;
        }
        previous_dominant = view.dominant;
        done += step;
    }
    result.ns = (uint64_t)(now_ns() - start);
    result.signature = signature_of(world);
    result.valid = ok && simcore_get_hash(world, result.hash) == SIMCORE_OK;
    simcore_destroy(world);
    return result;
}

int main(int argc, char **argv) {
    int seeds = argc > 1 ? atoi(argv[1]) : 4;
    int years = argc > 2 ? atoi(argv[2]) : 10000;
    int stage_years = argc > 3 ? atoi(argv[3]) : 2000;
    uint64_t trace_seed = argc > 4 ? (uint64_t)strtoull(argv[4], NULL, 10) : 1u;
    if (seeds < 1) seeds = 4;
    if (seeds > 16) seeds = 16;
    if (years < 100) years = 100;
    if (years > SIMCORE_LONGTERM_MAX_YEARS) years = SIMCORE_LONGTERM_MAX_YEARS;
    if (stage_years < 1) stage_years = 2000;
    if ((int64_t)stage_years * 5 > years) {
        stage_years = years / 5 > 0 ? years / 5 : 1;
    }

    g_report = fopen(LT_REPORT, "w");
    if (!g_report) {
        MAKE_DIR("artifacts");
        g_report = fopen(LT_REPORT, "w");
    }

    emit("# Langzeit-Welt\n\n");
    emit("- Horizont: **%d Jahre**, %d Seeds, Stufen zu %d Jahren\n", years, seeds,
         stage_years);
    emit("- Module: Umwelt inkl. Weltlagen, NPC-Arbeit, Karawanen, Fraktionsereignisse\n");
    emit("- Bericht: `%s`\n\n", LT_REPORT);

    emit("## Seeds\n\n");
    emit("| Seed | Beginn | Ende | K | H | M | frei | Spieler | dominant | Wechsel |"
         " Kriege | Gründungen | Siedlungen | Handel | Umwelt | ms |\n");
    emit("|------|--------|------|---|---|---|------|---------|----------|---------|"
         "--------|------------|------------|--------|--------|----|\n");
    int32_t chunk = years / 100 > 0 ? years / 100 : 1;
    run_result_t runs[16];
    uint32_t total_wars = 0, total_trades = 0, total_disasters = 0, total_migrations = 0;
    uint32_t total_foundings = 0, total_settlements = 0, total_extinctions = 0;
    uint32_t total_world_events = 0, total_war_loot = 0, total_war_damage = 0;
    uint32_t total_hungry_wars = 0;
    int all_valid = 1;
    for (int index = 0; index < seeds; ++index) {
        runs[index] = run_seed((uint64_t)(1 + index), years, SIMCORE_LONGTERM_ALL, chunk);
        run_result_t *run = &runs[index];
        all_valid = all_valid && run->valid;
        total_wars += run->wars;
        total_trades += run->trades;
        total_disasters += run->disasters;
        total_migrations += run->migrations;
        total_foundings += run->foundings;
        total_settlements += run->settlements;
        total_extinctions += run->extinctions;
        total_world_events += run->world_events;
        total_war_loot += run->war_loot;
        total_war_damage += run->war_damage;
        total_hungry_wars += run->hungry_wars;
        emit("| %d | %" PRIu32 " | %" PRIu32 " | %d | %d | %d | %d | %d | %d | %d |"
             " %" PRIu32 " | %" PRIu32 " | %" PRIu32 " | %" PRIu32 " | %" PRIu32
             " | %" PRIu64 " |\n",
             index + 1, run->population_start, run->population_end, run->regions[2],
             run->regions[3], run->regions[4], run->regions[0], run->regions[1],
             run->dominant, run->dominant_changes, run->wars, run->foundings,
             run->settlements, run->trades, run->disasters, run->ns / 1000000u);
    }

    /* Derselbe Plan auf demselben Seed muss dieselbe Welt ergeben. */
    run_result_t again = run_seed(1, years, SIMCORE_LONGTERM_ALL, chunk);
    int deterministic = runs[0].valid && again.valid && runs[0].signature == again.signature
        && runs[0].population_end == again.population_end
        && runs[0].regions[2] == again.regions[2] && runs[0].regions[3] == again.regions[3]
        && runs[0].regions[4] == again.regions[4];
    emit("\n## Prüfungen\n\n");
    emit("- DETERMINISMUS: %s\n", deterministic ? "PASS" : "FAIL");

    /* Ein Lauf gegen viele Läufe: identischer Endzustand und identische Summe. */
    run_result_t whole = run_seed(999, years, SIMCORE_LONGTERM_ALL, years);
    run_result_t chunks = run_seed(999, years, SIMCORE_LONGTERM_ALL, chunk);
    int chunked = whole.valid && chunks.valid && whole.signature == chunks.signature
        && whole.wars == chunks.wars && whole.conquests == chunks.conquests
        && whole.secessions == chunks.secessions && whole.foundings == chunks.foundings
        && whole.settlements == chunks.settlements && whole.migrations == chunks.migrations
        && whole.trades == chunks.trades && whole.disasters == chunks.disasters
        && whole.extinctions == chunks.extinctions
        && whole.world_events == chunks.world_events
        && whole.war_loot == chunks.war_loot && whole.war_damage == chunks.war_damage
        && whole.hungry_wars == chunks.hungry_wars;
    emit("- CHUNKING: %s\n", chunked ? "PASS" : "FAIL");

    int distinct = 0;
    for (int index = 0; index < seeds; ++index) {
        int seen = 1;
        for (int other = 0; other < index; ++other) {
            if (runs[index].signature == runs[other].signature) {
                seen = 0;
                break;
            }
        }
        distinct += seen;
    }
    emit("- STREUUNG: %d von %d Seeds verschieden -> %s\n", distinct, seeds,
         distinct == seeds ? "PASS" : "FAIL");

    uint32_t player_count = 0;
    int bounds = 1;
    for (int index = 0; index < seeds; ++index) {
        bounds = bounds && check_bounds_for_seed((uint64_t)(1 + index), years,
                                                 SIMCORE_LONGTERM_ALL, &player_count, NULL)
            && player_count == 1;
    }
    emit("- GRENZEN: %s\n", bounds ? "PASS" : "FAIL");
    emit("- SPIELERBESITZ: %s (%u Region)\n", bounds ? "PASS" : "FAIL", player_count);
    emit("- EREIGNISSE: %u Kriege, %u Gründungen, %u Siedlungen, %u Handelsfahrten,\n"
         "  %u Umweltlagen, %u Weltlagen, %u Wanderungen, %u Auslöschungen,\n"
         "  %u Beute, %u Kriegsschaden, %u hungrige Sieger\n",
         total_wars, total_foundings, total_settlements, total_trades,
         total_disasters, total_world_events, total_migrations, total_extinctions,
         total_war_loot, total_war_damage, total_hungry_wars);

    /* Der Prüfpfad ist kein zweiter Lauf mit anderen Zahlen: dieselbe Welt,
       dieselben Module, ein Satz je Jahr. Die Summen werden gegengeprüft. */
    uint64_t trace_digest = 0;
    uint32_t trace_records = 0;
    int trace_ok = audit_trace(trace_seed, years, 60u, &trace_digest, &trace_records);

    /* Module sequenziell auf dieselbe Welt legen, in der Reihenfolge, in der
       der Kern sie je Jahr ausführt. */
    emit("\n## Sequenzieller Modulaufbau (Seed 42)\n\n");
    emit("| Stufe | Module | Jahre | Bevölkerung | K | H | M | frei | Kriege |"
         " Handel | Umwelt | Welt | dominant |\n");
    emit("|-------|--------|-------|-------------|---|---|---|------|--------|--------|"
         "--------|------|---------|\n");
    simcore_world_t *staged = new_world(42);
    uint32_t modules = 0;
    int stage_ok = staged != NULL;
    int32_t stage_start = 0;
    uint64_t first_signature = 0;
    uint64_t stage_signature = 0;
    for (int stage = 0; stage < 5 && stage_ok; ++stage) {
        if (stage == 1) modules |= (uint32_t)SIMCORE_LONGTERM_ENVIRONMENT;
        if (stage == 2) modules |= (uint32_t)SIMCORE_LONGTERM_NPC_ACTIONS;
        if (stage == 3) modules |= (uint32_t)SIMCORE_LONGTERM_CARAVANS;
        if (stage == 4) modules |= (uint32_t)SIMCORE_LONGTERM_FACTION_EVENTS;
        simcore_longterm_view_t view = { 0 };
        stage_ok = simcore_longterm_run(staged, stage_start, stage_years, modules, &view)
            == SIMCORE_OK;
        if (!stage_ok) {
            break;
        }
        uint64_t signature = signature_of(staged);
        if (stage == 0) {
            first_signature = signature;
        }
        stage_signature = signature;
        emit("| %d | %-18s | %d-%d | %" PRIu32 " | %u | %u | %u | %u | %" PRIu32
             " | %" PRIu32 " | %" PRIu32 " | %" PRIu32 " | %d |\n",
             stage + 1, module_name(modules), stage_start, view.end_year,
             view.population_end, view.regions[2], view.regions[3], view.regions[4],
             view.regions[0], view.wars, view.trades, view.disasters,
             view.world_events, view.dominant);
        stage_start = view.end_year;
    }
    int stage_changed = stage_ok && first_signature != stage_signature;
    emit("\n### Karte nach %d Jahren\n\n", stage_start);
    if (staged) {
        print_map(staged);
    }
    emit("\n- STUFENWIRKUNG: %s\n", stage_changed ? "PASS" : "FAIL");

    emit("\n## Befund\n\n");
    if (total_wars == 0 && total_trades == 0 && total_disasters == 0) {
        emit("- LÜCKE: Über den ganzen Horizont bewegt sich nichts. Module prüfen.\n");
    }
    if (total_wars == 0) {
        emit("- LÜCKE: Keine Kriege. Grenzen oder Fraktionsmodul prüfen.\n");
    }
    if (total_trades == 0) {
        emit("- LÜCKE: Kein Handel. Karawanen finden keine verschiedenen Herrschaften.\n");
    }
    if (total_disasters == 0) {
        emit("- LÜCKE: Keine Umweltlage. Umweltmodul prüfen.\n");
    }
    if (total_migrations == 0) {
        emit("- LÜCKE: Keine Wanderung. NPC-Modul prüft keine Überlast.\n");
    }
    emit("- Langzeit ist eine Regionsrechnung, keine Biografie: einzelne Bürger\n"
         "  bleiben im Tickpfad. Der Plan gehört dem Host und wird nicht gespeichert.\n");

    int ok = all_valid && deterministic && chunked && distinct == seeds && stage_ok
        && stage_changed && bounds && trace_ok && trace_records == (uint32_t)years
        && trace_digest != 0;
    emit("\nERGEBNIS: %s\n", ok ? "PASS" : "FAIL");
    if (staged) {
        simcore_destroy(staged);
    }
    if (g_report) {
        fclose(g_report);
    }
    return ok ? 0 : 1;
}
