// ---------------------------------------------------------------------
// proton.cpp (ion)
//
// Copyright © 2026 elmerucr. All rights reserved.
// ---------------------------------------------------------------------

#include "proton.hpp"

#include <cstdint>
#include <iostream>

#include "host.hpp"
#include "system.hpp"
#include "vdc.hpp"

int proton_t::l_line(lua_State *L)
{
    auto *sys = static_cast<system_t *>(lua_touserdata(L, lua_upvalueindex(1)));
    if (!sys) return 0;

    const int16_t x0 = static_cast<int16_t>(luaL_checkinteger(L, 1));
    const int16_t y0 = static_cast<int16_t>(luaL_checkinteger(L, 2));
    const int16_t x1 = static_cast<int16_t>(luaL_checkinteger(L, 3));
    const int16_t y1 = static_cast<int16_t>(luaL_checkinteger(L, 4));
    const uint8_t col = static_cast<uint8_t>(luaL_checkinteger(L, 5));

    sys->vdc->line(x0, y0, x1, y1, col);

    return 0;
}

int proton_t::l_pset(lua_State *L)
{
    auto *sys = static_cast<system_t *>(lua_touserdata(L, lua_upvalueindex(1)));
    if (!sys) return 0;

    const int16_t x = static_cast<int16_t>(luaL_checkinteger(L, 1));
    const int16_t y = static_cast<int16_t>(luaL_checkinteger(L, 2));
    const uint8_t col = static_cast<uint8_t>(luaL_checkinteger(L, 3));

    sys->vdc->pset(x, y, col);

    return 0;
}

int proton_t::l_text(lua_State *L)
{
    auto *sys = static_cast<system_t *>(lua_touserdata(L, lua_upvalueindex(1)));
    if (!sys) return 0;

    const int16_t x = static_cast<int16_t>(luaL_checkinteger(L, 1));
    const int16_t y = static_cast<int16_t>(luaL_checkinteger(L, 2));
    const char *str = static_cast<const char *>(luaL_checkstring(L, 3));
    const uint8_t tint = static_cast<uint8_t>(luaL_checkinteger(L, 4));

    sys->vdc->text(x, y, str, tint);

    return 0;
}

namespace {

void open_safe_libs(lua_State *L)
{
    static const luaL_Reg libs[] = {
        {"_G",            luaopen_base},
        {LUA_TABLIBNAME,  luaopen_table},
        {LUA_STRLIBNAME,  luaopen_string},
        {LUA_MATHLIBNAME, luaopen_math},
        {nullptr, nullptr}
    };
    for (const luaL_Reg *lib = libs; lib->func; ++lib) {
        luaL_requiref(L, lib->name, lib->func, 1);
        lua_pop(L, 1);
    }

    // The base library still exposes filesystem access
    for (const char *name : {"dofile", "loadfile"}) {
        lua_pushnil(L);
        lua_setglobal(L, name);
    }
}

}

proton_t::proton_t(system_t *owner)
    : L(nullptr)
    , sys(owner)
{
    sys->msg("[proton] Using %s\n", LUA_RELEASE);
    init();
}

proton_t::~proton_t()
{
    shutdown();
}

void proton_t::shutdown()
{
    if (L) {
        lua_close(L);
        L = nullptr;
    }
}

void proton_t::init()
{
    L = luaL_newstate();
    if (!L) {
        std::cerr << "[proton] Failed to create lua_State\n";
        return;
    }

    open_safe_libs(L);

    lua_pushlightuserdata(L, sys);
    lua_pushcclosure(L, l_line, 1);
    lua_setglobal(L, "line");

    lua_pushlightuserdata(L, sys);
    lua_pushcclosure(L, l_pset, 1);
    lua_setglobal(L, "pset");

    lua_pushlightuserdata(L, sys);
    lua_pushcclosure(L, l_text, 1);
    lua_setglobal(L, "text");
}

void proton_t::reset()
{
    sys->msg("[proton] reset\n");
    shutdown();
    init();
}

bool proton_t::run_string(const char *code)
{
    if (!L || !code) {
        return false;
    }

    if (luaL_dostring(L, code) != LUA_OK) {
        std::cerr << "Lua error: " << lua_tostring(L, -1) << "\n";
        lua_pop(L, 1);
        return false;
    }

    return true;
}

void proton_t::call(const char *func_name)
{
    if (!L || !func_name) {
        return;
    }

    lua_getglobal(L, func_name);
    if (!lua_isfunction(L, -1)) {
        lua_pop(L, 1);
        return;
    }

    if (lua_pcall(L, 0, 0, 0) != LUA_OK) {
        std::cerr << "Lua callback error: " << lua_tostring(L, -1) << "\n";
        lua_pop(L, 1);
    }
}
