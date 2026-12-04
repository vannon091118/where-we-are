/* Weltaufbau aus dem generierten Content. Keine Regel und keine Zahlen
   ausserhalb der Daten aus `content/`. */
#include "simcore.h"
#include "generated_content.h"
#include "world.h"

#include <stdbool.h>
#include <stdio.h>

/* use_map: die Stätte steht auf ihren Kartenkoordinaten der 128x80-Region
   (M4). Ohne use_map bleiben die Rasterkoordinaten der M3-Schale. */
/* Die Startbedingungen des Hosts an genau einer Stelle. */
bool host_world_config(simcore_config_t *out) {
    if (!out) return false;
    simcore_config_t config = {
        HOST_SEED, HOST_TICK_MINUTES, HOST_TICKS_PER_DAY,
        HOST_FOOD_PER_DAY_MILLI, HOST_FOOD_RESOURCE, HOST_RATION_MILLI,
        HOST_HUNGER_PER_DAY, HOST_REST_PER_DAY, HOST_EAT_THRESHOLD,
        HOST_REST_THRESHOLD
    };
    *out = config;
    return true;
}

static simcore_world_t *build(bool use_map) {
    simcore_world_t *world = NULL;
    simcore_config_t config;
    if (!host_world_config(&config)) return NULL;
    if (simcore_create(&world) != SIMCORE_OK) return NULL;
    if (simcore_init(world, &config) != SIMCORE_OK) {
        fprintf(stderr, "BLOCK: simcore_init\n");
        simcore_destroy(world);
        return NULL;
    }
    for (size_t i = 0; i < HOST_RECIPE_COUNT; ++i) {
        const host_recipe_def_t *r = &HOST_RECIPES[i];
        simcore_recipe_t recipe = {
            r->id, r->site_type, r->tool, r->input, r->input_amount,
            r->output, r->output_amount, r->domain, r->requires
        };
        if (simcore_define_recipe(world, &recipe) != SIMCORE_OK) {
            fprintf(stderr, "BLOCK: simcore_define_recipe\n");
            simcore_destroy(world);
            return NULL;
        }
    }
    for (size_t i = 0; i < HOST_RECIPE_INPUT_COUNT; ++i) {
        const host_recipe_input_def_t *input = &HOST_RECIPE_INPUTS[i];
        if (simcore_add_recipe_input(world, input->recipe, input->resource,
                                      input->amount) != SIMCORE_OK) {
            fprintf(stderr, "BLOCK: simcore_add_recipe_input\n");
            simcore_destroy(world);
            return NULL;
        }
    }
    for (size_t i = 0; i < HOST_DISCOVERY_COUNT; ++i) {
        const host_discovery_def_t *d = &HOST_DISCOVERIES[i];
        simcore_discovery_t discovery = {
            d->id, d->domain, d->threshold, d->half_saturation,
            d->requires, d->input, d->input_amount
        };
        if (simcore_define_discovery(world, &discovery) != SIMCORE_OK) {
            fprintf(stderr, "BLOCK: simcore_define_discovery\n");
            simcore_destroy(world);
            return NULL;
        }
    }
    for (size_t i = 0; i < HOST_RESOURCE_COUNT; ++i) {
        const host_resource_def_t *r = &HOST_RESOURCES[i];
        simcore_command_t_payload phys = {
            SIMCORE_CMD_DEFINE_RESOURCE, r->id,
            r->mass_milli, r->volume_milli, 0
        };
        if (simcore_dispatch(world, &phys) != SIMCORE_OK) {
            fprintf(stderr, "BLOCK: define resource\n");
            simcore_destroy(world);
            return NULL;
        }
    }
    for (size_t i = 0; i < HOST_SITE_COUNT; ++i) {
        const host_site_def_t *s = &HOST_SITES[i];
        simcore_command_t_payload create = {
            SIMCORE_CMD_CREATE_SITE, s->id, s->type,
            use_map ? HOST_SITE_MAP_X[i] : s->x,
            use_map ? HOST_SITE_MAP_Y[i] : s->y
        };
        if (simcore_dispatch(world, &create) != SIMCORE_OK) {
            fprintf(stderr, "BLOCK: create site\n");
            simcore_destroy(world);
            return NULL;
        }
        for (uint32_t j = 0; j < s->lot_count; ++j) {
            const host_lot_def_t *lot = &HOST_LOTS[s->lot_start + j];
            simcore_command_t_payload add = {
                SIMCORE_CMD_ADD_LOT, lot->site, lot->resource, lot->amount, 0
            };
            if (simcore_dispatch(world, &add) != SIMCORE_OK) {
                fprintf(stderr, "BLOCK: add lot\n");
                simcore_destroy(world);
                return NULL;
            }
        }
        for (uint32_t j = 0; j < s->yield_count; ++j) {
            const host_yield_def_t *yield = &HOST_YIELDS[s->yield_start + j];
            simcore_command_t_payload set = {
                SIMCORE_CMD_SET_SITE_YIELD, yield->site, yield->resource,
                yield->amount, yield->cap
            };
            if (simcore_dispatch(world, &set) != SIMCORE_OK) {
                fprintf(stderr, "BLOCK: site yield\n");
                simcore_destroy(world);
                return NULL;
            }
        }
    }
    for (size_t i = 0; i < HOST_CITIZEN_COUNT; ++i) {
        const host_citizen_def_t *c = &HOST_CITIZENS[i];
        simcore_command_t_payload citizen = {
            SIMCORE_CMD_CREATE_CITIZEN, c->id, c->hunger, c->rest, 0
        };
        if (simcore_dispatch(world, &citizen) != SIMCORE_OK) {
            fprintf(stderr, "BLOCK: citizen\n");
            simcore_destroy(world);
            return NULL;
        }
    }
    simcore_command_t_payload work = {
        SIMCORE_CMD_ASSIGN_WORK, HOST_WORK_CITIZEN, HOST_TREE_SITE, 0, 0
    };
    if (simcore_dispatch(world, &work) != SIMCORE_OK) {
        fprintf(stderr, "BLOCK: work\n");
        simcore_destroy(world);
        return NULL;
    }
    return world;
}

