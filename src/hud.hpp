// ---------------------------------------------------------------------
// hud.hpp (ion)
//
// Copyright © 2026 elmerucr. All rights reserved.
// ---------------------------------------------------------------------

#ifndef HUD_HPP
#define HUD_HPP

#include <array>
#include <cstdint>
#include <memory>
#include <new>
#include <vector>

#include "common.hpp"

class system_t;
class terminal_t;

class hud_t {
private:
    system_t *sys;

    static constexpr int COLUMNS = HUD_WIDTH / 8;
    static constexpr int ROWS    = HUD_HEIGHT / 8;

    alignas(64) std::array<uint8_t, COLUMNS * ROWS> chars{};
    alignas(64) std::array<uint8_t, COLUMNS * ROWS> colors{};

    void copy_terminal(terminal_t *, int x, int y);

public:
    explicit hud_t(system_t *system);
    ~hud_t();

    terminal_t *general_info{};
    terminal_t *stats{};
    terminal_t *console{};

    void redraw();

    std::vector<uint32_t> buffer = std::vector<uint32_t>(HUD_WIDTH * HUD_HEIGHT);   // zero-initialized
};

#endif // HUD_HPP
