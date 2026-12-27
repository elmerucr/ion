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

class terminal_t {
public:
    int     columns;
    int     rows;
    int     size;
    uint8_t *chars;
    uint8_t *colors;
    int     cursor_pos = 0;
    uint8_t cursor_color = 0x07;
    terminal_t(int c = 32, int r = 32) :
        columns(c),
        rows(r),
        size(c * r),
        chars(new (std::align_val_t{64}) uint8_t[size]()), // () zero-initializes
        colors(new (std::align_val_t{64}) uint8_t[size]()) // () zero-initializes
    {
        for (int i=0; i<size; i++) {
            chars[i]  = i % 256;
            colors[i] = i % 256;
        }
    }
};

class hud_t {
private:
    system_t *sys;

    static constexpr int COLUMNS = WIDTH / 8;
    static constexpr int ROWS    = HEIGHT / 8;

    alignas(64) std::array<uint8_t, COLUMNS * ROWS> chars{};
    alignas(64) std::array<uint8_t, COLUMNS * ROWS> colors{};

    terminal_t log;

public:
    explicit hud_t(system_t *system);

    // Writes formatted text into the character grid starting at (col, row).
    void printf(int col, int row, uint8_t color, int width, const char *fmt, ...) PRINTF_LIKE(6, 7);

    void redraw();

    std::vector<uint32_t> buffer = std::vector<uint32_t>(WIDTH * HEIGHT);   // zero-initialized
};

#endif // HUD_HPP
