#include <cassert>
#include <climits>
#include <cstdint>

#include <dmsdk/dmsdk.h>
#include <dmsdk/sdk.h>
#include <dmsdk/extension.h>
#include <lua.h>
#include <lualib.h>
#include <lauxlib.h>

#include "simcore.h"

/* -------------------------------------------------------------
 * SimCore Native Extension für Defold.
 * Schlanke C-kompatible Brücke zwischen Lua und dem C11-Simulationskern.
 * Keine STL-Container, keine Exceptions, keine C++-Objekte als ABI.
 * ------------------------------------------------------------- */

namespace dmSimCore {

static const char* WORLD_METATABLE = "simcore.world";
static simcore_world_t** CheckWorld(lua_State* L) {
    return (simcore_world_t**)luaL_checkudata(L, 1, WORLD_METATABLE);
}
static int DestroyHandle(lua_State* L) {
    simcore_world_t** handle=(simcore_world_t**)luaL_checkudata(L, 1, WORLD_METATABLE);
    if(handle && *handle){simcore_destroy(*handle);*handle=0;}
    return 0;
}

static int InitWorld(lua_State* L) {

    /* Opaque Handle lebt in Lua-verwaltetem Userdata. */
    simcore_world_t** world = CheckWorld(L);
    if (!world || !*world) { lua_pushinteger(L, SIMCORE_ERR_NOT_INITIALIZED); return 1; }
    simcore_config_t cfg;
    cfg.seed = (uint64_t)luaL_checkinteger(L, 2);
    lua_Integer raw_tick_length = luaL_optinteger(L, 3, 10);
    if (raw_tick_length <= 0 || raw_tick_length > INT32_MAX) { lua_pushinteger(L, SIMCORE_ERR_INVALID_ARG); return 1; }
    cfg.tick_length = (int32_t)raw_tick_length;
    lua_Integer raw_ticks_per_day = luaL_optinteger(L, 4, 144);
    lua_Integer raw_food_per_day = luaL_optinteger(L, 5, 42000);
    lua_Integer raw_food_resource = luaL_optinteger(L, 6, SIMCORE_RES_BERRY);
    if (raw_ticks_per_day <= 0 || raw_ticks_per_day > INT32_MAX
        || raw_food_per_day < 0
        || raw_food_resource < 0 || raw_food_resource >= SIMCORE_RES_COUNT) {
        lua_pushinteger(L, SIMCORE_ERR_INVALID_ARG); return 1;
    }
    cfg.ticks_per_day = (int32_t)raw_ticks_per_day;
    cfg.food_per_day_milli = (int64_t)raw_food_per_day;
    cfg.food_resource = (int32_t)raw_food_resource;
    lua_Integer raw_ration = luaL_optinteger(L, 7, 875);
    lua_Integer raw_hunger = luaL_optinteger(L, 8, 1000);
    lua_Integer raw_rest = luaL_optinteger(L, 9, 400);
    lua_Integer raw_eat_at = luaL_optinteger(L, 10, 700);
    lua_Integer raw_rest_at = luaL_optinteger(L, 11, 300);
    if (raw_ration < 0 || raw_ration > INT64_MAX
        || raw_hunger < 0 || raw_rest < 0
        || raw_eat_at < 0 || raw_eat_at > 1000
        || raw_rest_at < 0 || raw_rest_at > 1000) {
        lua_pushinteger(L, SIMCORE_ERR_INVALID_ARG); return 1;
    }
    cfg.citizen_ration_milli = (int64_t)raw_ration;
    cfg.hunger_per_day = (int32_t)raw_hunger;
    cfg.rest_per_day = (int32_t)raw_rest;
    cfg.eat_threshold = (int32_t)raw_eat_at;
    cfg.rest_threshold = (int32_t)raw_rest_at;
    simcore_result_t r = simcore_init(*world, &cfg);
    lua_pushinteger(L, (int)r);
    return 1;
}

static int Dispatch(lua_State* L) {

    simcore_world_t** world = CheckWorld(L);
    if (!world || !*world) { lua_pushinteger(L, SIMCORE_ERR_NOT_INITIALIZED); return 1; }
    lua_Integer raw_cmd = luaL_checkinteger(L, 2);
    if (raw_cmd < SIMCORE_CMD_INIT_WORLD || raw_cmd > SIMCORE_CMD_CREATE_CITIZEN) { lua_pushinteger(L, SIMCORE_ERR_INVALID_ARG); return 1; }
    simcore_command_t_payload cmd;
    cmd.cmd = (simcore_command_t)raw_cmd;
    cmd.arg1 = (int64_t)luaL_checkinteger(L, 3);
    cmd.arg2 = (int64_t)luaL_checkinteger(L, 4);
    cmd.arg3 = (int64_t)luaL_checkinteger(L, 5);
    cmd.arg4 = (int64_t)luaL_optinteger(L, 6, 0);
    simcore_result_t r = simcore_dispatch(*world, &cmd);
    lua_pushinteger(L, (int)r);
    return 1;
}

static int Tick(lua_State* L) {

    simcore_world_t** world = CheckWorld(L);
    if (!world || !*world) { lua_pushinteger(L, SIMCORE_ERR_NOT_INITIALIZED); return 1; }
    lua_Integer raw_count = luaL_optinteger(L, 2, 1);
    if (raw_count < 1 || raw_count > INT32_MAX) { lua_pushinteger(L, SIMCORE_ERR_INVALID_ARG); return 1; }
    simcore_result_t r = simcore_tick(*world, (int32_t)raw_count);
    lua_pushinteger(L, (int)r);
    return 1;
}

static int GetTick(lua_State* L) {

    simcore_world_t** world = CheckWorld(L);
    if (!world || !*world) { lua_pushinteger(L, SIMCORE_ERR_NOT_INITIALIZED); lua_pushnil(L); return 2; }
    int64_t tick = 0;
    simcore_result_t r = simcore_get_tick(*world, &tick);
    lua_pushinteger(L, (int)r);
    if (r == SIMCORE_OK) lua_pushinteger(L, (lua_Integer)tick); else lua_pushnil(L);
    return 2;
}

static int GetResource(lua_State* L) {

    simcore_world_t** world = CheckWorld(L);
    if (!world || !*world) { lua_pushinteger(L, SIMCORE_ERR_NOT_INITIALIZED); lua_pushnil(L); return 2; }
    lua_Integer raw_res = luaL_checkinteger(L, 2);
    int64_t amount = 0;
    simcore_result_t r = SIMCORE_ERR_INVALID_ARG;
    if (raw_res >= 0 && raw_res < SIMCORE_RES_COUNT)
        r = simcore_get_resource(*world, (simcore_resource_t)raw_res, &amount);
    lua_pushinteger(L, (int)r);
    if (r == SIMCORE_OK) lua_pushinteger(L, (lua_Integer)amount); else lua_pushnil(L);
    return 2;
}


static int GetSiteResource(lua_State* L) {
    simcore_world_t** world = CheckWorld(L);
    if (!world || !*world) { lua_pushinteger(L, SIMCORE_ERR_NOT_INITIALIZED); lua_pushnil(L); return 2; }
    lua_Integer raw_site = luaL_checkinteger(L, 2);
    lua_Integer raw_res = luaL_checkinteger(L, 3);
    int64_t amount = 0;
    simcore_result_t r = SIMCORE_ERR_INVALID_ARG;
    if (raw_site > 0 && raw_site <= UINT32_MAX && raw_res >= 0 && raw_res < SIMCORE_RES_COUNT)
        r = simcore_get_site_resource(*world, (uint32_t)raw_site, (simcore_resource_t)raw_res, &amount);
    lua_pushinteger(L, (int)r);
    if (r == SIMCORE_OK) lua_pushinteger(L, (lua_Integer)amount); else lua_pushnil(L);
    return 2;
}

static int GetSiteCount(lua_State* L) {
    simcore_world_t** world = CheckWorld(L);
    if (!world || !*world) { lua_pushinteger(L, SIMCORE_ERR_NOT_INITIALIZED); lua_pushnil(L); return 2; }
    uint32_t count = 0;
    simcore_result_t r = simcore_get_site_count(*world, &count);
    lua_pushinteger(L, (int)r);
    if (r == SIMCORE_OK) lua_pushinteger(L, (lua_Integer)count); else lua_pushnil(L);
    return 2;
}

static int GetHash(lua_State* L) {

    simcore_world_t** world = CheckWorld(L);
    if (!world || !*world) { lua_pushinteger(L, SIMCORE_ERR_NOT_INITIALIZED); lua_pushnil(L); return 2; }
    uint8_t hash[32];
    simcore_result_t r = simcore_get_hash(*world, hash);
    lua_pushinteger(L, (int)r);
    if (r == SIMCORE_OK) lua_pushlstring(L, (const char*)hash, 32); else lua_pushnil(L);
    return 2;
}

static int GetSiteInfo(lua_State* L) {
    simcore_world_t** world = CheckWorld(L);
    if (!world || !*world) { lua_pushinteger(L, SIMCORE_ERR_NOT_INITIALIZED); lua_pushnil(L); return 2; }
    lua_Integer raw_site = luaL_checkinteger(L, 2);
    uint32_t out_type = 0; int32_t out_x = 0; int32_t out_y = 0;
    simcore_result_t r = simcore_get_site_info(*world, (uint32_t)raw_site, &out_type, &out_x, &out_y);
    lua_pushinteger(L, (int)r);
    if (r == SIMCORE_OK) {
        lua_pushinteger(L, (lua_Integer)out_type);
        lua_pushinteger(L, out_x);
        lua_pushinteger(L, out_y);
        return 4;
    }
    lua_pushnil(L); lua_pushnil(L); lua_pushnil(L);
    return 4;
}

static int Save(lua_State* L) {
    simcore_world_t** world = CheckWorld(L);
    if (!world || !*world) { lua_pushinteger(L, SIMCORE_ERR_NOT_INITIALIZED); lua_pushnil(L); return 2; }
    size_t needed = 0;
    simcore_result_t r = simcore_save_size(*world, &needed);
    if (r != SIMCORE_OK) { lua_pushinteger(L, (int)r); lua_pushnil(L); return 2; }
    uint8_t* buffer = (uint8_t*)lua_newuserdata(L, needed);
    r = simcore_save(*world, buffer, needed);
    lua_pushinteger(L, (int)r);
    if (r == SIMCORE_OK) {
        lua_pushlstring(L, (const char*)buffer, needed);
        return 2;
    }
    lua_pushnil(L);
    return 2;
}

static int Load(lua_State* L) {
    simcore_world_t** world = CheckWorld(L);
    if (!world || !*world) { lua_pushinteger(L, SIMCORE_ERR_NOT_INITIALIZED); lua_pushnil(L); return 2; }
    size_t len = 0;
    const char* data = luaL_checklstring(L, 2, &len);
    simcore_result_t r = simcore_load(*world, (const uint8_t*)data, len);
    lua_pushinteger(L, (int)r);
    lua_pushnil(L);
    return 2;
}

static int Sha256(lua_State* L) {
    size_t len = 0;
    const char* data = luaL_checklstring(L, 1, &len);
    uint8_t hash[32];
    simcore_result_t r = simcore_sha256((const uint8_t*)data, len, hash);
    lua_pushinteger(L, (int)r);
    if (r == SIMCORE_OK) {
        lua_pushlstring(L, (const char*)hash, 32);
        return 2;
    }
    lua_pushnil(L);
    return 2;
}

/* Rückgabe ist immer (Status, Handle). Der Handle liegt als Userdata auf dem
   Stack, damit Lua die Lebensdauer über __gc führt. */
static int Create(lua_State* L) {
    simcore_world_t** world = (simcore_world_t**)lua_newuserdata(L, sizeof(simcore_world_t*));
    *world = NULL;
    luaL_getmetatable(L, WORLD_METATABLE);
    lua_setmetatable(L, -2);
    simcore_result_t r = simcore_create(world);
    lua_pushinteger(L, (int)r);
    if (r != SIMCORE_OK) {
        lua_pushnil(L);
        return 2;
    }
    lua_pushvalue(L, -2);
    return 2;
}

static int Destroy(lua_State* L) {
    simcore_world_t** world = CheckWorld(L);
    if (!world || !*world) {
        lua_pushinteger(L, SIMCORE_ERR_INVALID_ARG);
        lua_pushnil(L);
        return 2;
    }
    simcore_result_t r = simcore_destroy(*world);
    if (r != SIMCORE_OK) {
        lua_pushinteger(L, (int)r);
        lua_pushnil(L);
        return 2;
    }
    *world = NULL;
    lua_pushinteger(L, SIMCORE_OK);
    lua_pushnil(L);
    return 2;
}

static const luaL_Reg ExtensionMethods[] = {
    {"create", Create},
    {"destroy", Destroy},
    {"init_world", InitWorld},
    {"dispatch", Dispatch},
    {"tick", Tick},
    {"get_tick", GetTick},
    {"get_resource", GetResource},
    {"get_site_resource", GetSiteResource},
    {"get_site_count", GetSiteCount},
    {"get_site_info", GetSiteInfo},
    {"get_hash", GetHash},
    {"save", Save},
    {"load", Load},
    {"sha256", Sha256},
    {0, 0}
};

static void LuaInit(lua_State* L) {
    int top = lua_gettop(L);
    luaL_newmetatable(L, WORLD_METATABLE);
    lua_pushcfunction(L, DestroyHandle);
    lua_setfield(L, -2, "__gc");
    lua_pop(L, 1);
    /* luaL_newlib statt luaL_register: seit Lua 5.2 die einzige Variante. */
    luaL_newlib(L, ExtensionMethods);
    lua_setglobal(L, "simcore");
    assert(top == lua_gettop(L));
}

static dmExtension::Result AppInitializeSimCore(dmExtension::AppParams* params) {
    (void)params;
    return dmExtension::RESULT_OK;
}

static dmExtension::Result AppFinalizeSimCore(dmExtension::AppParams* params) {
    (void)params;
    return dmExtension::RESULT_OK;
}

static dmExtension::Result InitializeSimCore(dmExtension::Params* params) {
    LuaInit(params->m_L);
    return dmExtension::RESULT_OK;
}

static dmExtension::Result UpdateSimCore(dmExtension::Params* params) {
    (void)params;
    return dmExtension::RESULT_OK;
}

static dmExtension::Result FinalizeSimCore(dmExtension::Params* params) {
    (void)params;
    return dmExtension::RESULT_OK;
}

DM_DECLARE_EXTENSION(SimCore, "simcore", AppInitializeSimCore, AppFinalizeSimCore, InitializeSimCore, UpdateSimCore, 0, FinalizeSimCore);

} /* namespace dmSimCore */
