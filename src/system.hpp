// ---------------------------------------------------------------------
// system.hpp (ion)
//
// Copyright © 2026 elmerucr. All rights reserved.
// ---------------------------------------------------------------------

#ifndef SYSTEM_HPP
#define SYSTEM_HPP

#include <chrono>
#include <cstdarg>
#include <cstdint>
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
