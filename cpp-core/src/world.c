#include "simcore.h"

#include <stdlib.h>
#include <string.h>

/* -------------------------------------------------------------
 * Interne Weltstruktur. Nicht Teil der oeffentlichen ABI.
 * ------------------------------------------------------------- */

struct simcore_world {
    int           initialized;
    uint64_t      seed;
    uint64_t      rng_counter;
    int64_t       tick;
    int64_t       resources[SIMCORE_RES_COUNT];
};


#define SAVE_MAGIC UINT32_C(0x524f4353)
#define SAVE_VERSION UINT32_C(1)
#define SAVE_SIZE (4u + 4u + 8u + 8u + (8u * SIMCORE_RES_COUNT) + 8u)

static void write_u32_le(uint8_t *out, uint32_t value) {
    out[0]=(uint8_t)value; out[1]=(uint8_t)(value>>8);
    out[2]=(uint8_t)(value>>16); out[3]=(uint8_t)(value>>24);
}
static uint32_t read_u32_le(const uint8_t *in) {
    return (uint32_t)in[0] | ((uint32_t)in[1]<<8) | ((uint32_t)in[2]<<16) | ((uint32_t)in[3]<<24);
}
static void write_u64_le(uint8_t *out, uint64_t value) {
    for (unsigned i=0;i<8;i++) out[i]=(uint8_t)(value>>(i*8));
}
static uint64_t read_u64_le(const uint8_t *in) {
    uint64_t value=0; for (unsigned i=0;i<8;i++) value|=(uint64_t)in[i]<<(i*8); return value;
}
static void write_i64_le(uint8_t *out, int64_t value) { write_u64_le(out,(uint64_t)value); }
static int64_t read_i64_le(const uint8_t *in) {
    uint64_t bits=read_u64_le(in);
    if (bits <= (uint64_t)INT64_MAX) return (int64_t)bits;
    return -1 - (int64_t)(UINT64_MAX-bits);
}
static simcore_result_t require_world(const simcore_world_t *world) {
    if (!world) return SIMCORE_ERR_INVALID_ARG;
    if (!world->initialized) return SIMCORE_ERR_NOT_INITIALIZED;
    return SIMCORE_OK;
}
static void world_compute_hash(const simcore_world_t *world, uint8_t out_hash[32]) {
    uint8_t bytes[SAVE_SIZE]; size_t pos=0;
    write_u32_le(bytes+pos,SAVE_MAGIC); pos+=4;
    write_u32_le(bytes+pos,SAVE_VERSION); pos+=4;
    write_u64_le(bytes+pos,world->seed); pos+=8;
    write_i64_le(bytes+pos,world->tick); pos+=8;
    for(int i=0;i<SIMCORE_RES_COUNT;i++){write_i64_le(bytes+pos,world->resources[i]);pos+=8;}
    write_u64_le(bytes+pos,world->rng_counter); pos+=8;
    simcore_sha256(bytes,pos,out_hash);
}

/* -------------------------------------------------------------
 * Deterministischer RNG: SHA-256(seed || counter) -> 64 Bit.
 * Kein globaler Zustand, kein std::random, keine Hash-Iteration.
 * D-29 konform.
 * ------------------------------------------------------------- */

/* -------------------------------------------------------------
 * Lebenszyklus
 * ------------------------------------------------------------- */

simcore_result_t simcore_create(simcore_world_t **out_world) {
    if (!out_world) return SIMCORE_ERR_INVALID_ARG;
    simcore_world_t *w = (simcore_world_t *)calloc(1, sizeof(simcore_world_t));
    if (!w) return SIMCORE_ERR_OUT_OF_MEMORY;
    *out_world = w;
    return SIMCORE_OK;
}

simcore_result_t simcore_destroy(simcore_world_t *world) {
    free(world);
    return SIMCORE_OK;
}

simcore_result_t simcore_init(simcore_world_t *world, const simcore_config_t *cfg) {
    if (!world || !cfg) return SIMCORE_ERR_INVALID_ARG;
    if (world->initialized) return SIMCORE_ERR_ALREADY_INITIALIZED;
    if (cfg->tick_length <= 0) return SIMCORE_ERR_INVALID_ARG;
    world->seed=cfg->seed; world->rng_counter=0; world->tick=0;
    memset(world->resources,0,sizeof(world->resources));
    world->initialized=1;
    return SIMCORE_OK;
}

/* -------------------------------------------------------------
 * Commands
 * ------------------------------------------------------------- */

