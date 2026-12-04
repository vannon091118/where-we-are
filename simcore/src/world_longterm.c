/* Langzeit-Welt: Jahresmodule auf der Regionsebene.

   Ziel sind 100 bis 10.000 Jahre, nicht 10.000 Ticks. Gerechnet werden
   Bevölkerungen, Besitz, Vorräte und Karawanen je Region; Individuen bleiben
   Sache des Tickpfads. Die Reihenfolge ist fest: Umwelt, NPC-Arbeit, Handel,
   Fraktionsereignisse. Jedes Jahr zieht seine Zahlen aus Seed und absolutem
   Jahr; es gibt keinen fortgeschriebenen Zufallsstrom und keinen Zyklus, den
   ein Spieler aus der Uhr ablesen könnte. Derselbe Plan ergibt dieselbe Welt.

   Der Besitz der Siedlung wird nie angetastet: Expansion bleibt der Befehl
   des Spielers. Regionen des Spielers verändern nur ihre Umwelt, nicht ihre
   Herrschaft und nicht ihre Siedlungszahl. */
#include "world_longterm_internal.h"
#include "world_regions.h"

#include <string.h>

void world_lt_clamp_population(simcore_region_t *region) {
    if (region->population < (uint32_t)LT_MIN_POP) {
        region->population = (uint32_t)LT_MIN_POP;
    }
    if (region->population > (uint32_t)LT_MAX_POP) {
        region->population = (uint32_t)LT_MAX_POP;
    }
}

void world_lt_add_resource(int32_t *value, int32_t delta) {
    int32_t next = *value + delta;
    if (next < LT_MIN_RES) {
        next = LT_MIN_RES;
    }
    if (next > LT_MAX_RES) {
        next = LT_MAX_RES;
    }
    *value = next;
}

/* Tragfähigkeit: Gelände und Nahrung wie in der Vorgeschichte, dazu die
   gewachsenen Siedlungen. Gekappt, damit 10.000 Jahre nicht ins Unendliche
   laufen. */
int32_t world_lt_capacity(const simcore_region_t *region) {
    int32_t capacity = world_terrain_capacity(region) + (int32_t)region->sites * 12;
    if (capacity < 40) {
        capacity = 40;
    }
    if (capacity > LT_MAX_CAP) {
        capacity = LT_MAX_CAP;
    }
    return capacity;
}

uint32_t world_lt_total_population(const simcore_world_t *world) {
    uint32_t total = 0;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        total += world->regions[i].population;
    }
    return total;
}

void world_lt_count_regions(const simcore_world_t *world,
                            uint32_t out[SIMCORE_FACTION_COUNT],
                            int32_t *out_dominant, uint32_t *out_alive) {
    for (int32_t faction = 0; faction < SIMCORE_FACTION_COUNT; ++faction) {
        out[faction] = 0;
    }
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        int32_t faction = world->regions[i].faction;
        if (faction >= 0 && faction < SIMCORE_FACTION_COUNT) {
            out[faction] += 1u;
        }
    }
    int32_t dominant = SIMCORE_FACTION_NEUTRAL;
    uint32_t most = 0;
    uint32_t alive = 0;
    for (int32_t faction = SIMCORE_FACTION_CROWN; faction <= SIMCORE_FACTION_MARCH; ++faction) {
        if (out[faction] > most) {
            most = out[faction];
            dominant = faction;
        }
        if (out[faction] > 0) {
            alive += 1u;
        }
    }
    if (out_dominant) {
        *out_dominant = dominant;
    }
    if (out_alive) {
        *out_alive = alive;
    }
}

/* Prüfsumme des Regionenzustands nach einem Jahr. Sie ist kein Ersatz für den
   SHA-256 des Saves, sondern der schnelle Nachweis, dass der Jahreslauf den
   Zustand wirklich angefasst hat. */
uint64_t world_lt_region_hash(const simcore_world_t *world) {
    uint64_t hash = UINT64_C(1469598103934665603);
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        const simcore_region_t *region = &world->regions[i];
        const uint32_t fields[] = {
            region->id, (uint32_t)region->faction, region->population,
            (uint32_t)region->wood, (uint32_t)region->stone, (uint32_t)region->ore,
            (uint32_t)region->food, (uint32_t)region->sites, region->garrison,
        };
        for (size_t field = 0; field < sizeof(fields) / sizeof(fields[0]); ++field) {
            hash = (hash ^ fields[field]) * UINT64_C(1099511628211);
        }
    }
    return hash;
}

static uint64_t lt_chain(uint64_t hash, uint64_t value) {
    return (hash ^ value) * UINT64_C(1099511628211);
}


