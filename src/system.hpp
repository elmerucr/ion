// ---------------------------------------------------------------------
// system.hpp (ion)
//
// Copyright © 2026-2027 elmerucr. All rights reserved.
// ---------------------------------------------------------------------

#ifndef SYSTEM_HPP
#define SYSTEM_HPP

#include <chrono>
#include <cstdarg>
#include <cstdint>
#include <string>
#include <vector>

#include "common.hpp"
#include "sound.hpp"
#include "timer.hpp"
#include "vdc.hpp"

class host_t;
class hud_t;
class proton_t;
class stats_t;
class storage_t;

class system_t {
private:
    std::chrono::time_point<std::chrono::steady_clock> system_start_time;
    std::chrono::time_point<std::chrono::steady_clock> end_of_frame_time;
    bool running;

    std::array <sprite_t, 1024> sprite_pool{};
    int next_sprite{};
    int font_cbm_8x8;
    int font_4x8;
    int hero;

    std::string cart_path;          // last requested cartridge, empty if none
    bool reset_pending{false};
    bool insert_pending{false};
    bool cold_reset_pending{false};
    void cold_reset();
    void handle_pending_requests();

    bool boot_pending{false};       // base.lua called cart_boot()
    bool cart_running{false};       // main.lua has been started
    std::string cart_failure;       // runtime error to act upon, empty if none
    void insert_cart();
    void handle_pending_boot();
    void handle_cart_failure();
    void eject_with_error(const std::string &message);

public:
    system_t();
    ~system_t();

    // RAM holding tilemaps, sprite sheets, and
    // general data addressed by byte offsets (`0 .. RAM_SIZE - 1`).
    std::vector<uint8_t> ram;

    host_t       *host{};
    hud_t        *hud{};
    proton_t     *proton{};
	sound_ic     *sound{};
    stats_t      *stats{};
    storage_t    *storage{};
    ion_timer timers[4];
    vdc_t        *vdc{};

    void reset();

    // These are acted upon at the top of the next frame
    void request_insert(const char *path);
    void request_reset() { reset_pending = true; }
    void request_cold_reset() { cold_reset_pending = true; }
    void request_boot() { boot_pending = true; }

    void run();

    uint32_t alloc_ptr;
    uint32_t bump(uint32_t size, uint32_t align = 16);

    int sprite_get_handle() {
        if (next_sprite == sprite_pool.size()) return -1;
        return next_sprite++;
    }

    int msg(const char *format, ...);
};

#endif // SYSTEM_HPP
