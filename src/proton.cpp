// ---------------------------------------------------------------------
// proton.cpp (ion)
//
// Copyright © 2026-2027 elmerucr. All rights reserved.
// ---------------------------------------------------------------------

#include "proton.hpp"

#include <cstdint>

#include "host.hpp"
#include "system.hpp"
#include "vdc.hpp"

int proton_t::l_clear(lua_State *L)
{
    auto *sys = static_cast<system_t *>(lua_touserdata(L, lua_upvalueindex(1)));
    if (!sys) return 0;

    const uint8_t col = static_cast<uint8_t>(luaL_checkinteger(L, 1));

    sys->vdc->clear(col);

    return 0;
}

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

int proton_t::l_cart_boot(lua_State *L)
{
    auto *sys = static_cast<system_t *>(lua_touserdata(L, lua_upvalueindex(1)));
    if (sys) sys->request_boot();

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
{}

proton_t::~proton_t()
{
    shutdown();
}

void proton_t::init()
{
    sys->msg("[proton] init %s\n", LUA_RELEASE);
    L = luaL_newstate();
    if (!L) {
        sys->msg("[proton] Failed to create lua_State\n");
        return;
    }

    open_safe_libs(L);

    lua_pushlightuserdata(L, sys);
    lua_pushcclosure(L, l_clear, 1);
    lua_setglobal(L, "clear");

    lua_pushlightuserdata(L, sys);
    lua_pushcclosure(L, l_line, 1);
    lua_setglobal(L, "line");

    lua_pushlightuserdata(L, sys);
    lua_pushcclosure(L, l_pset, 1);
    lua_setglobal(L, "pset");

    lua_pushlightuserdata(L, sys);
    lua_pushcclosure(L, l_text, 1);
    lua_setglobal(L, "text");

    lua_pushlightuserdata(L, sys);
    lua_pushcclosure(L, l_cart_boot, 1);
    lua_setglobal(L, "cart_boot");
}

void proton_t::shutdown()
{
    if (L) {
        sys->msg("[proton] shutdown\n");
        lua_close(L);
        L = nullptr;
    }
}

void proton_t::reset()
{
    shutdown();
    init();
}

bool proton_t::finish(int status)
{
    if (status == LUA_OK) {
        return true;
    }
    const char *message = lua_tostring(L, -1);
    last_error = message ? message : "unknown Lua error";
    lua_pop(L, 1);
    sys->msg("[proton] %s\n", last_error.c_str());
    return false;
}

bool proton_t::run_string(const char *code)
{
    if (!L || !code) {
        return false;
    }

    return finish(luaL_dostring(L, code));
}

bool proton_t::check_cart(std::span<const uint8_t> code)
{
    if (!L) {
        return false;
    }

    const int status = luaL_loadbufferx(L, reinterpret_cast<const char *>(code.data()), code.size(), "@main.lua", "t");
    if (status != LUA_OK) {
        return finish(status);
    }
    lua_pop(L, 1);      // discard the compiled chunk
    return true;
}

bool proton_t::run_cart(std::span<const uint8_t> code)
{
    if (!L) {
        return false;
    }

    // a cartridge has no business booting itself again
    lua_pushnil(L);
    lua_setglobal(L, "cart_boot");

    int status = luaL_loadbufferx(L, reinterpret_cast<const char *>(code.data()), code.size(), "@main.lua", "t");
    if (status == LUA_OK) {
        status = lua_pcall(L, 0, 0, 0);
    }
    return finish(status);
}

bool proton_t::call(const char *func_name, const char *arg)
{
    if (!L || !func_name) {
        return true;
    }

    lua_getglobal(L, func_name);
    if (!lua_isfunction(L, -1)) {
        lua_pop(L, 1);
        return true;
    }

    if (arg) {
        lua_pushstring(L, arg);
    }

    return finish(lua_pcall(L, arg ? 1 : 0, 0, 0));
}
