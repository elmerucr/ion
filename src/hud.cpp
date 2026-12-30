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
#include "terminal.hpp"

hud_t::hud_t(system_t *system) : sys(system)
{
    chars.fill(0x00);
    //colors.fill(0x0c);

    general_info = new terminal_t(78, 1);
    general_info->clear();
    general_info->printf("%s version %s.%s  -  debug screen", APP_NAME, APP_YEAR, APP_DATE);
    copy_terminal(general_info, 1, 1);

    stats = new terminal_t(78, 3);

    console = new terminal_t(78, 28);
    console->clear();
}

hud_t::~hud_t()
{
    delete console;
    delete stats;
    delete general_info;
}

void hud_t::redraw()
{
    constexpr uint32_t BACKGROUND = (palette[0x02] & 0x00ffffff) | 0x90000000;
    constexpr int FONT_HEADER = 16;                 // bytes before the first glyph

    stats->clear();
    stats->printf("%s", sys->stats->summary());
    copy_terminal(stats, 1, 3);

    copy_terminal(console, 1, 7);

    const uint8_t *glyphs = font_cbm_8x8_data + FONT_HEADER;
    uint32_t *base = buffer.data();

    for (int row = 0; row < ROWS; ++row) {
        for (int col = 0; col < COLUMNS; ++col) {
            const int cell = (row * COLUMNS) + col;
            const uint8_t ch = chars[cell];

            uint32_t *dst = base + ((row * 8) * HUD_WIDTH) + (col * 8);

            if (ch == 0) {                                  // empty cell: fully transparent
                for (int y = 0; y < 8; ++y, dst += HUD_WIDTH) {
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
                dst += HUD_WIDTH;
            }
        }
    }
}

void hud_t::copy_terminal(terminal_t *t, int x_pos, int y_pos)
{
    for (int y = 0; y < t->rows; y++) {
        for (int x = 0; x < t->columns; x++) {
            if (
                ((x_pos + x) >= 0) &&
                ((x_pos + x) < COLUMNS) &&
                ((y_pos + y) >= 0) &&
                ((y_pos + y) < ROWS)
            ) {
                chars[((y_pos + y) * COLUMNS) + (x_pos + x)] = t->chars[(y * t->columns) + x];
                colors[((y_pos + y) * COLUMNS) + (x_pos + x)] = t->colors[(y * t->columns) + x];
            }
        }
    }
}
