// ---------------------------------------------------------------------
// hud.cpp (triton)
//
// Copyright © 2026 elmerucr. All rights reserved.
// ---------------------------------------------------------------------

#include "hud.hpp"
#include "fonts.hpp"

hud_t::hud_t(system_t *system) : sys(system)
{
    chars.fill(0x40);
    colors.fill(0x0e);

    buffer = new uint32_t[2 * PIXELS_PER_SCANLINE * 2 * SCANLINES];

    // for (int x=0; x<(2 * PIXELS_PER_SCANLINE); x++) {
    //     for (int y=0; y<(2 * SCANLINES); y++) {
    //         buffer[(y * 2 * PIXELS_PER_SCANLINE) + x] = 0x40000000;
    //     }
    // }

    for (int i=0; i<ROWS*COLUMNS; i++) {
        chars[i] = i % 256;
        colors[i] = i % 256;
    }
}

hud_t::~hud_t()
{
    delete [] buffer;
}

void hud_t::redraw()
{
    for (int y=0; y<(2 * SCANLINES); y++) {

        int row = y >> 3;
        int y_in_char = y % 8;

        for (int x=0; x<(2 * PIXELS_PER_SCANLINE); x++) {

            int col = x >> 3;
            int x_in_char = x % 8;

            int pixel = font_cbm_8x8_data[16 + (64 * chars[(row * COLUMNS) + col]) + (y_in_char * 8) + x_in_char];
            int color = colors[(row * COLUMNS) + col];

            if (pixel) {
                buffer[(y * 2 * PIXELS_PER_SCANLINE) + x] =  palette[color];
            } else {
                buffer[(y * 2 * PIXELS_PER_SCANLINE) + x] =  0x40000000;
            }
        }
    }
}
