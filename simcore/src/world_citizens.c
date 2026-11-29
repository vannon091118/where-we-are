#include "world_internal.h"

#include <string.h>

/* Bürger: Bedürfnisse steigen mit der Zeit, die Handlung folgt aus dem Zustand.
   Alles ganzzahlig und in fester Reihenfolge, damit der Hash stabil bleibt. */

simcore_citizen_t *find_citizen(simcore_world_t *world, uint32_t id) {
    for (uint32_t i = 0; i < world->citizen_count; ++i) {
        if (world->citizens[i].id == id) {
            return &world->citizens[i];
        }
    }
    return NULL;
}

simcore_result_t create_citizen(simcore_world_t *world, uint32_t id, int32_t hunger, int32_t rest) {
    if (id == 0 || hunger < 0 || hunger > 1000 || rest < 0 || rest > 1000) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    /* Ohne konfigurierte Bedürfnisse gäbe es keine Regel: dann auch keine Bürger. */
    if (world->hunger_per_day <= 0 || world->citizen_ration_milli <= 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (find_citizen(world, id)) {
        return SIMCORE_ERR_SITE_EXISTS;
    }
    if (world->citizen_count >= SIMCORE_MAX_CITIZENS) {
        return SIMCORE_ERR_SITE_LIMIT;
    }

    /* Nach Id einsortiert, damit Save, Hash und Iteration dieselbe Ordnung haben. */
    uint32_t insert_at = 0;
    while (insert_at < world->citizen_count && world->citizens[insert_at].id < id) {
        ++insert_at;
    }
    if (insert_at < world->citizen_count) {
        memmove(
            &world->citizens[insert_at + 1],
            &world->citizens[insert_at],
            (size_t)(world->citizen_count - insert_at) * sizeof(simcore_citizen_t)
        );
    }
    simcore_citizen_t *citizen = &world->citizens[insert_at];
    memset(citizen, 0, sizeof(*citizen));
    citizen->id = id;
    citizen->hunger = hunger;
    citizen->rest = rest;
    citizen->action = SIMCORE_CITIZEN_WORK;
    /* Physische Startwerte (M0): ein erwachsener Bürger kann etwa sein
       eigenes Körpergewicht bewegen, hat volle Ausdauer und keine Ermüdung.
       Diese Werte sind Startwerte und werden durch M1/M2 verfeinert. */
    citizen->strength_milli = 100000;
    citizen->stamina_milli = 100000;
    citizen->fatigue_milli = 0;
    world->citizen_count += 1;
    return SIMCORE_OK;
}

/* Vorratssite, die die Mahlzeit zahlt: die erste Vorratssite in Id-Reihenfolge. */
simcore_site_t *settlement_store(simcore_world_t *world) {
    for (uint32_t i = 0; i < world->site_count; ++i) {
        if (world->sites[i].type_id == (uint32_t)SIMCORE_SITE_STORE_TENT) {
            return &world->sites[i];
        }
    }
    return NULL;
}

/* Sammelstätten, an denen Arbeit am Ort möglich ist. Ein Lager oder eine
   Feuerstelle ist kein Arbeitsplatz: dort wird nichts gewonnen. */
static int site_offers_work(const simcore_site_t *site) {
    switch (site->type_id) {
    case SIMCORE_SITE_TREE:
    case SIMCORE_SITE_BUSH:
    case SIMCORE_SITE_STONE_SCATTER:
    case SIMCORE_SITE_ORE_NODE:
    case SIMCORE_SITE_COAL_NODE:
        return 1;
    default:
        return 0;
    }
}

/* Was die Stätte hergibt: die erste Ressource mit Tagesertrag, sonst die erste
   mit Bestand. Feste Reihenfolge, damit derselbe Zustand denselben Ertrag gibt. */
int primary_resource(const simcore_site_t *site) {
    for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
        if (site->yield_amount[resource] > 0) {
            return resource;
        }
    }
    for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
        if (site->lots[resource] > 0) {
            return resource;
        }
    }
    return -1;
}

/* Eine Ladung je abgeschlossenem Zyklus: von der Stätte ins Lager, einmal
   gebucht. Ohne Lager oder ohne Bestand bewegt sich nichts. */
