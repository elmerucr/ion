// ---------------------------------------------------------------------
// hud.cpp (ion)
//
// Copyright © 2026 elmerucr. All rights reserved.
// ---------------------------------------------------------------------

#include <algorithm>
#include <cstdarg>
#include <cstdio>

#include "hud.hpp"
#include "fonts.hpp"
#include "stats.hpp"
#include "system.hpp"

hud_t::hud_t(system_t *system) : sys(system)
{
    chars.fill(0x00);
    //colors.fill(0x0c);
}

void hud_t::redraw()
{
    constexpr uint32_t BACKGROUND = (palette[0xc2] & 0x7fffffff);
    //constexpr uint32_t BACKGROUND = 0x80000000;     // translucent black, as before
    constexpr int FONT_HEADER = 16;                 // bytes before the first glyph

    printf(1, 1, 0xc8, 32, "%s version %s.%s\n\ndebug screen", APP_NAME, APP_YEAR, APP_DATE);
    printf(1, 5, 0xc8, 50, "%s", sys->stats->summary());

    const int x_pos = 40;
    const int y_pos = 9;
    for (int y = 0; y < log.rows; y++) {
        for (int x = 0; x < log.columns; x++) {
            if (
                ((x_pos + x) >= 0) &&
                ((x_pos + x) < COLUMNS) &&
                ((y_pos + y) >= 0) &&
                ((y_pos + y) < ROWS)
            ) {
                chars[((y_pos + y) * COLUMNS) + (x_pos + x)] = log.chars[(y * log.columns) + x];
                colors[((y_pos + y) * COLUMNS) + (x_pos + x)] = log.colors[(y * log.columns) + x];
            }
        }
    }

    const uint8_t *glyphs = font_cbm_8x8_data + FONT_HEADER;
    uint32_t *base = buffer.data();

    for (int row = 0; row < ROWS; ++row) {
        for (int col = 0; col < COLUMNS; ++col) {
            const int cell = (row * COLUMNS) + col;
            const uint8_t ch = chars[cell];

            uint32_t *dst = base + ((row * 8) * WIDTH) + (col * 8);

            if (ch == 0) {                                  // empty cell: fully transparent
                for (int y = 0; y < 8; ++y, dst += WIDTH) {
                    std::fill_n(dst, 8, 0x00000000u);
                }
                continue;
            }

            const uint8_t *glyph = glyphs + (64 * ch);
            const uint32_t fg = palette[colors[cell]];

            for (int y = 0; y < 8; ++y) {
                for (int x = 0; x < 8; ++x) {
                    dst[x] = glyph[x] ? fg : BACKGROUND;    // other chars keep the translucent 0x40000000
                }
                glyph += 8;
                dst += WIDTH;
            }
        }
    }
}

void hud_t::printf(int col, int row, uint8_t color, int width, const char *fmt, ...)
{
    char buf[(COLUMNS * ROWS) + 1];

    va_list ap;
    va_start(ap, fmt);
    const int n = std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n < 0 || width <= 0) return;

    const int len = std::min<int>(n, sizeof buf - 1);
    const int end = std::min(col + width, COLUMNS);          // exclusive right edge

    int c = col, r = row;

    auto put = [&](uint8_t ch) {
        if (r >= 0 && r < ROWS && c >= 0 && c < COLUMNS) {
            const int cell = (r * COLUMNS) + c;
            chars[cell]  = ch;
            colors[cell] = color;
        }
    };
    auto pad_row = [&] { for (; c < end; ++c) put(' '); };

    for (int i = 0; i < len && r < ROWS; ++i) {
        const unsigned char ch = static_cast<unsigned char>(buf[i]);

        if (ch == '\n') { pad_row(); c = col; ++r; continue; }

        if (c >= end) {                                      // deferred wrap
            c = col; ++r;
            if (r >= ROWS) break;
        }

        if (ch == '\t') {
            const int stop = std::min(col + (((c - col) + 4) & ~3), end);
            for (; c < stop; ++c) put(' ');
            continue;
        }

        put(ch);
        ++c;
    }

    if (r < ROWS && c > col) pad_row();                      // last row written on
}
