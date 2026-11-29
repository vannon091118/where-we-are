#include "world_internal.h"
#include "world_regions.h"

#include <stdlib.h>
#include <string.h>

/* Canonical fixed-width little-endian serialization helpers. */
void write_u32_le(uint8_t *out, uint32_t value) {
    out[0] = (uint8_t)value;
    out[1] = (uint8_t)(value >> 8);
    out[2] = (uint8_t)(value >> 16);
    out[3] = (uint8_t)(value >> 24);
}

void write_u16_le(uint8_t *out, uint16_t value) {
    out[0] = (uint8_t)(value & 0xffu);
    out[1] = (uint8_t)((value >> 8) & 0xffu);
}

uint16_t read_u16_le(const uint8_t *in) {
    return (uint16_t)((uint16_t)in[0] | ((uint16_t)in[1] << 8));
}

uint32_t read_u32_le(const uint8_t *in) {
    return (uint32_t)in[0]
        | ((uint32_t)in[1] << 8)
        | ((uint32_t)in[2] << 16)
        | ((uint32_t)in[3] << 24);
}

void write_u64_le(uint8_t *out, uint64_t value) {
    for (unsigned i = 0; i < 8; ++i) {
        out[i] = (uint8_t)(value >> (i * 8));
    }
}

uint64_t read_u64_le(const uint8_t *in) {
    uint64_t value = 0;
    for (unsigned i = 0; i < 8; ++i) {
        value |= (uint64_t)in[i] << (i * 8);
    }
    return value;
}

void write_i64_le(uint8_t *out, int64_t value) {
    write_u64_le(out, (uint64_t)value);
}

int64_t read_i64_le(const uint8_t *in) {
    uint64_t bits = read_u64_le(in);
    if (bits <= (uint64_t)INT64_MAX) {
        return (int64_t)bits;
    }
    return -1 - (int64_t)(UINT64_MAX - bits);
}

void write_i32_le(uint8_t *out, int32_t value) {
    write_u32_le(out, (uint32_t)value);
}

int32_t read_i32_le(const uint8_t *in) {
    uint32_t bits = read_u32_le(in);
    if (bits <= (uint32_t)INT32_MAX) {
        return (int32_t)bits;
    }
    return -1 - (int32_t)(UINT32_MAX - bits);
}

simcore_result_t require_world(const simcore_world_t *world) {
    if (!world) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (!world->initialized) {
        return SIMCORE_ERR_NOT_INITIALIZED;
    }
    return SIMCORE_OK;
}

simcore_site_t *find_site(simcore_world_t *world, uint32_t site_id) {
    for (uint32_t i = 0; i < world->site_count; ++i) {
        if (world->sites[i].id == site_id) {
            return &world->sites[i];
        }
    }
    return NULL;
}

const simcore_site_t *find_site_const(const simcore_world_t *world, uint32_t site_id) {
    for (uint32_t i = 0; i < world->site_count; ++i) {
        if (world->sites[i].id == site_id) {
            return &world->sites[i];
        }
    }
    return NULL;
}

int valid_resource(int64_t resource_id) {
    return resource_id >= 0 && resource_id < SIMCORE_RES_COUNT;
}


/* Lifecycle */
simcore_result_t simcore_create(simcore_world_t **out_world) {
    if (!out_world) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    *out_world = NULL;
    simcore_world_t *world = (simcore_world_t *)calloc(1, sizeof(*world));
    if (!world) {
        return SIMCORE_ERR_OUT_OF_MEMORY;
    }

    *out_world = world;
    return SIMCORE_OK;
}

simcore_result_t simcore_destroy(simcore_world_t *world) {
    free(world);
    return SIMCORE_OK;
}

simcore_result_t simcore_init(simcore_world_t *world, const simcore_config_t *config) {
    if (!world || !config) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    if (world->initialized) {
        return SIMCORE_ERR_ALREADY_INITIALIZED;
    }
    if (config->tick_length <= 0 || config->ticks_per_day <= 0
        || config->food_per_day_milli < 0
        || config->citizen_ration_milli < 0 || config->hunger_per_day < 0
        || config->rest_per_day < 0
        || config->eat_threshold < 0 || config->eat_threshold > 1000
        || config->rest_threshold < 0 || config->rest_threshold > 1000
        || (config->food_per_day_milli > 0
            && (config->food_resource < 0 || config->food_resource >= SIMCORE_RES_COUNT))) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    world->citizen_ration_milli = config->citizen_ration_milli;
    world->hunger_per_day = config->hunger_per_day;
    world->rest_per_day = config->rest_per_day;
    world->eat_threshold = config->eat_threshold;
    world->rest_threshold = config->rest_threshold;
    world->citizen_count = 0;
    world->deaths = 0;
    world->arrivals = 0;
    /* Rezepte meldet der Host nach der Initialisierung an; sie sind Inhalt. */
    world->recipe_count = 0;
    memset(world->recipes, 0, sizeof(world->recipes));
    memset(world->recipe_extra_count, 0, sizeof(world->recipe_extra_count));
    memset(world->recipe_extra_input, 0, sizeof(world->recipe_extra_input));
    memset(world->recipe_extra_amount, 0, sizeof(world->recipe_extra_amount));
    world->selected_citizen = 0;
    memset(world->citizens, 0, sizeof(world->citizens));
    world->ticks_per_day = config->ticks_per_day;
    world->food_per_day_milli = config->food_per_day_milli;
    world->food_resource = config->food_resource;
    world_cache_need_steps(world);
    world->hunger_events = 0;
    world->citizens_fed_milli = 0;
    world->seed = config->seed;
    world->rng_counter = 0;
    world->tick = 0;
    world->site_count = 0;
    memset(world->sites, 0, sizeof(world->sites));
    /* Neue Welt, keine Geschosse: der Geschossblock bleibt aus dem Save. */
    world->projectile_count = 0;
    world->projectile_serial = 0;
    world->shots_fired = 0;
    world->shots_hit = 0;
    world->shots_landed = 0;
    world->shots_missed = 0;
    world->last_shot_target = 0;
    world->last_shot_result = SIMCORE_SHOT_NONE;
    world->last_shot_ticks = 0;
    memset(world->projectiles, 0, sizeof(world->projectiles));
    world_clear_rooms(world);
    world_generate_regions(world);
    /* Neue Welten starten ohne Feldkarte. Sie ist materialisierter Zustand
       (D-72) und wird nur dort erzeugt, wo eine Anzeige sie braucht;
       M1-M3 bleiben damit Byte fuer Byte unveraendert. */
    world->terrain_version = 0;
    world->field_map = 0;
    world->terrain_anchor_x = 0;
    world->terrain_anchor_y = 0;
    memset(world->terrain, 0, sizeof(world->terrain));
    world->initialized = 1;
    return SIMCORE_OK;
}