static void deliver_work(simcore_world_t *world, simcore_citizen_t *citizen) {
    if (citizen->workplace == 0) {
        return;
    }
    simcore_site_t *site = find_site(world, citizen->workplace);
    if (!site || !site_offers_work(site)) {
        return;
    }
    int resource = primary_resource(site);
    if (resource < 0 || site->lots[resource] <= 0) {
        return;
    }
    simcore_site_t *store = settlement_store(world);
    if (!store || store == site) {
        return;
    }
    int64_t amount = site->lots[resource] < CITIZEN_WORK_YIELD
        ? site->lots[resource] : CITIZEN_WORK_YIELD;
    if (store->lots[resource] > INT64_MAX - amount) {
        return;
    }
    site->lots[resource] -= amount;
    store->lots[resource] += amount;
}

simcore_result_t assign_workplace(simcore_world_t *world, uint32_t citizen_id, uint32_t site_id) {
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (citizen_id == 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_citizen_t *citizen = find_citizen(world, citizen_id);
    if (!citizen) {
        return SIMCORE_ERR_CITIZEN_NOT_FOUND;
    }
    if (site_id == 0) {
        citizen->workplace = 0;
        return SIMCORE_OK;
    }
    const simcore_site_t *site = find_site_const(world, site_id);
    if (!site) {
        return SIMCORE_ERR_SITE_NOT_FOUND;
    }
    if (!site_offers_work(site)) {
        return SIMCORE_ERR_NO_WORKPLACE;
    }
    citizen->workplace = site_id;
    return SIMCORE_OK;
}

simcore_result_t simcore_assign_workplace(simcore_world_t *world, uint32_t citizen_id,
                                          uint32_t site_id) {
    return assign_workplace(world, citizen_id, site_id);
}

simcore_result_t simcore_select_citizen(simcore_world_t *world, uint32_t citizen_id) {
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (citizen_id == 0) {
        world->selected_citizen = 0;
        return SIMCORE_OK;
    }
    if (!find_citizen(world, citizen_id)) {
        return SIMCORE_ERR_CITIZEN_NOT_FOUND;
    }
    world->selected_citizen = citizen_id;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_selected_citizen(const simcore_world_t *world, uint32_t *out_id) {
    if (!out_id) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    *out_id = world->selected_citizen;
    return SIMCORE_OK;
}

/* Mahlzeit: hungrige Bürger essen mehr als satte. Der Preis folgt der Menge. */
static void take_meal(simcore_world_t *world, simcore_citizen_t *citizen) {
    int32_t bites = 1 + citizen->hunger / 1000;
    int64_t cost = (int64_t)bites * world->citizen_ration_milli;
    simcore_site_t *store = settlement_store(world);
    int food = world->food_resource;

    if (store && valid_resource(food) && store->lots[food] >= cost) {
        store->lots[food] -= cost;
        world->citizens_fed_milli += cost;
        int32_t relief = bites * 1000;
        citizen->hunger = (citizen->hunger > relief) ? citizen->hunger - relief : 0;
        citizen->action = (citizen->rest <= world->rest_threshold)
            ? SIMCORE_CITIZEN_TO_REST : SIMCORE_CITIZEN_WORK;
        citizen->ticks_left = CITIZEN_TRAVEL_TICKS;
        return;
    }

    /* Kein Vorrat: der Bürger bleibt hungrig und meldet sich später wieder. */
    citizen->action = SIMCORE_CITIZEN_BLOCKED;
    citizen->ticks_left = CITIZEN_BLOCKED_TICKS;
}

static void step_citizen(simcore_world_t *world, simcore_citizen_t *citizen) {
    /* Bedürfnisse wachsen exakt, ohne Rundungsverlust und ohne Schleife:
       Quotient und Rest kennt die Welt seit init/load. Der Rest wird addiert,
       ein Vergleich entscheidet über den einen zusätzlichen Schritt. */
    uint32_t ticks_per_day = (uint32_t)world->ticks_per_day;
    uint32_t hunger_steps = world->hunger_steps;
    citizen->accum_hunger += world->hunger_remainder;
    if (citizen->accum_hunger >= ticks_per_day) {
        citizen->accum_hunger -= ticks_per_day;
        hunger_steps += 1;
    }
    if (hunger_steps > 0 && citizen->hunger < 1000) {
        citizen->hunger += (int32_t)hunger_steps;
        if (citizen->hunger > 1000) {
            citizen->hunger = 1000;
        }
    }
    uint32_t rest_steps = world->rest_steps;
    citizen->accum_rest += world->rest_remainder;
    if (citizen->accum_rest >= ticks_per_day) {
        citizen->accum_rest -= ticks_per_day;
        rest_steps += 1;
    }
    if (rest_steps > 0) {
        citizen->rest -= (int32_t)(rest_steps > (uint32_t)citizen->rest
            ? (uint32_t)citizen->rest : rest_steps);
    }

    switch (citizen->action) {
    case SIMCORE_CITIZEN_WORK: {
        /* Jeder Arbeitstakt mehrt den Wissenspool der Domäne: Wissen entsteht
           aus Tätigkeit, nicht aus einem Knopf. */
        world_practice_tick(world, citizen);
        /* Hungrige arbeiten langsamer: halber Fortschritt je Tick. */
        citizen->work_progress += (citizen->hunger >= world->eat_threshold) ? 1 : 2;
        if (citizen->work_progress >= CITIZEN_WORK_CYCLE) {
            citizen->work_progress = 0;
            citizen->work_cycles += 1;
            /* Geleistete Arbeit mehrt das Können der Domäne, in der sie fiel. */
            world_skill_grow(world, world_practice_domain(world, citizen));
            if (citizen->recipe != 0) {
                world_run_recipe(world, citizen);
            } else {
                deliver_work(world, citizen);
            }
        }
        if (citizen->ticks_left > 0) {
            citizen->ticks_left -= 1;
            break;
        }
        if (citizen->hunger >= world->eat_threshold) {
            citizen->action = SIMCORE_CITIZEN_TO_FOOD;
            citizen->ticks_left = CITIZEN_TRAVEL_TICKS;
        } else if (citizen->rest <= world->rest_threshold) {
            citizen->action = SIMCORE_CITIZEN_TO_REST;
            citizen->ticks_left = CITIZEN_TRAVEL_TICKS;
        }
        break;
    }
    case SIMCORE_CITIZEN_TO_FOOD:
        citizen->ticks_left -= 1;
        if (citizen->ticks_left <= 0) {
            citizen->action = SIMCORE_CITIZEN_EATING;
            citizen->ticks_left = CITIZEN_EAT_TICKS;
        }
        break;
    case SIMCORE_CITIZEN_EATING:
        citizen->ticks_left -= 1;
        if (citizen->ticks_left <= 0) {
            take_meal(world, citizen);
        }
        break;
    case SIMCORE_CITIZEN_BLOCKED:
        citizen->ticks_left -= 1;
        if (citizen->ticks_left <= 0) {
            citizen->action = SIMCORE_CITIZEN_WORK;
            citizen->ticks_left = CITIZEN_BLOCKED_TICKS * 2;
        }
        break;
    case SIMCORE_CITIZEN_TO_REST:
        citizen->ticks_left -= 1;
        if (citizen->ticks_left <= 0) {
            int32_t deficit = 1000 - citizen->rest;
            citizen->action = SIMCORE_CITIZEN_RESTING;
            citizen->ticks_left = CITIZEN_REST_BASE_TICKS + deficit / 200;
        }
        break;
    case SIMCORE_CITIZEN_RESTING:
        citizen->rest += CITIZEN_REST_PER_TICK;
        if (citizen->rest > 1000) {
            citizen->rest = 1000;
        }
        citizen->ticks_left -= 1;
        if (citizen->ticks_left <= 0) {
            citizen->action = SIMCORE_CITIZEN_WORK;
        }
        break;
    default:
        citizen->action = SIMCORE_CITIZEN_WORK;
        break;
    }
}

void world_step_citizens(simcore_world_t *world) {
    for (uint32_t i = 0; i < world->citizen_count; ++i) {
        step_citizen(world, &world->citizens[i]);
    }
}

simcore_result_t simcore_get_citizen_count(const simcore_world_t *world, uint32_t *out_count) {
    if (!out_count) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    *out_count = world->citizen_count;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_citizen(
    const simcore_world_t *world,
    uint32_t index,
    simcore_citizen_view_t *out_view
) {
    if (!out_view) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (index >= world->citizen_count) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    const simcore_citizen_t *citizen = &world->citizens[index];
    out_view->id = citizen->id;
    out_view->hunger = citizen->hunger;
    out_view->rest = citizen->rest;
    out_view->action = citizen->action;
    out_view->ticks_left = citizen->ticks_left;
    out_view->work_progress = citizen->work_progress;
    out_view->work_cycles = citizen->work_cycles;
    out_view->workplace = citizen->workplace;
    out_view->work_recipe = citizen->recipe;
    out_view->strength_milli = citizen->strength_milli;
    out_view->stamina_milli = citizen->stamina_milli;
    out_view->fatigue_milli = citizen->fatigue_milli;
    return SIMCORE_OK;
}
