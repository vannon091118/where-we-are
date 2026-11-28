#ifndef SIMCORE_H
#define SIMCORE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

/* -------------------------------------------------------------
 * Simulationskern – öffentliche, C-kompatible Schnittstelle.
 * Keine STL-Container, keine Exceptions, keine C++-Objekte als ABI.
 * Festkomma: int64_t mit Skalierung 10^6 (6 Nachkommastellen).
 * ------------------------------------------------------------- */

typedef enum {
    SIMCORE_OK = 0,
    SIMCORE_ERR_INVALID_ARG = -1,
    SIMCORE_ERR_OUT_OF_MEMORY = -2,
    SIMCORE_ERR_NOT_INITIALIZED = -3,
    SIMCORE_ERR_ALREADY_INITIALIZED = -4,
    SIMCORE_ERR_SAVE_CORRUPT = -5,
    SIMCORE_ERR_INSUFFICIENT_RESOURCE = -6,
    SIMCORE_ERR_OVERFLOW = -7,
} simcore_result_t;

typedef struct simcore_world simcore_world_t;

typedef int64_t simcore_fixed_t;

typedef enum {
    SIMCORE_CMD_INIT_WORLD = 0,
    SIMCORE_CMD_ADD_RESOURCE = 1,
    SIMCORE_CMD_CONSUME_RESOURCE = 2,
    SIMCORE_CMD_TICK = 3,
    SIMCORE_CMD_SET_SEED = 4,
} simcore_command_t;

typedef enum {
    SIMCORE_RES_WOOD = 0,
    SIMCORE_RES_STONE = 1,
    SIMCORE_RES_FOOD = 2,
    SIMCORE_RES_COUNT = 3,
} simcore_resource_t;

typedef struct {
    simcore_command_t cmd;
    int64_t           arg1;
    int64_t           arg2;
    int64_t           arg3;
} simcore_command_t_payload;

typedef struct {
    uint64_t seed;
    int32_t  tick_length;
} simcore_config_t;

typedef struct {
    uint64_t seed;
    int64_t  tick;
    int64_t  resources[SIMCORE_RES_COUNT];
    uint8_t  hash[32];
} simcore_snapshot_t;

/* Lebenszyklus */
simcore_result_t simcore_create(simcore_world_t **out_world);
simcore_result_t simcore_destroy(simcore_world_t *world);
simcore_result_t simcore_init(simcore_world_t *world, const simcore_config_t *cfg);

/* Command-Ausführung */
simcore_result_t simcore_dispatch(simcore_world_t *world, const simcore_command_t_payload *cmd);
simcore_result_t simcore_tick(simcore_world_t *world, int32_t count);

/* Abfrage */
simcore_result_t simcore_get_tick(const simcore_world_t *world, int64_t *out_tick);
simcore_result_t simcore_get_resource(const simcore_world_t *world, simcore_resource_t res, int64_t *out_amount);
simcore_result_t simcore_get_hash(const simcore_world_t *world, uint8_t out_hash[32]);

/* Persistenz */
simcore_result_t simcore_save_size(const simcore_world_t *world, size_t *out_size);
simcore_result_t simcore_save(const simcore_world_t *world, uint8_t *buffer, size_t buffer_size);
simcore_result_t simcore_load(simcore_world_t *world, const uint8_t *buffer, size_t buffer_size);

/* Determinismus-Hilfsfunktionen */
void simcore_sha256(const uint8_t *data, size_t len, uint8_t out_hash[32]);
simcore_fixed_t simcore_fixed_from_int(int64_t value);
simcore_fixed_t simcore_fixed_mul(simcore_fixed_t a, simcore_fixed_t b);
int64_t         simcore_fixed_to_int(simcore_fixed_t value);

#ifdef __cplusplus
}
#endif

#endif /* SIMCORE_H */