// ---------------------------------------------------------------------
// hud.hpp (triton)
//
// Copyright © 2026 elmerucr. All rights reserved.
// ---------------------------------------------------------------------

#ifndef HUD_HPP
#define HUD_HPP

#include <array>
#include <cstdint>

#include "common.hpp"

class system_t;

class hud_t {
private:
    system_t *sys;

    static constexpr int COLUMNS = (2 * PIXELS_PER_SCANLINE) / 8;
    static constexpr int ROWS    = (2 * SCANLINES) / 8;

    alignas(64) std::array<uint8_t, COLUMNS * ROWS> chars{};
    alignas(64) std::array<uint8_t, COLUMNS * ROWS> colors{};

public:
    explicit hud_t(system_t *system);
    ~hud_t();

    void redraw();

    uint32_t *buffer;
};

#endif // HUD_HPP