static simcore_result_t longterm_run(simcore_world_t *world, int32_t start_year,
                                     int32_t years, uint32_t modules,
                                     simcore_longterm_view_t *out_view,
                                     simcore_longterm_record_t *records,
                                     uint32_t capacity,
                                     simcore_longterm_region_record_t *region_records,
                                     uint32_t region_capacity,
                                     simcore_longterm_war_record_t *war_records,
                                     uint32_t war_capacity,
                                     uint32_t *out_war_count,
                                     int war_exact) {
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (!out_view || start_year < 0 || years < 0
        || (int64_t)start_year + years > SIMCORE_LONGTERM_MAX_YEARS
        || (modules & ~(uint32_t)SIMCORE_LONGTERM_ALL) != 0u
        || (records && (uint32_t)years > capacity)
        || (region_records
            && (uint64_t)years * SIMCORE_MAX_REGIONS > region_capacity)) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    memset(out_view, 0, sizeof(*out_view));
    out_view->start_year = start_year;
    out_view->modules = modules;
    out_view->population_start = world_lt_total_population(world);

    uint64_t chain = UINT64_C(1469598103934665603);
    uint32_t last_wars = 0, last_conquests = 0, last_secessions = 0;
    uint32_t last_foundings = 0, last_settlements = 0, last_migrations = 0;
    uint32_t last_trades = 0, last_disasters = 0, last_extinctions = 0;
    uint32_t last_world_events = 0, last_war_loot = 0, last_war_damage = 0;
    uint32_t last_hungry_wars = 0;
    uint32_t war_count = 0;
    for (int32_t step = 0; step < years; ++step) {
        uint32_t year = (uint32_t)(start_year + step + 1);
        simcore_lt_state_t start[SIMCORE_MAX_REGIONS];
        simcore_lt_state_t before[SIMCORE_MAX_REGIONS];
        simcore_lt_state_t after[SIMCORE_MAX_REGIONS];
        simcore_lt_ledger_t ledger;
        memset(&ledger, 0, sizeof(ledger));
        world_lt_snapshot(world, start);

        if (modules & (uint32_t)SIMCORE_LONGTERM_ENVIRONMENT) {
            world_lt_snapshot(world, before);
            world_lt_world_events(world, year, out_view);
            world_lt_snapshot(world, after);
            world_lt_ledger_phase(&ledger, before, after,
                                  SIMCORE_LONGTERM_CAUSE_WORLD_EVENT);
            world_lt_snapshot(world, before);
            world_lt_weather(world, year);
            world_lt_snapshot(world, after);
            world_lt_ledger_phase(&ledger, before, after,
                                  SIMCORE_LONGTERM_CAUSE_WEATHER);
            world_lt_snapshot(world, before);
            world_lt_disaster(world, year, out_view);
            world_lt_snapshot(world, after);
            world_lt_ledger_phase(&ledger, before, after,
                                  SIMCORE_LONGTERM_CAUSE_DISASTER);
        }
        if (modules & (uint32_t)SIMCORE_LONGTERM_NPC_ACTIONS) {
            world_lt_npc_actions(world, year, out_view, &ledger);
        }
        if (modules & (uint32_t)SIMCORE_LONGTERM_CARAVANS) {
            world_lt_snapshot(world, before);
            world_lt_caravans(world, year, out_view);
            world_lt_snapshot(world, after);
            world_lt_ledger_phase(&ledger, before, after,
                                  SIMCORE_LONGTERM_CAUSE_TRADE);
        }
        if (modules & (uint32_t)SIMCORE_LONGTERM_FACTION_EVENTS) {
            world_lt_faction_events(world, year, out_view, &ledger,
                                    war_records, war_capacity, &war_count,
                                    war_exact);
        }

        /* Die Garnison ist aus der Bevölkerung abgeleitet und kein eigener
           Ledger-Posten. Ohne Modul bleibt sie unangetastet. */
        if (modules != 0u) {
            for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
                simcore_region_t *region = &world->regions[i];
                region->garrison = 3u + region->population / 60u;
                if (region->garrison > 12u) {
                    region->garrison = 12u;
                }
            }
        }
        world_lt_snapshot(world, after);

        simcore_longterm_record_t record;
        memset(&record, 0, sizeof(record));
        record.year = (int32_t)year;
        record.population = world_lt_total_population(world);
        world_lt_count_regions(world, out_view->regions, &record.dominant,
                               &record.factions_alive);
        record.wars = out_view->wars - last_wars;
        record.conquests = out_view->conquests - last_conquests;
        record.secessions = out_view->secessions - last_secessions;
        record.foundings = out_view->foundings - last_foundings;
        record.settlements = out_view->settlements - last_settlements;
        record.migrations = out_view->migrations - last_migrations;
        record.trades = out_view->trades - last_trades;
        record.disasters = out_view->disasters - last_disasters;
        record.extinctions = out_view->extinctions - last_extinctions;
        record.world_events = out_view->world_events - last_world_events;
        record.war_loot = out_view->war_loot - last_war_loot;
        record.war_damage = out_view->war_damage - last_war_damage;
        record.hungry_wars = out_view->hungry_wars - last_hungry_wars;
        record.region_hash = world_lt_region_hash(world);

        uint64_t hash = chain;
        hash = lt_chain(hash, (uint64_t)(uint32_t)record.year);
        hash = lt_chain(hash, record.population);
        hash = lt_chain(hash, (uint64_t)(uint32_t)record.dominant);
        hash = lt_chain(hash, record.factions_alive);
        hash = lt_chain(hash, record.wars);
        hash = lt_chain(hash, record.conquests);
        hash = lt_chain(hash, record.secessions);
        hash = lt_chain(hash, record.foundings);
        hash = lt_chain(hash, record.settlements);
        hash = lt_chain(hash, record.migrations);
        hash = lt_chain(hash, record.trades);
        hash = lt_chain(hash, record.disasters);
        hash = lt_chain(hash, record.extinctions);
        hash = lt_chain(hash, record.world_events);
        hash = lt_chain(hash, record.war_loot);
        hash = lt_chain(hash, record.war_damage);
        hash = lt_chain(hash, record.hungry_wars);
        hash = lt_chain(hash, record.region_hash);
        record.chain = hash;
        chain = hash;
        if (records) {
            records[step] = record;
        }
        if (region_records) {
            for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
                size_t row = (size_t)step * SIMCORE_MAX_REGIONS + i;
                world_lt_write_region_record(&region_records[row],
                                             (int32_t)year, i, world->regions[i].id,
                                             &start[i], &after[i], &ledger);
            }
        }

        last_wars = out_view->wars;
        last_conquests = out_view->conquests;
        last_secessions = out_view->secessions;
        last_foundings = out_view->foundings;
        last_settlements = out_view->settlements;
        last_migrations = out_view->migrations;
        last_trades = out_view->trades;
        last_disasters = out_view->disasters;
        last_extinctions = out_view->extinctions;
        last_world_events = out_view->world_events;
        last_war_loot = out_view->war_loot;
        last_war_damage = out_view->war_damage;
        last_hungry_wars = out_view->hungry_wars;
    }

    out_view->years_run = (uint32_t)years;
    out_view->region_years = (uint32_t)years * (uint32_t)SIMCORE_MAX_REGIONS;
    uint32_t active = 0;
    for (uint32_t bit = 1u; bit <= (uint32_t)SIMCORE_LONGTERM_ALL; bit <<= 1) {
        if (modules & bit) {
            active += 1u;
        }
    }
    out_view->module_years = (uint32_t)years * active;
    out_view->trace_digest = chain;
    out_view->end_year = start_year + years; world->year = out_view->end_year;
    out_view->population_end = world_lt_total_population(world);
    world_lt_count_regions(world, out_view->regions, &out_view->dominant,
                           &out_view->factions_alive);
    if (out_war_count) {
        *out_war_count = war_count;
    }
    if (war_records && war_count != out_view->wars) {
        return SIMCORE_ERR_OVERFLOW;
    }
    return SIMCORE_OK;
}

