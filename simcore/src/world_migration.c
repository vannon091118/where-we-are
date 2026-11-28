#include "world_internal.h"

#include <string.h>

/* Zuwanderung und Vorratslage. Beides ist Regel des Kerns, nicht der Anzeige:
   wer ankommt, kostet eine Ration aus dem Lager; wer nichts mehr bekommt,
   verhungert und stirbt. Alles ganzzahlig und ohne Zufall, damit derselbe
   Zustand dieselbe Antwort gibt. */

/* Vorrat der Siedlung, ohne Schreibzugriff: die erste Vorratssite in Id-Reihenfolge. */
static int64_t store_food_readonly(const simcore_world_t *world) {
    if (!valid_resource(world->food_resource)) {
        return 0;
    }
    for (uint32_t i = 0; i < world->site_count; ++i) {
        if (world->sites[i].type_id == (uint32_t)SIMCORE_SITE_STORE_TENT) {
            return world->sites[i].lots[world->food_resource];
        }
    }
    return 0;
}

static uint32_t free_citizen_slots(const simcore_world_t *world) {
    if (world->citizen_count >= SIMCORE_MAX_CITIZENS) {
        return 0;
    }
    return SIMCORE_MAX_CITIZENS - world->citizen_count;
}

/* Was der Kern heute aufnehmen würde: freie Plätze und Vorrat begrenzen die
   Zahl, die Ration je Person ist der Preis. */
static uint32_t affordable_arrivals(const simcore_world_t *world) {
    if (world->citizen_ration_milli <= 0) {
        return 0;
    }
    uint32_t slots = free_citizen_slots(world);
    if (slots == 0) {
        return 0;
    }
    int64_t food = store_food_readonly(world);
    if (food <= 0) {
        return 0;
    }
    int64_t affordable = food / world->citizen_ration_milli;
    if (affordable <= 0) {
        return 0;
    }
    return (affordable < slots) ? (uint32_t)affordable : slots;
}

simcore_result_t simcore_plan_recruit(const simcore_world_t *world, uint32_t *out_possible,
                                      int64_t *out_ration_milli) {
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (out_possible) {
        *out_possible = affordable_arrivals(world);
    }
    if (out_ration_milli) {
        *out_ration_milli = world->citizen_ration_milli;
    }
    return SIMCORE_OK;
}

/* Zuwanderung: jede ankommende Person kostet eine Tagesration aus dem Lager und
   einen freien Platz. Ohne Lager gibt es keine Ankunft, ohne Vorrat auch nicht. */
simcore_result_t simcore_recruit(simcore_world_t *world, uint32_t requested,
                                 uint32_t *out_arrived) {
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (requested == 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (world->citizen_ration_milli <= 0 || !valid_resource(world->food_resource)) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_site_t *store = settlement_store(world);
    if (!store) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }
    if (free_citizen_slots(world) == 0) {
        return SIMCORE_ERR_CITIZEN_LIMIT;
    }
    uint32_t possible = affordable_arrivals(world);
    if (possible == 0) {
        return SIMCORE_ERR_INSUFFICIENT_RESOURCE;
    }
    uint32_t arrived = (requested < possible) ? requested : possible;

    /* Kennungen aufsteigend ab der höchsten vergebenen: dieselbe Ordnung wie
       beim Seeding, damit Save und Hash stabil bleiben. */
    uint32_t next_id = 1;
    for (uint32_t i = 0; i < world->citizen_count; ++i) {
        if (world->citizens[i].id >= next_id) {
            next_id = world->citizens[i].id + 1;
        }
    }
    uint32_t placed = 0;
    while (placed < arrived) {
        if (create_citizen(world, next_id + placed, 0, 800) != SIMCORE_OK) {
            break;
        }
        placed += 1;
    }
    if (placed == 0) {
        return SIMCORE_ERR_CITIZEN_LIMIT;
    }
    store->lots[world->food_resource] -= (int64_t)placed * world->citizen_ration_milli;
    world->arrivals += placed;
    if (out_arrived) {
        *out_arrived = placed;
    }
    return SIMCORE_OK;
}

/* Tote: wer den Hunger nicht mehr loswird, stirbt. Der Kern zählt die Toten und
   entfernt die Person; der Rest der Ordnung bleibt erhalten. */
void world_bury_dead(simcore_world_t *world) {
    uint32_t keep = 0;
    for (uint32_t i = 0; i < world->citizen_count; ++i) {
        if (world->citizens[i].hunger >= 1000) {
            if (world->selected_citizen == world->citizens[i].id) {
                world->selected_citizen = 0;
            }
            world->deaths += 1;
            continue;
        }
        if (keep != i) {
            world->citizens[keep] = world->citizens[i];
        }
        keep += 1;
    }
    if (keep != world->citizen_count) {
        memset(&world->citizens[keep], 0,
               (size_t)(world->citizen_count - keep) * sizeof(simcore_citizen_t));
        world->citizen_count = keep;
    }
}

/* Der Überfall tötet ohne Umweg über den Hunger: die Zahl fällt sofort und
   steht in derselben Bilanz wie jeder andere Tod. Genommen werden die zuletzt
   angekommenen Personen, damit die Reihenfolge festliegt. */
void world_kill_citizens(simcore_world_t *world, uint32_t count) {
    while (count > 0 && world->citizen_count > 0) {
        world->citizen_count -= 1;
        if (world->selected_citizen == world->citizens[world->citizen_count].id) {
            world->selected_citizen = 0;
        }
        world->deaths += 1;
        count -= 1;
    }
    if (world->archers > world->citizen_count) {
        world->archers = world->citizen_count;
    }
}

/* Vorratslage: vier Stufen vor dem Tod, abgeleitet aus Lager und Bedürfnissen.
   Die Stufe ist keine zweite Wahrheit, sondern eine Lesart derselben Zahlen. */
simcore_result_t simcore_get_provisions(const simcore_world_t *world,
                                        simcore_provisions_view_t *out_view) {
    if (!out_view) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    memset(out_view, 0, sizeof(*out_view));
    out_view->citizens = world->citizen_count;
    out_view->deaths = world->deaths;
    out_view->arrivals = world->arrivals;
    out_view->fed_milli = world->citizens_fed_milli;

    int64_t food = store_food_readonly(world);
    if (world->food_per_day_milli > 0) {
        int64_t missing = world->food_per_day_milli - food;
        out_view->missing_milli = (missing > 0) ? missing : 0;
    }

    uint32_t dying = 0;
    for (uint32_t i = 0; i < world->citizen_count; ++i) {
        int32_t hunger = world->citizens[i].hunger;
        if (hunger >= world->eat_threshold) {
            out_view->hungry += 1;
        }
        if (hunger >= 900) {
            out_view->critical += 1;
        }
        if (hunger >= 1000) {
            dying += 1;
        }
    }

    if (dying > 0) {
        out_view->level = 4;
    } else if (out_view->critical > 0) {
        out_view->level = 3;
    } else if (out_view->hungry > 0 || (food == 0 && out_view->missing_milli > 0)) {
        out_view->level = 2;
    } else if (out_view->missing_milli > 0) {
        out_view->level = 1;
    } else {
        out_view->level = 0;
    }
    return SIMCORE_OK;
}
