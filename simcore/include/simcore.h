#ifndef SIMCORE_H
#define SIMCORE_H
#ifdef __cplusplus
extern "C" {
#endif
#include <stddef.h>
#include <stdint.h>
#define SIMCORE_MAX_SITES 32
#define SIMCORE_MAX_CITIZENS 64

typedef enum {
    SIMCORE_OK = 0,
    SIMCORE_ERR_INVALID_ARG = -1,
    SIMCORE_ERR_OUT_OF_MEMORY = -2,
    SIMCORE_ERR_NOT_INITIALIZED = -3,
    SIMCORE_ERR_ALREADY_INITIALIZED = -4,
    SIMCORE_ERR_SAVE_CORRUPT = -5,
    SIMCORE_ERR_INSUFFICIENT_RESOURCE = -6,
    SIMCORE_ERR_OVERFLOW = -7,
    SIMCORE_ERR_SITE_NOT_FOUND = -8,
    SIMCORE_ERR_SITE_EXISTS = -9,
    SIMCORE_ERR_SITE_LIMIT = -10
} simcore_result_t;

typedef struct simcore_world simcore_world_t;
typedef int64_t simcore_fixed_t;

typedef enum {
    SIMCORE_CMD_INIT_WORLD = 0,
    SIMCORE_CMD_TICK = 3,
    SIMCORE_CMD_SET_SEED = 4,
    SIMCORE_CMD_CREATE_SITE = 5,
    SIMCORE_CMD_ADD_LOT = 6,
    SIMCORE_CMD_TRANSFER_LOT = 7,
    SIMCORE_CMD_CONSUME_LOT = 8,
    SIMCORE_CMD_SET_SITE_YIELD = 9,
    SIMCORE_CMD_CREATE_CITIZEN = 10
} simcore_command_t;

typedef enum {
    SIMCORE_RES_BRANCH = 0,
    SIMCORE_RES_WOOD_LOG = 1,
    SIMCORE_RES_STONE = 2,
    SIMCORE_RES_FLINT = 3,
    SIMCORE_RES_BERRY = 4,
    SIMCORE_RES_FIBER = 5,
    SIMCORE_RES_GRAIN = 6,
    SIMCORE_RES_IRON_ORE = 7,
    SIMCORE_RES_CHARCOAL = 8,
    SIMCORE_RES_IRON_BAR = 9,
    SIMCORE_RES_COAL = 10,
    SIMCORE_RES_WHEEL = 11,
    SIMCORE_RES_GEARS = 12,
    SIMCORE_RES_COIN = 13,
    SIMCORE_RES_STONE_AXE = 14,
    SIMCORE_RES_STONE_PICK = 15,
    SIMCORE_RES_HOE = 16,
    SIMCORE_RES_ANVIL = 17,
    SIMCORE_RES_PLOW = 18,
    SIMCORE_RES_CLOTH = 19,
    SIMCORE_RES_CART = 20,
    SIMCORE_RES_WATERMILL = 21,
    SIMCORE_RES_SIMPLE_MECHANISM = 22,
    SIMCORE_RES_COUNT = 23
} simcore_resource_t;

typedef enum {
    SIMCORE_SITE_TREE = 0,
    SIMCORE_SITE_STONE_SCATTER = 1,
    SIMCORE_SITE_BUSH = 2,
    SIMCORE_SITE_ORE_NODE = 3,
    SIMCORE_SITE_COAL_NODE = 4,
    SIMCORE_SITE_CLEAR_GROUND = 5,
    SIMCORE_SITE_FIELD = 6,
    SIMCORE_SITE_FIREPIT = 7,
    SIMCORE_SITE_STORE_TENT = 8,
    SIMCORE_SITE_FORGE = 9,
    SIMCORE_SITE_ENGINEERING_SHOP = 10,
    SIMCORE_SITE_TYPE_COUNT = 11
} simcore_site_type_t;

typedef struct {
    simcore_command_t cmd;
    int64_t arg1;
    int64_t arg2;
    int64_t arg3;
    int64_t arg4;
} simcore_command_t_payload;

/* Tagesregel: ticks_per_day > 0 ist Pflicht. food_per_day_milli ist die
   Tagesration je Vorratssite, 0 schaltet die Mahlzeit ab. */
typedef struct {
    uint64_t seed;
    int32_t tick_length;
    int32_t ticks_per_day;
    int64_t food_per_day_milli;
    int32_t food_resource;
    /* Bedürfnisse: Ration je Person, Anstieg pro Tag, Schwellen 0..1000. */
    int64_t citizen_ration_milli;
    int32_t hunger_per_day;
    int32_t rest_per_day;
    int32_t eat_threshold;
    int32_t rest_threshold;
} simcore_config_t;

/* Handlung eines Bürgers. Der Kern entscheidet sie aus dem Zustand,
   die Darstellung liest sie nur. */
typedef enum {
    SIMCORE_CITIZEN_WORK = 0,
    SIMCORE_CITIZEN_TO_FOOD = 1,
    SIMCORE_CITIZEN_EATING = 2,
    SIMCORE_CITIZEN_TO_REST = 3,
    SIMCORE_CITIZEN_RESTING = 4,
    SIMCORE_CITIZEN_BLOCKED = 5
} simcore_citizen_action_t;

typedef struct {
    uint32_t id;
    int32_t hunger;
    int32_t rest;
    int32_t action;
    int32_t ticks_left;
    int32_t work_progress;
    uint32_t work_cycles;
} simcore_citizen_view_t;

simcore_result_t simcore_create(simcore_world_t **out_world);
simcore_result_t simcore_destroy(simcore_world_t *world);
simcore_result_t simcore_init(simcore_world_t *world, const simcore_config_t *cfg);
simcore_result_t simcore_dispatch(simcore_world_t *world, const simcore_command_t_payload *cmd);
simcore_result_t simcore_tick(simcore_world_t *world, int32_t count);
simcore_result_t simcore_get_tick(const simcore_world_t *world, int64_t *out_tick);
simcore_result_t simcore_get_day(const simcore_world_t *world, int64_t *out_day);
simcore_result_t simcore_get_hunger_events(const simcore_world_t *world, uint32_t *out_events);
simcore_result_t simcore_get_citizen_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_citizen(const simcore_world_t *world, uint32_t index, simcore_citizen_view_t *out_view);
simcore_result_t simcore_get_resource(const simcore_world_t *world, simcore_resource_t res, int64_t *out_amount);
simcore_result_t simcore_get_site_resource(const simcore_world_t *world, uint32_t site_id, simcore_resource_t res, int64_t *out_amount);
simcore_result_t simcore_get_site_info(const simcore_world_t *world, uint32_t site_id, uint32_t *out_type, int32_t *out_x, int32_t *out_y);
simcore_result_t simcore_get_site_count(const simcore_world_t *world, uint32_t *out_count);
simcore_result_t simcore_get_hash(const simcore_world_t *world, uint8_t out_hash[32]);
simcore_result_t simcore_save_size(const simcore_world_t *world, size_t *out_size);
simcore_result_t simcore_save(const simcore_world_t *world, uint8_t *buffer, size_t buffer_size);
simcore_result_t simcore_load(simcore_world_t *world, const uint8_t *buffer, size_t buffer_size);
simcore_result_t simcore_sha256(const uint8_t *data, size_t len, uint8_t out_hash[32]);
simcore_fixed_t simcore_fixed_from_int(int64_t value);
simcore_fixed_t simcore_fixed_mul(simcore_fixed_t a, simcore_fixed_t b);
int64_t simcore_fixed_to_int(simcore_fixed_t value);
#ifdef __cplusplus
}
#endif
#endif
