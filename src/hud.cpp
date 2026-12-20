// ---------------------------------------------------------------------
// hud.cpp (triton)
//
// Copyright © 2026 elmerucr. All rights reserved.
// ---------------------------------------------------------------------

#include <algorithm>
#include <cstdarg>
#include <cstdio>

#include "hud.hpp"
#include "fonts.hpp"

hud_t::hud_t(system_t *system) : sys(system)
{
    chars.fill(0x00);
    colors.fill(0x0c);

    printf(16, 7, 0xc8, "%s version %s.%s\ndebug hud", APP_NAME, APP_YEAR, APP_DATE);
}

void hud_t::redraw()
{
    constexpr uint32_t BACKGROUND = 0x80000000;     // translucent black, as before
    constexpr int FONT_HEADER = 16;                 // bytes before the first glyph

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

void hud_t::printf(int col, int row, uint8_t color, const char *fmt, ...)
{
    char buf[(COLUMNS * ROWS) + 1];                  // a whole screen fits, so no truncation

    va_list ap;
    va_start(ap, fmt);
    const int n = std::vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n < 0) return;                               // encoding error

    const int len = std::min<int>(n, sizeof buf - 1);
    int c = col, r = row;

    for (int i = 0; i < len && r < ROWS; ++i) {
        const unsigned char ch = static_cast<unsigned char>(buf[i]);

        if (ch == '\n') { c = col; ++r; continue; }  // back to the starting column
        if (ch == '\t') { c = (c + 4) & ~3; continue; }

        if (r >= 0 && c >= 0 && c < COLUMNS) {       // clip, no wrap or scroll
            const int cell = (r * COLUMNS) + c;
            chars[cell]  = ch;
            colors[cell] = color;
        }
        ++c;
    }
}
