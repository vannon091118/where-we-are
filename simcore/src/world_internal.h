#ifndef WORLD_INTERNAL_H
#define WORLD_INTERNAL_H

#include "simcore.h"

#define SAVE_MAGIC UINT32_C(0x524f4353)
#define SAVE_VERSION UINT32_C(2)
#define SAVE_BASE_SIZE 36u
#define SITE_RECORD_SIZE (16u + (8u * SIMCORE_RES_COUNT))

typedef struct {
    uint32_t id;
    uint32_t type_id;
    int32_t x;
    int32_t y;
    int64_t lots[SIMCORE_RES_COUNT];
} simcore_site_t;

struct simcore_world {
    int           initialized;
    uint64_t      seed;
    uint64_t      rng_counter;
    int64_t       tick;
    uint32_t      site_count;
    simcore_site_t sites[SIMCORE_MAX_SITES];
};

/* Serialization helpers */
void write_u32_le(uint8_t *out, uint32_t value);
uint32_t read_u32_le(const uint8_t *in);
void write_u64_le(uint8_t *out, uint64_t value);
uint64_t read_u64_le(const uint8_t *in);
void write_i64_le(uint8_t *out, int64_t value);
int64_t read_i64_le(const uint8_t *in);
void write_i32_le(uint8_t *out, int32_t value);
int32_t read_i32_le(const uint8_t *in);

/* World helpers */
simcore_result_t require_world(const simcore_world_t *world);
simcore_site_t *find_site(simcore_world_t *world, uint32_t site_id);
const simcore_site_t *find_site_const(const simcore_world_t *world, uint32_t site_id);
int valid_resource(int64_t resource_id);
size_t serialized_size(uint32_t site_count);
size_t serialize_world(const simcore_world_t *world, uint8_t *out);
simcore_result_t world_compute_hash(const simcore_world_t *world, uint8_t out_hash[32]);

/* Command implementations */
simcore_result_t create_site(simcore_world_t *world, uint32_t site_id, uint32_t site_type_id, int32_t x, int32_t y);
simcore_result_t add_lot(simcore_world_t *world, uint32_t site_id, int64_t resource_id, int64_t amount);
simcore_result_t consume_lot(simcore_world_t *world, uint32_t site_id, int64_t resource_id, int64_t amount);
simcore_result_t transfer_lot(simcore_world_t *world, uint32_t source_id, uint32_t dest_id, int64_t resource_id, int64_t amount);

#endif /* WORLD_INTERNAL_H */
