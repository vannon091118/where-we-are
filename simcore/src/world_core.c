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

size_t serialized_size_version(uint32_t version, uint32_t site_count,
                               uint32_t citizen_count, uint32_t room_count) {
    size_t citizen_record = (size_t)CITIZEN_RECORD_SIZE;
    if (version == SAVE_VERSION_WITHOUT_WORK) {
        citizen_record = (size_t)CITIZEN_RECORD_SIZE_LEGACY;
    } else if (version == SAVE_VERSION_WITHOUT_RECIPE) {
        citizen_record = (size_t)CITIZEN_RECORD_SIZE_WITHOUT_RECIPE;
    }
    return (size_t)SAVE_BASE_SIZE
        + (size_t)site_count * (size_t)SITE_RECORD_SIZE
        + (size_t)citizen_count * citizen_record
        + (size_t)room_count * (size_t)ROOM_RECORD_SIZE
        + (size_t)SAVE_WORLD_BLOCK
        + 8;
}

size_t serialized_size(uint32_t site_count, uint32_t citizen_count, uint32_t room_count) {
    return serialized_size_version(SAVE_VERSION, site_count, citizen_count, room_count);
}

size_t serialize_world(const simcore_world_t *world, uint8_t *out) {
    size_t pos = 0;

    write_u32_le(out + pos, SAVE_MAGIC);
    pos += 4;
    write_u32_le(out + pos, SAVE_VERSION);
    pos += 4;
    write_u64_le(out + pos, world->seed);
    pos += 8;
    write_i64_le(out + pos, world->tick);
    pos += 8;
    write_u64_le(out + pos, world->rng_counter);
    pos += 8;
    write_u32_le(out + pos, world->site_count);
    pos += 4;
    write_u32_le(out + pos, world->citizen_count);
    pos += 4;
    write_i32_le(out + pos, world->ticks_per_day);
    pos += 4;
    write_i64_le(out + pos, world->food_per_day_milli);
    pos += 8;
    write_i32_le(out + pos, world->food_resource);
    pos += 4;
    write_u32_le(out + pos, world->hunger_events);
    pos += 4;
    write_i64_le(out + pos, world->citizen_ration_milli);
    pos += 8;
    write_i32_le(out + pos, world->hunger_per_day);
    pos += 4;
    write_i32_le(out + pos, world->rest_per_day);
    pos += 4;
    write_i32_le(out + pos, world->eat_threshold);
    pos += 4;
    write_i32_le(out + pos, world->rest_threshold);
    pos += 4;
    write_i64_le(out + pos, world->citizens_fed_milli);
    pos += 8;
    write_u32_le(out + pos, world->home_region);
    pos += 4;
    write_u32_le(out + pos, world->claim_count);
    pos += 4;
    write_u32_le(out + pos, world->room_count);
    pos += 4;

    for (uint32_t i = 0; i < world->site_count; ++i) {
        const simcore_site_t *site = &world->sites[i];

        write_u32_le(out + pos, site->id);
        pos += 4;
        write_u32_le(out + pos, site->type_id);
        pos += 4;
        write_i32_le(out + pos, site->x);
        pos += 4;
        write_i32_le(out + pos, site->y);
        pos += 4;

        for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
            write_i64_le(out + pos, site->lots[resource]);
            pos += 8;
        }
        for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
            write_i64_le(out + pos, site->yield_amount[resource]);
            pos += 8;
        }
        for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
            write_i64_le(out + pos, site->yield_cap[resource]);
            pos += 8;
        }
    }

    for (uint32_t i = 0; i < world->citizen_count; ++i) {
        const simcore_citizen_t *citizen = &world->citizens[i];
        write_u32_le(out + pos, citizen->id);
        pos += 4;
        write_i32_le(out + pos, citizen->hunger);
        pos += 4;
        write_i32_le(out + pos, citizen->rest);
        pos += 4;
        write_i32_le(out + pos, citizen->action);
        pos += 4;
        write_i32_le(out + pos, citizen->ticks_left);
        pos += 4;
        write_i32_le(out + pos, citizen->work_progress);
        pos += 4;
        write_u32_le(out + pos, citizen->work_cycles);
        pos += 4;
        write_u32_le(out + pos, citizen->accum_hunger);
        pos += 4;
        write_u32_le(out + pos, citizen->accum_rest);
        pos += 4;
        write_u32_le(out + pos, citizen->workplace);
        pos += 4;
        write_u32_le(out + pos, citizen->recipe);
        pos += 4;
    }

    for (uint32_t i = 0; i < world->room_count; ++i) {
        const simcore_room_t *room = &world->rooms[i];
        write_u32_le(out + pos, room->id);
        pos += 4;
        write_u32_le(out + pos, (uint32_t)room->type);
        pos += 4;
        write_i32_le(out + pos, room->col);
        pos += 4;
        write_i32_le(out + pos, room->row);
        pos += 4;
        write_i32_le(out + pos, room->w);
        pos += 4;
        write_i32_le(out + pos, room->h);
        pos += 4;
    }

    for (uint32_t i = 0; i < SIMCORE_MAX_REGIONS; ++i) {
        write_u32_le(out + pos, (uint32_t)world->regions[i].faction);
        pos += 4;
    }

    return pos;
}

simcore_result_t world_compute_hash(const simcore_world_t *world, uint8_t out_hash[32]) {
    uint8_t bytes[SAVE_BASE_SIZE + SIMCORE_MAX_SITES * SITE_RECORD_SIZE
        + SIMCORE_MAX_CITIZENS * CITIZEN_RECORD_SIZE
        + SIMCORE_MAX_ROOMS * ROOM_RECORD_SIZE + SAVE_WORLD_BLOCK];
    size_t size = serialize_world(world, bytes);
    simcore_result_t r = simcore_sha256(bytes, size, out_hash);
    if (r != SIMCORE_OK) return r;
    return SIMCORE_OK;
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
    /* Rezepte meldet der Host nach der Initialisierung an; sie sind Inhalt. */
    world->recipe_count = 0;
    memset(world->recipes, 0, sizeof(world->recipes));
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
    world_clear_rooms(world);
    world_generate_regions(world);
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
            return SIMCORE_OK;
        }
    }
    if (world->recipe_count >= SIMCORE_MAX_RECIPES) {
        return SIMCORE_ERR_RECIPE_LIMIT;
    }
    world->recipes[world->recipe_count] = *recipe;
    world->recipe_count += 1;
    return SIMCORE_OK;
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
