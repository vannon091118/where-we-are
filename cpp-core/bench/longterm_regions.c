/* Regionsspur: Bilanz und CSV. */
#include "longterm_bench.h"
#include <inttypes.h>
#include <stdio.h>

static int region_balance_impl(const simcore_longterm_region_record_t *row,
                               int check_bounds) {
    int64_t population = row->population_start;
    for (uint32_t cause = 0; cause < SIMCORE_LONGTERM_CAUSE_COUNT; ++cause) {
        population += row->population_cause[cause];
    }
    if (population != (int64_t)row->population_end) {
        return 0;
    }
    for (uint32_t resource = 0; resource < SIMCORE_LONGTERM_REGION_RESOURCES; ++resource) {
        int64_t amount = row->resources_start[resource];
        for (uint32_t cause = 0; cause < SIMCORE_LONGTERM_CAUSE_COUNT; ++cause) {
            amount += row->resources_cause[cause][resource];
        }
        if (amount != (int64_t)row->resources_end[resource]) {
            return 0;
        }
        if (check_bounds
            && (row->resources_end[resource] < LT_MIN_RES
                || row->resources_end[resource] > LT_MAX_RES)) {
            return 0;
        }
    }
    if (!check_bounds) {
        return 1;
    }
    return row->population_end >= LT_MIN_POP && row->population_end <= LT_MAX_POP
        && row->sites_end <= 4u && row->garrison_end >= 3u && row->garrison_end <= 12u;
}

int region_balance_ok(const simcore_longterm_region_record_t *row) {
    return region_balance_impl(row, 1);
}

int region_balance_ok_exact(const simcore_longterm_region_record_t *row) {
    return region_balance_impl(row, 0);
}

static void csv_causes(FILE *out, const int32_t *values, uint32_t count) {
    for (uint32_t i = 0; i < count; ++i) {
        fprintf(out, ",%d", values[i]);
    }
}

int write_region_csv(const simcore_longterm_region_record_t *rows,
                            uint32_t count) {
    FILE *out = fopen("artifacts/longterm-regions.csv", "w");
    if (!out) {
        return 0;
    }
    fprintf(out, "year,region,faction_start,faction_end,population_start,population_end,"
                 "food_start,food_end,wood_start,wood_end,stone_start,stone_end,"
                 "ore_start,ore_end,sites_start,sites_end,garrison_start,garrison_end,"
                 "pop_world_event,pop_weather,pop_disaster,pop_npc,pop_migration,pop_trade,"
                 "pop_war,pop_loot,pop_damage,"
                 "food_world_event,food_weather,food_disaster,food_npc,food_migration,food_trade,"
                 "food_war,food_loot,food_damage,"
                 "wood_world_event,wood_weather,wood_disaster,wood_npc,wood_migration,wood_trade,"
                 "wood_war,wood_loot,wood_damage,"
                 "stone_world_event,stone_weather,stone_disaster,stone_npc,stone_migration,stone_trade,"
                 "stone_war,stone_loot,stone_damage,"
                 "ore_world_event,ore_weather,ore_disaster,ore_npc,ore_migration,ore_trade,"
                 "ore_war,ore_loot,ore_damage\n");
    for (uint32_t i = 0; i < count; ++i) {
        const simcore_longterm_region_record_t *row = &rows[i];
        fprintf(out, "%d,%" PRIu32 ",%d,%d,%" PRIu32 ",%" PRIu32,
                row->year, row->region, row->faction_start, row->faction_end,
                row->population_start, row->population_end);
        for (uint32_t r = 0; r < SIMCORE_LONGTERM_REGION_RESOURCES; ++r) {
            fprintf(out, ",%d,%d",
                    row->resources_start[r], row->resources_end[r]);
        }
        fprintf(out, ",%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%" PRIu32,
                row->sites_start, row->sites_end,
                row->garrison_start, row->garrison_end);
        csv_causes(out, row->population_cause, SIMCORE_LONGTERM_CAUSE_COUNT);
        for (uint32_t r = 0; r < SIMCORE_LONGTERM_REGION_RESOURCES; ++r) {
            for (uint32_t cause = 0; cause < SIMCORE_LONGTERM_CAUSE_COUNT; ++cause) {
                fprintf(out, ",%d", row->resources_cause[cause][r]);
            }
        }
        fputc('\n', out);
    }
    fclose(out);
    return 1;
}
