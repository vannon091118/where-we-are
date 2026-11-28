/* Ausgleich der Mächte und die Abfragen der Vorgeschichte.

   Nach den Jahren wird die Karte ins Gleichgewicht gebracht: keine Macht
   verschwindet, keine schluckt alles. Danach sucht die Siedlung ihren Platz.
   Getrennt von `world_history.c`, damit beide Dateien lesbar bleiben. */
#include "world_internal.h"
#include "world_regions.h"

/* Schwächste Region eines Volkes — der Rand, den ein Reich zuerst verliert. */
static int32_t weakest_region_of(const simcore_world_t *world, int32_t faction) {
    int32_t pick = -1;
    uint32_t weakest = UINT32_MAX;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        const simcore_region_t *region = &world->regions[i];
        if (region->faction != faction) {
            continue;
        }
        if (region->population < weakest) {
            weakest = region->population;
            pick = (int32_t)i;
        }
    }
    return pick;
}

/* Ausgleich nach den Jahren: kein Volk verschwindet, keines schluckt die Karte.
   So startet der Spieler in einer Welt, in der alle Mächte noch eine Chance
   haben — die Ausgangslage ist gespielt, nicht gewürfelt. */
void world_balance_powers(simcore_world_t *world) {
    static const int32_t civs[3] = { SIMCORE_FACTION_CROWN, SIMCORE_FACTION_HAVEN, SIMCORE_FACTION_MARCH };
    for (uint32_t c = 0; c < 3u; ++c) {
        /* Jede Macht behält mindestens zwei Regionen, sonst wäre die
           Ausgangslage für eine davon schon entschieden. */
        while (world_civ_region_count(world, civs[c]) < 2u) {
            int32_t pick = -1;
            uint32_t weakest = UINT32_MAX;
            for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
                const simcore_region_t *region = &world->regions[i];
                if (world_faction_is_civ(region->faction) || region->faction == SIMCORE_FACTION_PLAYER) {
                    continue;
                }
                if (region->population < weakest) {
                    weakest = region->population;
                    pick = (int32_t)i;
                }
            }
            if (pick < 0) {
                /* Kein freies Land mehr: das größte Reich tritt eine Randregion ab. */
                int32_t biggest = -1;
                uint32_t most = 2u;
                for (uint32_t k = 0; k < 3u; ++k) {
                    uint32_t held_other = world_civ_region_count(world, civs[k]);
                    if (civs[k] != civs[c] && held_other > most) {
                        most = held_other;
                        biggest = civs[k];
                    }
                }
                if (biggest < 0) {
                    break;
                }
                pick = weakest_region_of(world, biggest);
                if (pick < 0) {
                    break;
                }
            }
            simcore_region_t *region = &world->regions[pick];
            region->faction = civs[c];
            if (region->population < 60u) {
                region->population = 60u;
            }
            if (region->sites == 0u) {
                region->sites = 1u;
            }
            world_history_push(world, (int32_t)SIMCORE_HISTORY_YEARS, SIMCORE_HISTORY_SECESSION,
                (int32_t)region->id, civs[c]);
        }
    }

    /* Zu groß geworden: die schwächste Randregion fällt ab und bleibt frei. */
    for (uint32_t c = 0; c < 3u; ++c) {
        while (world_civ_region_count(world, civs[c]) > 6u) {
            int32_t pick = -1;
            uint32_t weakest = UINT32_MAX;
            for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
                simcore_region_t *region = &world->regions[i];
                if (region->faction != civs[c]) {
                    continue;
                }
                if (region->population < weakest) {
                    weakest = region->population;
                    pick = (int32_t)i;
                }
            }
            if (pick < 0) {
                break;
            }
            world->regions[pick].faction = SIMCORE_FACTION_NEUTRAL;
            world_history_push(world, (int32_t)SIMCORE_HISTORY_YEARS, SIMCORE_HISTORY_SECESSION,
                (int32_t)world->regions[pick].id, SIMCORE_FACTION_NEUTRAL);
        }
    }
}

/* Wo der Spieler anfängt: freies Land, das an mehrere Mächte grenzt, damit
   Handel, Krieg und Expansion von Anfang an möglich sind. */
void world_choose_home(simcore_world_t *world) {
    int32_t best = -1;
    int32_t best_score = -1;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        simcore_region_t *region = &world->regions[i];
        if (region->faction != SIMCORE_FACTION_NEUTRAL) {
            continue;
        }
        int32_t powers = 0;
        int32_t seen[3] = { 0, 0, 0 };
        for (uint32_t j = 0; j < SIMCORE_MAX_REGIONS; ++j) {
            const simcore_region_t *other = &world->regions[j];
            if (!world_regions_adjacent(region, other) || !world_faction_is_civ(other->faction)) {
                continue;
            }
            int32_t slot = other->faction - SIMCORE_FACTION_CROWN;
            if (slot >= 0 && slot < 3 && !seen[slot]) {
                seen[slot] = 1;
                powers += 1;
            }
        }
        int32_t score = powers * 120 + world_region_wealth(region) + world_terrain_capacity(region) / 2;
        if (score > best_score) {
            best_score = score;
            best = (int32_t)i;
        }
    }
    if (best < 0) {
        /* Kein freies Land: die Siedlung entsteht an der schwächsten Grenze. */
        int32_t biggest = -1;
        uint32_t most = 0;
        for (uint32_t c = SIMCORE_FACTION_CROWN; c <= SIMCORE_FACTION_MARCH; ++c) {
            uint32_t held = world_civ_region_count(world, (int32_t)c);
            if (held > most) {
                most = held;
                biggest = (int32_t)c;
            }
        }
        best = weakest_region_of(world, biggest);
    }
    if (best < 0) {
        best = (int32_t)((SIMCORE_REGION_ROWS / 2) * SIMCORE_REGION_COLS + SIMCORE_REGION_COLS / 2);
    }
    simcore_region_t *home = &world->regions[best];
    home->faction = SIMCORE_FACTION_PLAYER;
    home->sites = 0u;
    world->home_region = (uint32_t)best;
    world->claim_count = 0;
    world_history_push(world, (int32_t)SIMCORE_HISTORY_YEARS, SIMCORE_HISTORY_ARRIVAL,
        (int32_t)home->id, SIMCORE_FACTION_PLAYER);
}

simcore_result_t simcore_get_history_year(const simcore_world_t *world, int32_t *out_year) {
    if (!out_year) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    *out_year = SIMCORE_HISTORY_YEARS;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_history_count(const simcore_world_t *world, uint32_t *out_count) {
    if (!out_count) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    *out_count = world->history_count;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_history(const simcore_world_t *world, uint32_t index, simcore_history_view_t *out_view) {
    if (!out_view) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (index >= world->history_count) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    out_view->year = world->history[index].year;
    out_view->kind = world->history[index].kind;
    out_view->region = world->history[index].region;
    out_view->faction = world->history[index].faction;
    return SIMCORE_OK;
}
