#include "longterm_bench.h"

#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int32_t population;
    int32_t loot;
    int32_t damage;
} war_sum_t;

typedef struct {
    uint32_t events;
    int32_t population;
    int32_t loot_positive;
    int32_t loot_negative;
    int32_t damage;
} pair_stat_t;

static uint32_t count_wars(uint64_t seed, int32_t years, int *ok) {
    simcore_world_t *world = new_world(seed);
    simcore_longterm_view_t view = { 0 };
    simcore_result_t status = world
        ? simcore_longterm_run(world, 0, years, SIMCORE_LONGTERM_ALL, &view)
        : SIMCORE_ERR_NOT_INITIALIZED;
    simcore_destroy(world);
    *ok = status == SIMCORE_OK;
    return view.wars;
}

static int write_trace(const simcore_longterm_record_t *records, uint32_t count) {
    FILE *out = fopen(g_lt_extreme_trace_path, "w");
    if (!out) return 0;
    fprintf(out, "year,population,dominant,factions_alive,wars,conquests,"
                 "secessions,foundings,settlements,migrations,trades,disasters,"
                 "extinctions,world_events,war_loot,war_damage,hungry_wars,"
                 "region_hash,chain\n");
    for (uint32_t i = 0; i < count; ++i) {
        const simcore_longterm_record_t *r = &records[i];
        fprintf(out, "%d,%" PRIu32 ",%d,%" PRIu32 ",%" PRIu32 ",%" PRIu32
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
    fclose(out);
    return 1;
}

static int write_war_rows(const simcore_longterm_war_record_t *wars, uint32_t count) {
    FILE *out = fopen(g_lt_war_path, "w");
    if (!out) return 0;
    fprintf(out, "year,region,opponent,faction,opponent_faction,side,"
                 "population_start,population_end,pop_war,food_start,food_end,"
                 "food_loot,food_damage\n");
    for (uint32_t i = 0; i < count; ++i) {
        const simcore_longterm_war_record_t *w = &wars[i];
        fprintf(out, "%d,%" PRIu32 ",%" PRIu32 ",%d,%d,strong,"
                     "%" PRIu32 ",%" PRIu32 ",%d,%d,%d,%d,%d\n",
                w->year, w->strong_region, w->weak_region, w->strong_faction,
                w->weak_faction, w->strong_population_start, w->strong_population_end,
                w->strong_population_war, w->strong_food_start, w->strong_food_end,
                w->strong_food_loot, w->strong_food_damage);
        fprintf(out, "%d,%" PRIu32 ",%" PRIu32 ",%d,%d,weak,"
                     "%" PRIu32 ",%" PRIu32 ",%d,%d,%d,%d,%d\n",
                w->year, w->weak_region, w->strong_region, w->weak_faction,
                w->strong_faction, w->weak_population_start, w->weak_population_end,
                w->weak_population_war, w->weak_food_start, w->weak_food_end,
                w->weak_food_loot, w->weak_food_damage);
    }
    fclose(out);
    return 1;
}

static uint32_t write_war_ledger(const simcore_longterm_region_record_t *regions,
                                 uint32_t count, const war_sum_t *sums,
                                 const uint8_t *seen) {
    FILE *out = fopen(g_lt_war_ledger_path, "w");
    if (!out) return 0;
    uint32_t written = 0;
    fprintf(out, "year,region,population_start,population_end,pop_war,"
                 "food_start,food_end,food_loot,food_damage,"
                 "pop_war_assigned,food_loot_assigned,food_damage_assigned\n");
    for (uint32_t i = 0; i < count; ++i) {
        const simcore_longterm_region_record_t *r = &regions[i];
        int32_t pop = r->population_cause[SIMCORE_LONGTERM_CAUSE_WAR];
        int32_t loot = r->resources_cause[SIMCORE_LONGTERM_CAUSE_WAR_LOOT][0];
        int32_t damage = r->resources_cause[SIMCORE_LONGTERM_CAUSE_WAR_DAMAGE][0];
        if (!seen[i]) continue;
        fprintf(out, "%d,%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%d,"
                     "%d,%d,%d,%d,%d,%d,%d\n",
                r->year, r->region, r->population_start, r->population_end, pop,
                r->resources_start[0], r->resources_end[0], loot, damage,
                sums[i].population, sums[i].loot, sums[i].damage);
        written += 1u;
    }
    fclose(out);
    return written;
}

static int ledger_matches(const simcore_longterm_region_record_t *regions,
                          uint32_t count, const war_sum_t *sums) {
    for (uint32_t i = 0; i < count; ++i) {
        const simcore_longterm_region_record_t *r = &regions[i];
        if (r->population_cause[SIMCORE_LONGTERM_CAUSE_WAR] != sums[i].population
            || r->resources_cause[SIMCORE_LONGTERM_CAUSE_WAR_LOOT][0] != sums[i].loot
            || r->resources_cause[SIMCORE_LONGTERM_CAUSE_WAR_DAMAGE][0] != sums[i].damage) {
            return 0;
        }
    }
    return 1;
}

static int write_report(const simcore_longterm_war_record_t *wars, uint32_t count,
                        uint32_t pair_a, uint32_t pair_b, const pair_stat_t *best,
                        uint64_t seed, int32_t years, int seeds,
                        uint32_t world_events, uint32_t disasters, uint32_t war_years,
                        uint32_t war_rows, uint32_t unique_keys, uint32_t ledger_rows,
                        uint64_t chain) {
    FILE *out = fopen(g_lt_extreme_report_path, "w");
    if (!out) return 0;
    fprintf(out, "# Extrem-/Kriegsszenario\n\n"
        "- Seeds: 1 bis %d; Seed: %" PRIu64 "; Horizont: %" PRId32 " Jahre; Kette: %016" PRIx64 "\n"
        "- Kriege/Kriegspaare: %" PRIu32 "; Kriegsjahre: %" PRIu32 "\n"
        "- Stadtzeilen: %" PRIu32 "; Ledger-Schlüssel: %" PRIu32 "; Doppelstadtzeilen: %" PRIu32
        "; Ledger-Zeilen: %" PRIu32 "\n",
        seeds, seed, years, chain, count, war_years, war_rows,
        unique_keys, war_rows - unique_keys, ledger_rows);
    fprintf(out, "- Weltlagen: %" PRIu32 "; Umweltlagen: %" PRIu32
        "; stärkstes Paar: %" PRIu32 "/%" PRIu32 " mit %" PRIu32 " Kriegen\n"
        "- Paar-Bilanz: Bevölkerungsverlust %d, Beute +%d/-%d, Schaden %d\n\n",
        world_events, disasters, pair_a, pair_b, best->events, -best->population,
        best->loot_positive, -best->loot_negative, -best->damage);
    fprintf(out, "Die Spur enthält jedes Kriegspaar mit beiden Seiten; `strong` ist die größere"
        " Bevölkerung vor dem Krieg, `weak` die andere. Der Extrempfad bucht ohne stille"
        " Nullklemme: negativer `pop_war`, negativer `food_damage`, nicht-null `food_loot`."
        " Der Ledger fasst alle Kriege einer Stadt in einem Jahr zu genau einer Zeile"
        " zusammen; `*_assigned` summiert die Stadtzeilen. Daraus folgt: Ledger-Zeilen ="
        " eindeutige Stadt-Jahr-Schlüssel, Differenz = Doppelstadtzeilen.\n\n"
        "## Beispiele des stärksten Paares\n\n| Jahr | Stadt | Gegner | Seite | pop_war | food_loot | food_damage |\n"
        "|---:|---:|---:|---|---:|---:|---:|\n");
    uint32_t shown = 0;
    for (uint32_t i = 0; i < count && shown < 12u; ++i) {
        const simcore_longterm_war_record_t *w = &wars[i];
        uint32_t a = w->strong_region < w->weak_region ? w->strong_region : w->weak_region;
        uint32_t b = w->strong_region < w->weak_region ? w->weak_region : w->strong_region;
        if (a != pair_a || b != pair_b) continue;
        fprintf(out, "| %d | %" PRIu32 " | %" PRIu32 " | strong | %d | %d | %d |\n",
                w->year, w->strong_region, w->weak_region, w->strong_population_war,
                w->strong_food_loot, w->strong_food_damage);
        fprintf(out, "| %d | %" PRIu32 " | %" PRIu32 " | weak | %d | %d | %d |\n",
                w->year, w->weak_region, w->strong_region, w->weak_population_war,
                w->weak_food_loot, w->weak_food_damage);
        shown += 2u;
    }
    fprintf(out,
        "\n## Prüfungen\n\n"
        "- Regionsbilanz: alle %" PRId32 " * 12 Regionen-Jahre ohne Rest\n"
        "- Kriegspaare: jedes Kriegspaar mit beiden Seiten, keine Lücke; Ledger: Summe der Paarzuordnung == `pop_war`, `food_loot`, `food_damage`\n"
        "- Beide Seiten: negativer Bevölkerungsverlust, negativer Schaden, nicht-null Beute\n"
        "- Beute: positiver und negativer Posten über das Paar; Standardlauf unverändert, eigene Artefakte und eigener Aufruf\n",
        years);
    fclose(out);
    return 1;
}

int main(int argc, char **argv) {
    int seeds = argc > 1 ? atoi(argv[1]) : 16;
    int32_t years = argc > 2 ? atoi(argv[2]) : SIMCORE_LONGTERM_MAX_YEARS;
    const char *out_dir = "artifacts";
    if (argc > 3) {
        if (argc != 5 || strcmp(argv[3], "--out-dir") != 0) {
            fprintf(stderr, "Aufruf: %s [Seeds] [Jahre] --out-dir VERZEICHNIS\n", argv[0]);
            return 2;
        }
        out_dir = argv[4];
    }
    if (!configure_extreme_artifact_paths(out_dir)) {
        fprintf(stderr, "BLOCK: Ausgabeverzeichnis unbrauchbar: %s\n", out_dir);
        return 1;
    }
    if (seeds < 1) seeds = 1;
    if (seeds > 16) seeds = 16;
    if (years < 100) years = 100;
    if (years > SIMCORE_LONGTERM_MAX_YEARS) years = SIMCORE_LONGTERM_MAX_YEARS;

    uint64_t best_seed = 1;
    uint32_t best_wars = 0;
    int selection_ok = 1;
    for (int seed = 1; seed <= seeds; ++seed) {
        int ok = 0;
        uint32_t wars = count_wars((uint64_t)seed, years, &ok);
        if (!ok) {
            selection_ok = 0;
            break;
        }
        if (wars > best_wars) {
            best_wars = wars;
            best_seed = (uint64_t)seed;
        }
    }
    if (!selection_ok || best_wars == 0) {
        fprintf(stderr, "BLOCK: Seed-Auswahl fehlgeschlagen\n");
        return 1;
    }

    simcore_world_t *world = new_world(best_seed);
    size_t region_count = (size_t)years * SIMCORE_MAX_REGIONS;
    simcore_longterm_record_t *records = calloc((size_t)years, sizeof(*records));
    simcore_longterm_region_record_t *regions = calloc(region_count, sizeof(*regions));
    simcore_longterm_war_record_t *wars = calloc(best_wars, sizeof(*wars));
    war_sum_t *sums = calloc(region_count, sizeof(*sums));
    uint8_t *war_seen = calloc(region_count, sizeof(*war_seen));
    uint32_t *events_by_year = calloc((size_t)years, sizeof(*events_by_year));
    simcore_longterm_view_t view = { 0 };
    if (!world || !records || !regions || !wars || !sums || !war_seen || !events_by_year) {
        fprintf(stderr, "BLOCK: Speicher fuer das Szenario fehlt\n");
        free(events_by_year); free(war_seen); free(sums); free(wars); free(regions);
        free(records); simcore_destroy(world);
        return 1;
    }

    int64_t started = now_ns();
    uint32_t war_count = 0;
    simcore_result_t status = simcore_longterm_run_regions_war(
        world, 0, years, SIMCORE_LONGTERM_ALL, &view, records, (uint32_t)years,
        regions, (uint32_t)region_count, wars, best_wars, &war_count);
    uint64_t elapsed = (uint64_t)(now_ns() - started);
    int trace_ok = status == SIMCORE_OK
        && view.years_run == (uint32_t)years
        && view.region_years == (uint32_t)region_count
        && view.module_years == (uint32_t)years * 4u
        && view.wars == war_count && view.wars > 0
        && records[years - 1].chain == view.trace_digest;
    int regions_ok = 1;
    for (size_t i = 0; i < region_count && regions_ok; ++i) {
        regions_ok = region_balance_ok_exact(&regions[i]);
    }
    for (uint32_t i = 0; i < war_count; ++i) {
        const simcore_longterm_war_record_t *w = &wars[i];
        if (w->year < 1 || w->year > years
            || w->strong_region < 1 || w->strong_region > SIMCORE_MAX_REGIONS
            || w->weak_region < 1 || w->weak_region > SIMCORE_MAX_REGIONS) {
            trace_ok = 0;
            continue;
        }
        if (w->strong_population_war >= 0 || w->weak_population_war >= 0
            || w->strong_food_damage >= 0 || w->weak_food_damage >= 0
            || w->strong_food_loot == 0 || w->weak_food_loot == 0) trace_ok = 0;
        size_t row = (size_t)(w->year - 1) * SIMCORE_MAX_REGIONS;
        war_seen[row + w->strong_region - 1] = 1u;
        war_seen[row + w->weak_region - 1] = 1u;
        sums[row + w->strong_region - 1].population += w->strong_population_war;
        sums[row + w->strong_region - 1].loot += w->strong_food_loot;
        sums[row + w->strong_region - 1].damage += w->strong_food_damage;
        sums[row + w->weak_region - 1].population += w->weak_population_war;
        sums[row + w->weak_region - 1].loot += w->weak_food_loot;
        sums[row + w->weak_region - 1].damage += w->weak_food_damage;
        events_by_year[w->year - 1] += 1u;
    }
    uint32_t war_years = 0;
    int years_ok = 1;
    for (int32_t i = 0; i < years; ++i) {
        if (events_by_year[i] != records[i].wars) {
            years_ok = 0;
        }
        if (records[i].wars > 0) war_years += 1u;
    }
    int ledger_ok = ledger_matches(regions, (uint32_t)region_count, sums);
    uint32_t unique_keys = 0, zero_keys = 0;
    for (size_t i = 0; i < region_count; ++i) {
        if (!war_seen[i]) continue;
        unique_keys += 1u;
        if (sums[i].population == 0 && sums[i].loot == 0 && sums[i].damage == 0) {
            zero_keys += 1u;
        }
    }

    pair_stat_t pairs[SIMCORE_MAX_REGIONS + 1u][SIMCORE_MAX_REGIONS + 1u];
    memset(pairs, 0, sizeof(pairs));
    for (uint32_t i = 0; i < war_count; ++i) {
        const simcore_longterm_war_record_t *w = &wars[i];
        uint32_t a = w->strong_region < w->weak_region ? w->strong_region : w->weak_region;
        uint32_t b = w->strong_region < w->weak_region ? w->weak_region : w->strong_region;
        pair_stat_t *p = &pairs[a][b];
        p->events += 1u;
        p->population += w->strong_population_war + w->weak_population_war;
        p->loot_positive += w->strong_food_loot > 0 ? w->strong_food_loot : 0;
        p->loot_positive += w->weak_food_loot > 0 ? w->weak_food_loot : 0;
        p->loot_negative += w->strong_food_loot < 0 ? w->strong_food_loot : 0;
        p->loot_negative += w->weak_food_loot < 0 ? w->weak_food_loot : 0;
        p->damage += w->strong_food_damage + w->weak_food_damage;
    }
    uint32_t pair_a = 0, pair_b = 0;
    pair_stat_t best = { 0 };
    for (uint32_t a = 1; a <= SIMCORE_MAX_REGIONS; ++a) {
        for (uint32_t b = a + 1u; b <= SIMCORE_MAX_REGIONS; ++b) {
            if (pairs[a][b].events > best.events) {
                best = pairs[a][b];
                pair_a = a;
                pair_b = b;
            }
        }
    }
    int wrote_trace = write_trace(records, (uint32_t)years);
    int wrote_war = write_war_rows(wars, war_count);
    uint32_t ledger_rows = write_war_ledger(regions, (uint32_t)region_count, sums, war_seen);
    uint32_t war_rows = war_count * 2u;
    int wrote_ledger = ledger_rows == unique_keys && ledger_rows > 0u;
    int wrote_report = write_report(wars, war_count, pair_a, pair_b, &best,
                                   best_seed, years, seeds,
                                   view.world_events, view.disasters, war_years,
                                   war_rows, unique_keys, ledger_rows,
                                   records[years - 1].chain);
    int ok = trace_ok && regions_ok && years_ok && ledger_ok
        && wrote_trace && wrote_war && wrote_ledger && wrote_report
        && war_years > 0u && pair_a > 0u && pair_b > 0u
        && war_rows == war_count * 2u && unique_keys == ledger_rows
        && zero_keys == 0u
        && best.population < 0 && best.loot_positive > 0 && best.loot_negative < 0
        && best.damage < 0;
    printf("Extrem-/Kriegsszenario: Seed %" PRIu64 ", %" PRId32 " Jahre, "
           "alle Module, %" PRIu32 " Kriege, %" PRIu32 " Weltlagen, %" PRIu32
           " Umweltlagen, %" PRIu32 " Kriegsjahre, Kette %016" PRIx64 "\n",
           best_seed, years, view.wars, view.world_events, view.disasters,
           war_years, records[years - 1].chain);
    printf("Staedte %" PRIu32 " gegen %" PRIu32 ": %" PRIu32 " Kriege, "
           "Bevoelkerungsverlust %d, Beute +%d/%d, Schaden %d\n",
           pair_a, pair_b, best.events, -best.population, best.loot_positive,
           best.loot_negative, -best.damage);
    printf("Zuordnung: %s, Jahresdeckung: %s, Regionsbilanz: %s, "
           "Ledger-Regel: %s\n",
           ledger_ok ? "PASS" : "FAIL", years_ok ? "PASS" : "FAIL",
           regions_ok ? "PASS" : "FAIL",
           unique_keys == ledger_rows ? "PASS" : "FAIL");
    printf("Stadtzeilen: %" PRIu32 " = 2 * %" PRIu32
           ", Stadt-Jahr-Schluessel: %" PRIu32
           ", Doppelstadtzeilen: %" PRIu32 ", Nullwirkungen: %" PRIu32 "\n",
           war_rows, war_count, unique_keys, war_rows - unique_keys, zero_keys);
    printf("Trace: %s (%d Zeilen), Kriegspaare: %s (%" PRIu32 " Zeilen), "
           "Kriegs-Ledger: %s (%" PRIu32 " Zeilen), Laufzeit %" PRIu64 " ms\n",
           g_lt_extreme_trace_path, years, g_lt_war_path, war_rows,
           g_lt_war_ledger_path, ledger_rows, elapsed / 1000000u);
    printf("ERGEBNIS: %s\n", ok ? "PASS" : "FAIL");
    free(events_by_year); free(war_seen); free(sums); free(wars); free(regions);
    free(records); simcore_destroy(world);
    return ok ? 0 : 1;
}