simcore_result_t simcore_longterm_run(simcore_world_t *world, int32_t start_year,
                                      int32_t years, uint32_t modules,
                                      simcore_longterm_view_t *out_view) {
    return longterm_run(world, start_year, years, modules, out_view, NULL, 0u,
                        NULL, 0u, NULL, 0u, NULL, 0);
}

simcore_result_t simcore_longterm_run_traced(simcore_world_t *world, int32_t start_year,
                                             int32_t years, uint32_t modules,
                                             simcore_longterm_view_t *out_view,
                                             simcore_longterm_record_t *out_records,
                                             uint32_t capacity) {
    return longterm_run(world, start_year, years, modules, out_view, out_records, capacity,
                        NULL, 0u, NULL, 0u, NULL, 0);
}

simcore_result_t simcore_longterm_run_regions(simcore_world_t *world, int32_t start_year,
                                              int32_t years, uint32_t modules,
                                              simcore_longterm_view_t *out_view,
                                              simcore_longterm_record_t *out_records,
                                              uint32_t record_capacity,
                                              simcore_longterm_region_record_t *out_regions,
                                              uint32_t region_capacity) {
    if (!out_regions) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    return longterm_run(world, start_year, years, modules, out_view, out_records,
                        record_capacity, out_regions, region_capacity, NULL, 0u, NULL, 0);
}

simcore_result_t simcore_longterm_run_regions_war(
    simcore_world_t *world, int32_t start_year, int32_t years, uint32_t modules,
    simcore_longterm_view_t *out_view,
    simcore_longterm_record_t *out_records, uint32_t record_capacity,
    simcore_longterm_region_record_t *out_regions, uint32_t region_capacity,
    simcore_longterm_war_record_t *out_wars, uint32_t war_capacity,
    uint32_t *out_war_count) {
    if (!out_regions || !out_wars) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    return longterm_run(world, start_year, years, modules, out_view, out_records,
                        record_capacity, out_regions, region_capacity,
                        out_wars, war_capacity, out_war_count, 1);
}
