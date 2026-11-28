#include <dmsdk/dmsdk.h>
#include <dmsdk/sdk.h>
#include <dmsdk/extension.h>
#include <lua.h>
#include <lualib.h>
#include <lauxlib.h>

#include "simcore.h"

/* -------------------------------------------------------------
 * SimCore Native Extension für Defold.
 * Schlanke C-kompatible Brücke zwischen Lua und dem C++-Simulationskern.
 * Keine STL-Container, keine Exceptions, keine C++-Objekte als ABI.
 * ------------------------------------------------------------- */

namespace dmSimCore {

static int InitWorld(lua_State* L) {
    DM_LUA_STACK_CHECK(L, 2);
    /* Opaque Handle aus dem ersten Argument lesen (lightuserdata) */
    simcore_world_t* world = (simcore_world_t*)lua_touserdata(L, 1);
    if (!world) {
        lua_pushnil(L);
        lua_pushstring(L, "invalid world handle");
        return 2;
    }
    simcore_config_t cfg;
    cfg.seed = (uint64_t)luaL_checkinteger(L, 2);
    cfg.tick_length = (int32_t)luaL_optinteger(L, 3, 10);
    simcore_result_t r = simcore_init(world, &cfg);
    lua_pushinteger(L, (int)r);
    return 1;
}

static int Dispatch(lua_State* L) {
    DM_LUA_STACK_CHECK(L, 2);
    simcore_world_t* world = (simcore_world_t*)lua_touserdata(L, 1);
    if (!world) {
        lua_pushnil(L);
        lua_pushstring(L, "invalid world handle");
        return 2;
    }
    simcore_command_t_payload cmd;
    cmd.cmd = (simcore_command_t)luaL_checkinteger(L, 2);
    cmd.arg1 = (int64_t)luaL_checkinteger(L, 3);
    cmd.arg2 = (int64_t)luaL_checkinteger(L, 4);
    cmd.arg3 = (int64_t)luaL_checkinteger(L, 5);
    simcore_result_t r = simcore_dispatch(world, &cmd);
    lua_pushinteger(L, (int)r);
    return 1;
}

static int Tick(lua_State* L) {
    DM_LUA_STACK_CHECK(L, 2);
    simcore_world_t* world = (simcore_world_t*)lua_touserdata(L, 1);
    if (!world) {
        lua_pushnil(L);
        lua_pushstring(L, "invalid world handle");
        return 2;
    }
    int32_t count = (int32_t)luaL_optinteger(L, 2, 1);
    simcore_result_t r = simcore_tick(world, count);
    lua_pushinteger(L, (int)r);
    return 1;
}

static int GetTick(lua_State* L) {
    DM_LUA_STACK_CHECK(L, 2);
    simcore_world_t* world = (simcore_world_t*)lua_touserdata(L, 1);
    if (!world) {
        lua_pushnil(L);
        lua_pushstring(L, "invalid world handle");
        return 2;
    }
    int64_t tick = 0;
    simcore_result_t r = simcore_get_tick(world, &tick);
    lua_pushinteger(L, (int)r);
    lua_pushinteger(L, (lua_Integer)tick);
    return 2;
}

static int GetResource(lua_State* L) {
    DM_LUA_STACK_CHECK(L, 2);
    simcore_world_t* world = (simcore_world_t*)lua_touserdata(L, 1);
    if (!world) {
        lua_pushnil(L);
        lua_pushstring(L, "invalid world handle");
        return 2;
    }
    int res = (int)luaL_checkinteger(L, 2);
    int64_t amount = 0;
    simcore_result_t r = simcore_get_resource(world, (simcore_resource_t)res, &amount);
    lua_pushinteger(L, (int)r);
    lua_pushinteger(L, (lua_Integer)amount);
    return 2;
}

static int GetHash(lua_State* L) {
    DM_LUA_STACK_CHECK(L, 2);
    simcore_world_t* world = (simcore_world_t*)lua_touserdata(L, 1);
    if (!world) {
        lua_pushnil(L);
        lua_pushstring(L, "invalid world handle");
        return 2;
    }
    uint8_t hash[32];
    simcore_result_t r = simcore_get_hash(world, hash);
    lua_pushinteger(L, (int)r);
    lua_pushlstring(L, (const char*)hash, 32);
    return 2;
}

static int Create(lua_State* L) {
    DM_LUA_STACK_CHECK(L, 2);
    simcore_world_t* world = NULL;
    simcore_result_t r = simcore_create(&world);
    lua_pushinteger(L, (int)r);
    if (r == SIMCORE_OK) {
        /* World-Pointer als lightuserdata zurückgeben (opaque Handle) */
        lua_pushlightuserdata(L, world);
    } else {
        lua_pushnil(L);
    }
    return 2;
}

static int Destroy(lua_State* L) {
    DM_LUA_STACK_CHECK(L, 0);
    simcore_world_t* world = (simcore_world_t*)lua_touserdata(L, 1);
    if (world) {
        simcore_destroy(world);
        /* WICHTIG: lightuserdata-Handle kann nicht invalidiert werden.
         * Der an Lua zurueckgegebene Zeiger zeigt nach diesem Aufruf auf
         * freigegebenen Speicher. Lua darf den Handle nicht wiederverwenden.
         * Siehe https://github.com/vannon091118/where-we-are/pull/4#review-security */
    }
    return 0;
}

static const luaL_reg ExtensionMethods[] = {
    {"create", Create},
    {"destroy", Destroy},
    {"init_world", InitWorld},
    {"dispatch", Dispatch},
    {"tick", Tick},
    {"get_tick", GetTick},
    {"get_resource", GetResource},
    {"get_hash", GetHash},
    {0, 0}
};

static void LuaInit(lua_State* L) {
    int top = lua_gettop(L);
    luaL_register(L, "simcore", ExtensionMethods);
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
