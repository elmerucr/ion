// ---------------------------------------------------------------------
// terminal.hpp (ion)
//
// Copyright © 2026 elmerucr. All rights reserved.
// ---------------------------------------------------------------------

#ifndef TERMINAL_HPP
#define TERMINAL_HPP

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <new>

class terminal_t {
public:
    const int columns;
    const int rows;
    const int size;
    uint8_t   *chars;
    uint8_t   *colors;
    int       cursor_pos = 0;
    uint8_t   cursor_color = 0xca;

    terminal_t(int c, int r) :
        columns(c),
        rows(r),
        size(c * r),
        chars(new (std::align_val_t{64}) uint8_t[size]()), // () zero-initializes
        colors(new (std::align_val_t{64}) uint8_t[size]()) // () zero-initializes
    {}

    void clear() {
        for (int i=0; i<size; i++) {
            chars[i] = 0x20;
            colors[i] = 0xca;
        }
        cursor_pos = 0;
        cursor_color = 0xca;
    }

    inline void putsymbol_at_cursor(char symbol) {
        chars[cursor_pos] = symbol;
        colors[cursor_pos] = cursor_color;
    }

    inline void putsymbol(char symbol) {
        putsymbol_at_cursor(symbol);
        cursor_pos++;
        if (cursor_pos >= size) {
            add_bottom_row();
            cursor_pos -= columns;
        }
    }

    inline void add_bottom_row() {
        uint16_t no_of_tiles_to_move = size - columns;

        for (int i=0; i < no_of_tiles_to_move; i++) {
            chars[i] = chars[columns + i];
            colors[i] = colors[columns + i];
        }
        for (int i=no_of_tiles_to_move; i < size; i++) {
            chars[i] = ' ';
            colors[i] = cursor_color;
        }
    }

	inline int putchar(int character) {
        uint8_t result = (uint8_t)character;
        switch (result) {
            case '\r':
                cursor_pos -= cursor_pos % columns;
                break;
            case '\n':
                cursor_pos -= cursor_pos % columns;
                if ((cursor_pos / columns) == (rows - 1)) {
                    add_bottom_row();
                } else {
                    cursor_pos += columns;
                }
                break;
            case '\t':
                while ((cursor_pos % columns) & 0b11) {
                    putsymbol(' ');
                }
                break;
            default:
                putsymbol(result);
                break;
        }
        return result;
    }

    inline int puts(const char *text) {
        int char_count = 0;
        if (text) {
            while (*text) {
                putchar(*text);
                char_count++;
                text++;
            }
        }
        return char_count;
    }

    inline int printf(const char *format, ...) {
        char buffer[1024];
        va_list args;
        va_start(args, format);
        int number = vsnprintf(buffer, 1024, format, args);
        va_end(args);
        puts(buffer);
        return number;
    }
};

#endif // TERMINAL_HPP