simcore_result_t simcore_dispatch(simcore_world_t *world, const simcore_command_t_payload *cmd) {
    if (!world || !cmd) return SIMCORE_ERR_INVALID_ARG;
    if (cmd->cmd==SIMCORE_CMD_INIT_WORLD) {
        if (world->initialized) return SIMCORE_ERR_ALREADY_INITIALIZED;
        world->seed=(uint64_t)cmd->arg1; world->rng_counter=0; world->tick=0;
        memset(world->resources,0,sizeof(world->resources)); world->initialized=1;
        return SIMCORE_OK;
    }
    simcore_result_t ready=require_world(world);
    if (ready!=SIMCORE_OK) return ready;
    switch(cmd->cmd) {
    case SIMCORE_CMD_ADD_RESOURCE: {
        if(cmd->arg1<0 || cmd->arg1>=SIMCORE_RES_COUNT || cmd->arg2<=0) return SIMCORE_ERR_INVALID_ARG;
        int index=(int)cmd->arg1;
        if(world->resources[index]>INT64_MAX-cmd->arg2) return SIMCORE_ERR_OVERFLOW;
        world->resources[index]+=cmd->arg2; return SIMCORE_OK;
    }
    case SIMCORE_CMD_CONSUME_RESOURCE: {
        if(cmd->arg1<0 || cmd->arg1>=SIMCORE_RES_COUNT || cmd->arg2<=0) return SIMCORE_ERR_INVALID_ARG;
        int index=(int)cmd->arg1;
        if(world->resources[index]<cmd->arg2) return SIMCORE_ERR_INSUFFICIENT_RESOURCE;
        world->resources[index]-=cmd->arg2; return SIMCORE_OK;
    }
    case SIMCORE_CMD_TICK: {
        if(cmd->arg1<1 || cmd->arg1>INT32_MAX) return SIMCORE_ERR_INVALID_ARG;
        int64_t count=cmd->arg1;
        if(world->tick>INT64_MAX-count || world->rng_counter>UINT64_MAX-(uint64_t)count) return SIMCORE_ERR_OVERFLOW;
        world->tick+=count;
        int64_t consume=count<world->resources[SIMCORE_RES_FOOD]?count:world->resources[SIMCORE_RES_FOOD];
        world->resources[SIMCORE_RES_FOOD]-=consume;
        world->rng_counter+=(uint64_t)count;
        return SIMCORE_OK;
    }
    case SIMCORE_CMD_SET_SEED:
        world->seed=(uint64_t)cmd->arg1; world->rng_counter=0; return SIMCORE_OK;
    case SIMCORE_CMD_INIT_WORLD:
        return SIMCORE_ERR_ALREADY_INITIALIZED;
    default:
        return SIMCORE_ERR_INVALID_ARG;
    }
}

simcore_result_t simcore_tick(simcore_world_t *world, int32_t count) {
    simcore_command_t_payload cmd;
    cmd.cmd = SIMCORE_CMD_TICK;
    cmd.arg1 = count;
    cmd.arg2 = 0;
    cmd.arg3 = 0;
    return simcore_dispatch(world, &cmd);
}

/* -------------------------------------------------------------
 * Abfrage
 * ------------------------------------------------------------- */

simcore_result_t simcore_get_tick(const simcore_world_t *world, int64_t *out_tick) {
    if(!out_tick) return SIMCORE_ERR_INVALID_ARG;
    simcore_result_t ready=require_world(world); if(ready!=SIMCORE_OK) return ready;
    *out_tick=world->tick; return SIMCORE_OK;
}
simcore_result_t simcore_get_resource(const simcore_world_t *world, simcore_resource_t res, int64_t *out_amount) {
    if(!out_amount || (int)res<0 || (int)res>=SIMCORE_RES_COUNT) return SIMCORE_ERR_INVALID_ARG;
    simcore_result_t ready=require_world(world); if(ready!=SIMCORE_OK) return ready;
    *out_amount=world->resources[(int)res]; return SIMCORE_OK;
}
simcore_result_t simcore_get_hash(const simcore_world_t *world, uint8_t out_hash[32]) {
    if(!out_hash) return SIMCORE_ERR_INVALID_ARG;
    simcore_result_t ready=require_world(world); if(ready!=SIMCORE_OK) return ready;
    world_compute_hash(world,out_hash); return SIMCORE_OK;
}

/* -------------------------------------------------------------
 * Persistenz (plattformneutral, byte-serialisierbar).
 * ------------------------------------------------------------- */

