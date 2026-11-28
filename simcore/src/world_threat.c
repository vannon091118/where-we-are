/* Der Überfall: ein Zug einer Fremdmacht auf dem Weg zur eigenen Region.

   Der Zug ist eine Lesart, kein zweiter Speicher. Start, Weg, Ankunftstag und
   Stärke folgen aus Karte, Seed und Tag; nur die Zahl der Wachen ist gesetzt
   und wandert in den Save. Die Auflösung tötet Bürger über dieselbe Bilanz wie
   der Hunger — der Tod bleibt damit stehen, auch nach dem Laden.

   Der Weg ist kein Suchen: erst Spalten, dann Zeilen. Damit ist der Zug bei
   gleichem Tag an derselben Stelle, auf jeder Maschine und in jedem Lauf. */
#include "world_internal.h"
#include "world_regions.h"

#include <string.h>

/* Abstand zweier Regionen in Schritten: die Zahl der Tage, die ein Zug braucht. */
static int32_t raid_distance(const simcore_world_t *world, int32_t from, int32_t to) {
    int32_t dc = world->regions[to].col - world->regions[from].col;
    int32_t dr = world->regions[to].row - world->regions[from].row;
    if (dc < 0) dc = -dc;
    if (dr < 0) dr = -dr;
    return dc + dr;
}

/* Start und Farbe des Zuges: die fernste Macht, die nicht die eigene ist.
   Gibt es keine, kommt der Zug aus der fernsten Region überhaupt. */
static void raid_endpoints(const simcore_world_t *world, int32_t *out_from, int32_t *out_faction) {
    int32_t target = (int32_t)world->home_region;
    int32_t best = -1;
    int32_t pick = -1;
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        if ((int32_t)i == target) continue;
        int32_t faction = world->regions[i].faction;
        if (faction == (int32_t)SIMCORE_FACTION_PLAYER
            || faction == (int32_t)SIMCORE_FACTION_NEUTRAL) {
            continue;
        }
        int32_t distance = raid_distance(world, (int32_t)i, target);
        if (distance > best) {
            best = distance;
            pick = (int32_t)i;
        }
    }
    if (pick < 0) {
        for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
            if ((int32_t)i == target) continue;
            int32_t distance = raid_distance(world, (int32_t)i, target);
            if (distance > best) {
                best = distance;
                pick = (int32_t)i;
            }
        }
    }
    *out_from = pick < 0 ? target : pick;
    *out_faction = pick < 0 ? (int32_t)SIMCORE_FACTION_CROWN : world->regions[pick].faction;
}

/* Wo der Zug nach so vielen Schritten steht. */
static int32_t raid_region_at(
    const simcore_world_t *world,
    int32_t from,
    int32_t target,
    int32_t steps
) {
    int32_t col = world->regions[from].col;
    int32_t row = world->regions[from].row;
    int32_t want_col = world->regions[target].col;
    int32_t want_row = world->regions[target].row;
    while (steps > 0 && col != want_col) {
        col += (want_col > col) ? 1 : -1;
        --steps;
    }
    while (steps > 0 && row != want_row) {
        row += (want_row > row) ? 1 : -1;
        --steps;
    }
    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        if (world->regions[i].col == col && world->regions[i].row == row) {
            return (int32_t)i;
        }
    }
    return from;
}

static int64_t threat_day(const simcore_world_t *world) {
    if (world->ticks_per_day <= 0) {
        return 0;
    }
    return world->tick / world->ticks_per_day;
}

/* Welle 0 ist der erste Überfall, jede weitere kommt stärker. */
static int32_t raid_strength(int32_t wave) {
    int32_t strength = SIMCORE_RAID_BASE_STRENGTH + wave * SIMCORE_RAID_GAIN;
    if (strength > SIMCORE_RAID_MAX_STRENGTH) {
        strength = SIMCORE_RAID_MAX_STRENGTH;
    }
    return strength;
}

