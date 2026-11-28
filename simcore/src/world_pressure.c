#include "world_internal.h"
#include "world_regions.h"

#include <string.h>

/* Expansions- und Stagnationsdruck, Eroberung.

   Beides ist eine Lesart des vorhandenen Zustands: eigene Regionen, Garnisonen
   ringsum, Bürger und Tage. Es gibt keinen zweiten Zähler und keinen neuen
   Save-Block. Die Drücke beenden nichts; sie eskalieren wie der Vorrat. Auch
   die Eroberung der Heimat beendet nichts: hält eine Macht die Heimat, ist die
   Siedlung besetzt, und das Leben geht weiter. Das einzige Ende ist eine leere
   Siedlung ohne Bewohner. */

static int32_t region_owner(const simcore_world_t *world, uint32_t index) {
    return world->regions[index].faction;
}

/* Ring um die Heimat: welche Macht steht dort, wie stark insgesamt? */
static uint32_t home_ring(const simcore_world_t *world, int32_t *out_attacker) {
    const int32_t steps[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
    const simcore_region_t *home = &world->regions[world->home_region];
    uint32_t threat = 0;
    uint32_t best = 0;
    int32_t attacker = 0;
    for (int i = 0; i < 4; ++i) {
        int32_t col = home->col + steps[i][0];
        int32_t row = home->row + steps[i][1];
        if (col < 0 || row < 0 || col >= (int32_t)SIMCORE_REGION_COLS
            || row >= (int32_t)SIMCORE_REGION_ROWS) {
            continue;
        }
        const simcore_region_t *region =
            &world->regions[row * (int32_t)SIMCORE_REGION_COLS + col];
        if (!world_faction_is_civ(region->faction)) {
            continue;
        }
        uint32_t garrison = world_region_garrison(world, region);
        threat += garrison;
        if (garrison > best) {
            best = garrison;
            attacker = region->faction;
        }
    }
    if (out_attacker) {
        *out_attacker = attacker;
    }
    return threat;
}

/* Wer schließt den Ring? Nur eine Siedlung, die expandiert hat, kann überrannt
   werden: drei Teile Garnison gegen einen Teil Verteidigung. Ohne eigene
   Regionen greift niemand an — Expansion erzeugt den Druck, nicht der Start. */
int32_t world_home_attacker(const simcore_world_t *world) {
    if (!world || world->claim_count == 0
        || world->home_region >= SIMCORE_MAX_REGIONS) {
        return 0;
    }
    if (region_owner(world, world->home_region) != SIMCORE_FACTION_PLAYER) {
        return 0;
    }
    /* Eine leere Siedlung ist niemandem zu nehmen: Tod bleibt ein Zustand. */
    if (world->citizen_count == 0) {
        return 0;
    }
    int32_t attacker = 0;
    uint32_t threat = home_ring(world, &attacker);
    uint32_t defense = world->citizen_count + 2u * world->claim_count;
    if (defense == 0) {
        defense = 1;
    }
    if (threat < 3u * defense) {
        return 0;
    }
    return attacker;
}

simcore_result_t simcore_get_pressure(const simcore_world_t *world,
                                      simcore_pressure_view_t *out_view) {
    if (!out_view) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    memset(out_view, 0, sizeof(*out_view));

    int64_t day = world->ticks_per_day > 0 ? world->tick / world->ticks_per_day : 0;
    int32_t claims = (int32_t)world->claim_count;
    int32_t defense = (int32_t)world->citizen_count + 2 * claims;
    if (defense <= 0) {
        defense = 1;
    }

    int32_t threat = 0;
    int32_t open = 0;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        const simcore_region_t *region = &world->regions[i];
        if (region->faction == SIMCORE_FACTION_PLAYER) {
            continue;
        }
        if (!world_region_neighbour_of_player(world, region)) {
            continue;
        }
        open += 1;
        if (world_faction_is_civ(region->faction)) {
            threat += (int32_t)world_region_garrison(world, region);
        }
    }

    out_view->claims = claims;
    out_view->open_neighbours = open;
    out_view->threat = threat;
    out_view->defense = defense;
    out_view->supply_milli = (int64_t)claims * world->citizen_ration_milli;

    int64_t idle = day - 2 * (int64_t)claims;
    out_view->idle_days = idle > 0 ? (int32_t)idle : 0;

    /* Expansion: eigene Regionen bringen Garnisonen in Reichweite. */
    if (claims == 0) {
        out_view->expansion_level = 0;
    } else if ((int64_t)threat * 100 >= (int64_t)defense * 300) {
        out_view->expansion_level = 3;
    } else if ((int64_t)threat * 100 >= (int64_t)defense * 200) {
        out_view->expansion_level = 2;
    } else {
        out_view->expansion_level = 1;
    }

    /* Stagnation: erreichbares Land bleibt liegen, die Nachbarn rüsten auf. */
    if (open == 0) {
        out_view->stagnation_level = 0;
    } else if (out_view->idle_days >= 9) {
        out_view->stagnation_level = 3;
    } else if (out_view->idle_days >= 6) {
        out_view->stagnation_level = 2;
    } else if (out_view->idle_days >= 3) {
        out_view->stagnation_level = 1;
    } else {
        out_view->stagnation_level = 0;
    }
    return SIMCORE_OK;
}

simcore_result_t simcore_get_status(const simcore_world_t *world,
                                    simcore_status_view_t *out_view) {
    if (!out_view) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (world->home_region >= SIMCORE_MAX_REGIONS) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    out_view->faction = world->regions[world->home_region].faction;
    out_view->status = (out_view->faction == SIMCORE_FACTION_PLAYER)
        ? SIMCORE_STATUS_PLAYING
        : SIMCORE_STATUS_CONQUERED;
    /* Besatzung ist kein Spielende. Erst wenn niemand mehr lebt, ist die
       Sandbox zu Ende. */
    out_view->game_over = (world->citizen_count == 0) ? 1 : 0;
    return SIMCORE_OK;
}