simcore_result_t simcore_save_size(const simcore_world_t *world, size_t *out_size) {
    if (!world || !out_size) return SIMCORE_ERR_INVALID_ARG;
    *out_size = 8 + 8 + (size_t)8 * SIMCORE_RES_COUNT + 8;
    return SIMCORE_OK;
}

simcore_result_t simcore_save(const simcore_world_t *world, uint8_t *buffer, size_t buffer_size) {
    if (!world || !buffer) return SIMCORE_ERR_INVALID_ARG;
    size_t needed;
    simcore_save_size(world, &needed);
    if (buffer_size < needed) return SIMCORE_ERR_INVALID_ARG;
    size_t pos = 0;
    memcpy(buffer + pos, &world->seed, 8); pos += 8;
    memcpy(buffer + pos, &world->tick, 8); pos += 8;
    for (int i = 0; i < SIMCORE_RES_COUNT; i++) {
        memcpy(buffer + pos, &world->resources[i], 8); pos += 8;
    }
    memcpy(buffer + pos, &world->rng_counter, 8); pos += 8;
    return SIMCORE_OK;
}

simcore_result_t simcore_load(simcore_world_t *world, const uint8_t *buffer, size_t buffer_size) {
    if (!world || !buffer) return SIMCORE_ERR_INVALID_ARG;
    size_t needed;
    simcore_save_size(world, &needed);
    if (buffer_size < needed) return SIMCORE_ERR_SAVE_CORRUPT;
    size_t pos = 0;
    memcpy(&world->seed, buffer + pos, 8); pos += 8;
    memcpy(&world->tick, buffer + pos, 8); pos += 8;
    for (int i = 0; i < SIMCORE_RES_COUNT; i++) {
        memcpy(&world->resources[i], buffer + pos, 8); pos += 8;
    }
    memcpy(&world->rng_counter, buffer + pos, 8); pos += 8;
    world->initialized = 1;
    return SIMCORE_OK;
}
/* Plattformneutrales Save-Format: feste Breiten, Little-Endian, Magic und Version. */
simcore_result_t simcore_save_size(const simcore_world_t *world, size_t *out_size) {
    if(!out_size) return SIMCORE_ERR_INVALID_ARG;
    simcore_result_t ready=require_world(world); if(ready!=SIMCORE_OK) return ready;
    *out_size=(size_t)SAVE_SIZE; return SIMCORE_OK;
}
simcore_result_t simcore_save(const simcore_world_t *world, uint8_t *buffer, size_t buffer_size) {
    if(!buffer) return SIMCORE_ERR_INVALID_ARG;
    simcore_result_t ready=require_world(world); if(ready!=SIMCORE_OK) return ready;
    if(buffer_size<(size_t)SAVE_SIZE) return SIMCORE_ERR_INVALID_ARG;
    size_t pos=0;
    write_u32_le(buffer+pos,SAVE_MAGIC); pos+=4;
    write_u32_le(buffer+pos,SAVE_VERSION); pos+=4;
    write_u64_le(buffer+pos,world->seed); pos+=8;
    write_i64_le(buffer+pos,world->tick); pos+=8;
    for(int i=0;i<SIMCORE_RES_COUNT;i++){write_i64_le(buffer+pos,world->resources[i]);pos+=8;}
    write_u64_le(buffer+pos,world->rng_counter);
    return SIMCORE_OK;
}
simcore_result_t simcore_load(simcore_world_t *world, const uint8_t *buffer, size_t buffer_size) {
    if(!world || !buffer) return SIMCORE_ERR_INVALID_ARG;
    if(buffer_size!=(size_t)SAVE_SIZE || read_u32_le(buffer)!=SAVE_MAGIC || read_u32_le(buffer+4)!=SAVE_VERSION)
        return SIMCORE_ERR_SAVE_CORRUPT;
    size_t pos=8;
    uint64_t seed=read_u64_le(buffer+pos); pos+=8;
    int64_t tick=read_i64_le(buffer+pos); pos+=8;
    int64_t resources[SIMCORE_RES_COUNT];
    for(int i=0;i<SIMCORE_RES_COUNT;i++){resources[i]=read_i64_le(buffer+pos);pos+=8;if(resources[i]<0)return SIMCORE_ERR_SAVE_CORRUPT;}
    uint64_t counter=read_u64_le(buffer+pos);
    if(tick<0) return SIMCORE_ERR_SAVE_CORRUPT;
    world->seed=seed; world->tick=tick; world->rng_counter=counter;
    memcpy(world->resources,resources,sizeof(resources)); world->initialized=1;
    return SIMCORE_OK;
}
