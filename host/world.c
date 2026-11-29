/* Weltaufbau aus dem generierten Content. Keine Regel und keine Zahlen
   ausserhalb der Daten aus `content/`. */
#include "simcore.h"
#include "generated_content.h"
#include "world.h"

#include <stdio.h>

static simcore_world_t *build_mode(int include_all_recipes, int use_map) {
    simcore_world_t *world = NULL;
    if (simcore_create(&world) != SIMCORE_OK) return NULL;
    simcore_config_t config = {
        HOST_SEED, HOST_TICK_MINUTES, HOST_TICKS_PER_DAY,
        HOST_FOOD_PER_DAY_MILLI, HOST_FOOD_RESOURCE, HOST_RATION_MILLI,
        HOST_HUNGER_PER_DAY, HOST_REST_PER_DAY, HOST_EAT_THRESHOLD,
        HOST_REST_THRESHOLD
    };
    if (simcore_init(world, &config) != SIMCORE_OK) {
        fprintf(stderr, "BLOCK: simcore_init\n");
        simcore_destroy(world);
        return NULL;
    }
    if (use_map && simcore_enable_field_map(world) != SIMCORE_OK) {
        fprintf(stderr, "BLOCK: Regionkarte\n");
        simcore_destroy(world);
        return NULL;
    }
    for (size_t i = 0; i < HOST_RECIPE_COUNT; ++i) {
        const host_recipe_def_t *r = &HOST_RECIPES[i];
        if (!include_all_recipes && r->id == 13) continue;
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
   Kartenkoordinaten aus content/, der Kern stanzt Fußabdrücke und Gelände. */
simcore_world_t *host_build_world(void) {
    simcore_world_t *world = build_mode(1, 1);
    if (!world) return NULL;
    if (simcore_generate_terrain(world) != SIMCORE_OK) {
        fprintf(stderr, "BLOCK: Gelände\n");
        simcore_destroy(world);
        return NULL;
    }
    return world;
}

/* M3.2 zeigt einen gebauten Raum als echtes Kernobjekt. Der Weg kostet
einen Ast und belegt ein freies Feld; die S0-Aufstellung bleibt unberuehrt. */
simcore_world_t *host_build_world_m32(void) {
    simcore_world_t *world = build_mode(1, 0);
    if (!world) return NULL;
    simcore_command_t_payload room = {
        SIMCORE_CMD_BUILD_ROOM, 1, SIMCORE_ROOM_ROAD, 8, 0
    };
    if (simcore_dispatch(world, &room) != SIMCORE_OK) {
        fprintf(stderr, "BLOCK: room\n");
        simcore_destroy(world);
        return NULL;
    }
    return world;
}

/* M3.4: dieselbe Siedlung, vier Herstellungs- und ein Sammelrezept mehr
   sowie eine Schmiede als echte Stätte. Die Rezepte und ihre Materialposten
   kommen aus content/; der Host bucht nichts selbst. */
simcore_world_t *host_build_world_m34(void) {
    simcore_world_t *world = build_mode(0, 0);
    if (!world) return NULL;
    for (size_t i = 0; i < HOST_M34_RECIPE_COUNT; ++i) {
        const host_recipe_def_t *r = &HOST_M34_RECIPES[i];
        simcore_recipe_t recipe = {
            r->id, r->site_type, r->tool, r->input, r->input_amount,
            r->output, r->output_amount, r->domain, r->requires
        };
        if (simcore_define_recipe(world, &recipe) != SIMCORE_OK) {
            fprintf(stderr, "BLOCK: M3.4-Rezept\n");
            simcore_destroy(world);
            return NULL;
        }
    }
    for (size_t i = 0; i < HOST_M34_INPUT_COUNT; ++i) {
        const host_recipe_input_def_t *input = &HOST_M34_INPUTS[i];
        if (simcore_add_recipe_input(world, input->recipe, input->resource,
                                     input->amount) != SIMCORE_OK) {
            fprintf(stderr, "BLOCK: M3.4-Material\n");
            simcore_destroy(world);
            return NULL;
        }
    }
    simcore_command_t_payload forge = {
        SIMCORE_CMD_CREATE_SITE, HOST_M34_FORGE_SITE, SIMCORE_SITE_FORGE,
        HOST_M34_FORGE_X, HOST_M34_FORGE_Y
    };
    if (simcore_dispatch(world, &forge) != SIMCORE_OK) {
        fprintf(stderr, "BLOCK: M3.4-Schmiede\n");
        simcore_destroy(world);
        return NULL;
    }
    return world;
}