/* Rezept anmelden: der Inhalt liefert Ort, Werkzeug, Material und Ergebnis. */
simcore_result_t simcore_define_recipe(simcore_world_t *world, const simcore_recipe_t *recipe) {
    if (!recipe || recipe->id == 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (recipe->site_type < 0
        || (recipe->tool >= 0 && recipe->tool >= SIMCORE_RES_COUNT)
        || (recipe->input >= 0 && recipe->input >= SIMCORE_RES_COUNT)
        || recipe->output < 0 || recipe->output >= SIMCORE_RES_COUNT
        || recipe->input_amount < 0 || recipe->output_amount <= 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    for (uint32_t i = 0; i < world->recipe_count; ++i) {
        if (world->recipes[i].id == recipe->id) {
            world->recipes[i] = *recipe;
            world->recipe_extra_count[i] = 0;
            memset(world->recipe_extra_input[i], 0,
                   sizeof(world->recipe_extra_input[i]));
            memset(world->recipe_extra_amount[i], 0,
                   sizeof(world->recipe_extra_amount[i]));
            return SIMCORE_OK;
        }
    }
    if (world->recipe_count >= SIMCORE_MAX_RECIPES) {
        return SIMCORE_ERR_RECIPE_LIMIT;
    }
    world->recipes[world->recipe_count] = *recipe;
    world->recipe_extra_count[world->recipe_count] = 0;
    memset(world->recipe_extra_input[world->recipe_count], 0,
           sizeof(world->recipe_extra_input[world->recipe_count]));
    memset(world->recipe_extra_amount[world->recipe_count], 0,
           sizeof(world->recipe_extra_amount[world->recipe_count]));
    world->recipe_count += 1;
    return SIMCORE_OK;
}

/* Zusatzmaterial eines Rezepts: nur ein bekanntes Rezept, ein gültiger
   Rohstoff und ein positiver Betrag. Doppelte Posten werden abgelehnt, damit
   dieselbe Menge nicht zweimal aus dem Lager verschwindet. */
simcore_result_t simcore_add_recipe_input(simcore_world_t *world, uint32_t recipe_id,
                                          int32_t resource, int64_t amount) {
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }
    if (recipe_id == 0 || resource < 0 || resource >= SIMCORE_RES_COUNT
        || amount <= 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    for (uint32_t i = 0; i < world->recipe_count; ++i) {
        if (world->recipes[i].id != recipe_id) {
            continue;
        }
        const simcore_recipe_t *recipe = &world->recipes[i];
        if (recipe->input == resource) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        for (uint32_t extra = 0; extra < world->recipe_extra_count[i]; ++extra) {
            if (world->recipe_extra_input[i][extra] == resource) {
                return SIMCORE_ERR_INVALID_ARG;
            }
        }
        if (world->recipe_extra_count[i] >= RECIPE_EXTRA_INPUTS) {
            return SIMCORE_ERR_INVALID_ARG;
        }
        uint32_t slot = world->recipe_extra_count[i];
        world->recipe_extra_input[i][slot] = resource;
        world->recipe_extra_amount[i][slot] = amount;
        world->recipe_extra_count[i] = (uint8_t)(slot + 1u);
        return SIMCORE_OK;
    }
    return SIMCORE_ERR_RECIPE_NOT_FOUND;
}

simcore_result_t simcore_get_tick(const simcore_world_t *world, int64_t *out_tick) {
    if (!out_tick) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }

    *out_tick = world->tick;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_day(const simcore_world_t *world, int64_t *out_day) {
    if (!out_day) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }

    *out_day = world->tick / world->ticks_per_day;
    return SIMCORE_OK;
}

simcore_result_t simcore_get_hunger_events(const simcore_world_t *world, uint32_t *out_events) {
    if (!out_events) {
        return SIMCORE_ERR_INVALID_ARG;
    }

    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) {
        return ready;
    }

    *out_events = world->hunger_events;
    return SIMCORE_OK;
}