/* M4: dieselbe Siedlung auf der 128x80-Region. Die Stätten stehen auf ihren
   Kartenkoordinaten aus content/; der Kern stanzt Fußabdrücke und Gelände. */
simcore_world_t *host_build_world(void) {
    return build(true);
}

/* M3.2 zeigt einen gebauten Raum als echtes Kernobjekt. Der Weg kostet
einen Ast und belegt ein freies Feld; die S0-Aufstellung bleibt unberuehrt. */
simcore_world_t *host_build_world_m32(void) {
    simcore_world_t *world = build(false);
    if (!world) return NULL;
    simcore_command_t_payload room = {
        SIMCORE_CMD_BUILD_ROOM, 1, SIMCORE_ROOM_ROAD, 61, 38
    };
    if (simcore_dispatch(world, &room) != SIMCORE_OK) {
        fprintf(stderr, "BLOCK: room\n");
        simcore_destroy(world);
        return NULL;
    }
    return world;
}

/* M6: dieselbe Siedlung mit zwanzig Bürgern; die zusätzlichen Personen stehen
   ohne Arbeitsplatz an ihren Kern-Hauszellen. Der M5-Aufbau bleibt unberührt. */
simcore_world_t *host_build_world_m6(void) {
    simcore_world_t *world = build(true);
    if (!world) return NULL;
    for (uint32_t id = (uint32_t)HOST_CITIZEN_COUNT + 1; id <= 20; ++id) {
        simcore_command_t_payload citizen = {
            SIMCORE_CMD_CREATE_CITIZEN, id, 850, 900, 0
        };
        if (simcore_dispatch(world, &citizen) != SIMCORE_OK) {
            fprintf(stderr, "BLOCK: M6 citizen\n");
            simcore_destroy(world);
            return NULL;
        }
    }
    return world;
}
