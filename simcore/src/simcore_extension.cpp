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
    simcore_result_t r = simcore_init(*world, &cfg);
    lua_pushinteger(L, (int)r);
    return 1;
}

static int Dispatch(lua_State* L) {

    simcore_world_t** world = CheckWorld(L);
    if (!world || !*world) { lua_pushinteger(L, SIMCORE_ERR_NOT_INITIALIZED); return 1; }
    lua_Integer raw_cmd = luaL_checkinteger(L, 2);
    if (raw_cmd < SIMCORE_CMD_INIT_WORLD || raw_cmd > SIMCORE_CMD_CONSUME_LOT) { lua_pushinteger(L, SIMCORE_ERR_INVALID_ARG); return 1; }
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

static int Create(lua_State* L) {
    simcore_world_t** handle=(simcore_world_t**)lua_newuserdata(L,sizeof(*handle));
    *handle=0;
    simcore_result_t result=simcore_create(handle);
    if(result!=SIMCORE_OK){lua_pushinteger(L,(lua_Integer)result);lua_pushnil(L);return 2;}
    luaL_getmetatable(L,WORLD_METATABLE);
    lua_setmetatable(L,-2);
    lua_pushinteger(L,SIMCORE_OK);
    lua_insert(L,-2);
    return 2;
}

static int Destroy(lua_State* L) {
    simcore_world_t** handle = CheckWorld(L);
    if (!handle || !*handle) {
        lua_pushinteger(L, SIMCORE_ERR_NOT_INITIALIZED);
        lua_pushnil(L);
        return 2;
    }
    return DestroyHandle(L);
}

static const luaL_reg ExtensionMethods[] = {
    {"create", Create},
    {"destroy", Destroy},
    {"init_world", InitWorld},
    {"dispatch", Dispatch},
    {"tick", Tick},
    {"get_tick", GetTick},
    {"get_resource", GetResource},
    {"get_site_resource", GetSiteResource},
    {"get_site_count", GetSiteCount},
    {"get_hash", GetHash},
    {0, 0}
};

static void LuaInit(lua_State* L) {
    int top = lua_gettop(L);
    luaL_newmetatable(L, WORLD_METATABLE);
    lua_pushcfunction(L, DestroyHandle);
    lua_setfield(L, -2, "__gc");
    lua_pop(L, 1);
    luaL_newlib(L, ExtensionMethods);
    lua_pop(L, 1);
    assert(top == lua_gettop(L));
}

static dmExtension::Result AppInitializeSimCore(dmExtension::AppParams* params) {
    return dmExtension::RESULT_OK;
}

static dmExtension::Result AppFinalizeSimCore(dmExtension::AppParams* params) {
    return dmExtension::RESULT_OK;
}

static dmExtension::Result InitializeSimCore(dmExtension::Params* params) {
    LuaInit(params->m_L);
    return dmExtension::RESULT_OK;
}

static dmExtension::Result UpdateSimCore(dmExtension::Params* params) {
    return dmExtension::RESULT_OK;
}

static dmExtension::Result FinalizeSimCore(dmExtension::Params* params) {
    return dmExtension::RESULT_OK;
}

DM_DECLARE_EXTENSION(SimCore, "simcore", AppInitializeSimCore, AppFinalizeSimCore, InitializeSimCore, UpdateSimCore, 0, FinalizeSimCore);

} /* namespace dmSimCore */
