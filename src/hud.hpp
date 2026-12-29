// ---------------------------------------------------------------------
// hud.hpp (ion)
//
// Copyright © 2026 elmerucr. All rights reserved.
// ---------------------------------------------------------------------

#ifndef HUD_HPP
#define HUD_HPP

#include <array>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <vector>

#include "common.hpp"

static constexpr int WIDTH  = 2 * PIXELS_PER_SCANLINE;
static constexpr int HEIGHT = 2 * SCANLINES;

class system_t;
class terminal_t;

class hud_t {
private:
    system_t *sys;

    static constexpr int COLUMNS = WIDTH / 8;
    static constexpr int ROWS    = HEIGHT / 8;

    alignas(64) std::array<uint8_t, COLUMNS * ROWS> chars{};
    alignas(64) std::array<uint8_t, COLUMNS * ROWS> colors{};

    void copy_terminal(terminal_t *, int x, int y);

public:
    explicit hud_t(system_t *system);
    ~hud_t();

    // Writes formatted text into the character grid starting at (col, row).
    void printf(int col, int row, uint8_t color, int width, const char *fmt, ...) PRINTF_LIKE(6, 7);

    terminal_t *general_info{};
    terminal_t *stats{};
    terminal_t *terminal{};

    void redraw();

    std::vector<uint32_t> buffer = std::vector<uint32_t>(WIDTH * HEIGHT);   // zero-initialized
};

#endif // HUD_HPP