simcore_result_t simcore_get_threat(
    const simcore_world_t *world,
    simcore_threat_view_t *out_view
) {
    if (!world || !out_view) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }

    memset(out_view, 0, sizeof(*out_view));
    int32_t from = 0;
    int32_t faction = 0;
    raid_endpoints(world, &from, &faction);
    int32_t target = (int32_t)world->home_region;
    int32_t distance = raid_distance(world, from, target);
    int64_t day = threat_day(world);

    int32_t wave = 0;
    if (day > (int64_t)SIMCORE_RAID_FIRST_DAY) {
        wave = (int32_t)((day - SIMCORE_RAID_FIRST_DAY) / SIMCORE_RAID_PERIOD_DAYS);
    }
    int64_t start = (int64_t)SIMCORE_RAID_FIRST_DAY
        + (int64_t)wave * SIMCORE_RAID_PERIOD_DAYS;
    int32_t strength = raid_strength(wave);
    int32_t archers = (int32_t)world->archers;
    if (archers > (int32_t)world->citizen_count) {
        archers = (int32_t)world->citizen_count;
    }
    int32_t defense = archers < strength ? archers : strength;

    /* Kennungen nach außen wie die Karte sie führt: eine Region ist ihre
       Nummer, nicht ihr Feldindex. */
    out_view->wave = wave + 1;
    out_view->faction = faction;
    out_view->from = from + 1;
    out_view->target = target + 1;
    out_view->distance = distance;
    out_view->strength = strength;
    out_view->archers = archers;
    out_view->losses = strength - defense;
    out_view->arrives_day = (int32_t)(start + distance);

    if (day < (int64_t)SIMCORE_RAID_FIRST_DAY || world->claim_count == 0) {
        /* Noch kein Zug unterwegs: die Macht steht an ihrem Rand und wird
           gesehen, bevor sie losgeht. Ein Zug zieht erst gegen eine Siedlung,
           die Land hält — ohne Anspruch gibt es nichts zu nehmen. */
        out_view->active = 0;
        out_view->state = SIMCORE_THREAT_NEUTRAL;
        out_view->region = from + 1;
        out_view->travelled = 0;
        return SIMCORE_OK;
    }

    int64_t travelled = day - start;
    if (travelled > distance) {
        travelled = distance;
    }
    out_view->active = 1;
    out_view->travelled = (int32_t)travelled;
    out_view->region = raid_region_at(world, from, target, (int32_t)travelled) + 1;
    if (travelled < distance) {
        out_view->state = SIMCORE_THREAT_MARCH;
    } else {
        out_view->state = (defense >= strength) ? SIMCORE_THREAT_HELD : SIMCORE_THREAT_ARRIVED;
    }
    return SIMCORE_OK;
}

/* Genau am Ankunftstag wird aufgelöst: danach steht die Zahl in der Bilanz und
   der Tag ist vorbei. Ein zweiter Aufruf am selben Tag ändert nichts, weil der
   Tag nicht mehr der Ankunftstag ist. */
void world_resolve_raid(simcore_world_t *world) {
    simcore_threat_view_t threat;
    if (simcore_get_threat(world, &threat) != SIMCORE_OK) {
        return;
    }
    if (!threat.active || threat.state == SIMCORE_THREAT_NEUTRAL) {
        return;
    }
    if (threat.travelled < threat.distance) {
        return;
    }
    if (threat_day(world) != (int64_t)threat.arrives_day) {
        return;
    }
    if (threat.losses > 0) {
        world_kill_citizens(world, (uint32_t)threat.losses);
    }
}

/* Wachen setzen. Wer Wache hält, steht nicht am Arbeitsplatz: der Kern löst so
   viele Bürger von ihrer Arbeit, wie neu dazukommen. Die Zahl selbst bleibt
   gesetzt und überlebt das Laden. */
simcore_result_t simcore_set_watch(simcore_world_t *world, uint32_t archers) {
    if (!world) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (archers > world->citizen_count) {
        return SIMCORE_ERR_CITIZEN_LIMIT;
    }
    uint32_t bound = world->archers;
    for (uint32_t i = world->citizen_count; i > 0 && bound < archers; --i) {
        simcore_citizen_t *citizen = &world->citizens[i - 1];
        if (citizen->workplace == 0 && citizen->recipe == 0) {
            continue;
        }
        citizen->workplace = 0;
        citizen->recipe = 0;
        ++bound;
    }
    world->archers = archers;
    return SIMCORE_OK;
}
