// ---------------------------------------------------------------------
// proton.hpp (ion)
//
// Copyright © 2026-2027 elmerucr. All rights reserved.
// ---------------------------------------------------------------------

#ifndef PROTON_HPP
#define PROTON_HPP

#include <lua.hpp>
#include <span>
#include <string>
#include <cstdint>

class system_t;

class proton_t {
private:
    lua_State *L;
    system_t  *sys;
    std::string last_error;

    static int l_clear(lua_State *L);
    static int l_line(lua_State *L);
    static int l_pset(lua_State *L);
    static int l_text(lua_State *L);
    static int l_cart_boot(lua_State *L);

    bool finish(int status);        // handles result of load and/or call

    void init();
    void shutdown();

public:
    explicit proton_t(system_t *owner);
    ~proton_t();

    void reset();

    proton_t(const proton_t &) = delete;
    proton_t &operator=(const proton_t &) = delete;

    bool run_string(const char *code);

    // Compiles main.lua without running it, to catch syntax errors
    bool check_cart(std::span<const uint8_t> code);

    // Runs main.lua (text only, no bytecode). Removes cart_boot() first.
    bool run_cart(std::span<const uint8_t> code);

    // Calls a global function if it exists, optionally with a string argument.
    // Returns false only if the function raised an error.
    bool call(const char *func_name, const char *arg = nullptr);

    // Message of the last failed run_string(), run_cart() or call()
    const std::string &error() const { return last_error; }
};

#endif // PROTON_HPP
