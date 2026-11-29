/* Langzeit-Bilanz als JSON-Zeile.

   Die Ausgabe ist eine Lesart des Kerns. Sie enthält keine gerechnete Zahl und
   keine Zusammenfassung, die sich nicht aus den Jahressätzen ergibt. */
#include "longterm_json.h"

#include <inttypes.h>
#include <stdio.h>

static void print_fields(const simcore_longterm_view_t *view) {
    printf("\"startYear\":%d,\"endYear\":%d,\"modules\":%" PRIu32
           ",\"wars\":%" PRIu32 ",\"conquests\":%" PRIu32
           ",\"secessions\":%" PRIu32 ",\"foundings\":%" PRIu32
           ",\"settlements\":%" PRIu32 ",\"migrations\":%" PRIu32
           ",\"trades\":%" PRIu32 ",\"disasters\":%" PRIu32
           ",\"extinctions\":%" PRIu32 ",\"worldEvents\":%" PRIu32
           ",\"warLoot\":%" PRIu32 ",\"warDamage\":%" PRIu32
           ",\"hungryWars\":%" PRIu32
           ",\"populationStart\":%" PRIu32
           ",\"populationEnd\":%" PRIu32 ",\"dominant\":%d"
           ",\"factionsAlive\":%" PRIu32 ",\"yearsRun\":%" PRIu32
           ",\"regionYears\":%" PRIu32 ",\"moduleYears\":%" PRIu32
           ",\"traceDigest\":\"%016" PRIx64 "\",\"regions\":[",
           view->start_year, view->end_year, view->modules, view->wars,
           view->conquests, view->secessions, view->foundings, view->settlements,
           view->migrations, view->trades, view->disasters, view->extinctions,
           view->world_events, view->war_loot, view->war_damage,
           view->hungry_wars, view->population_start, view->population_end, view->dominant,
           view->factions_alive, view->years_run, view->region_years,
           view->module_years, view->trace_digest);
    for (uint32_t i = 0; i < (uint32_t)SIMCORE_FACTION_COUNT; ++i) {
        printf("%s%" PRIu32, i ? "," : "", view->regions[i]);
    }
    printf("]");
}

void emit_longterm_view(const simcore_longterm_view_t *view) {
    printf("{\"status\":0,\"longterm\":{");
    print_fields(view);
    printf("}}\n");
}

void emit_longterm_trace(const simcore_longterm_view_t *view,
                         const simcore_longterm_record_t *records,
                         uint32_t written, uint32_t offset, uint32_t limit) {
    printf("{\"status\":0,\"longterm\":{");
    print_fields(view);
    printf("},\"trace\":{\"written\":%" PRIu32 ",\"offset\":%" PRIu32
           ",\"limit\":%" PRIu32 ",\"records\":[",
           written, offset, limit);
    for (uint32_t i = 0; i < limit && offset + i < written; ++i) {
        const simcore_longterm_record_t *record = &records[offset + i];
        printf("%s{\"year\":%d,\"population\":%" PRIu32 ",\"dominant\":%d"
               ",\"factionsAlive\":%" PRIu32 ",\"wars\":%" PRIu32
               ",\"conquests\":%" PRIu32 ",\"secessions\":%" PRIu32
               ",\"foundings\":%" PRIu32 ",\"settlements\":%" PRIu32
               ",\"migrations\":%" PRIu32 ",\"trades\":%" PRIu32
               ",\"disasters\":%" PRIu32 ",\"extinctions\":%" PRIu32
               ",\"worldEvents\":%" PRIu32 ",\"warLoot\":%" PRIu32
               ",\"warDamage\":%" PRIu32 ",\"hungryWars\":%" PRIu32
               ",\"regionHash\":\"%016" PRIx64 "\",\"chain\":\"%016" PRIx64 "\"}",
               i ? "," : "", record->year, record->population, record->dominant,
               record->factions_alive, record->wars, record->conquests,
               record->secessions, record->foundings, record->settlements,
               record->migrations, record->trades, record->disasters,
               record->extinctions, record->world_events, record->war_loot,
               record->war_damage, record->hungry_wars,
               record->region_hash, record->chain);
    }
    printf("]}}\n");
}
