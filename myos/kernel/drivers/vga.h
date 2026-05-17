#pragma once
#include "../core/ktypes.h"

namespace VGA {

    // VGA Text Mode Constants
    constexpr uint32_t VGA_ADDRESS  = 0xB8000;
    constexpr uint8_t  VGA_WIDTH    = 80;
    constexpr uint8_t  VGA_HEIGHT   = 25;

    // VGA Colors
    enum Color : uint8_t {
        BLACK        = 0,
        BLUE         = 1,
        GREEN        = 2,
        CYAN         = 3,
        RED          = 4,
        MAGENTA      = 5,
        BROWN        = 6,
        LIGHT_GREY   = 7,
        DARK_GREY    = 8,
        LIGHT_BLUE   = 9,
        LIGHT_GREEN  = 10,
        LIGHT_CYAN   = 11,
        LIGHT_RED    = 12,
        LIGHT_MAGENTA= 13,
        YELLOW       = 14,
        WHITE        = 15,
    };

    void init();
    void clear(uint8_t fg = WHITE, uint8_t bg = BLACK);
    void set_color(uint8_t fg, uint8_t bg);
    void put_char(char c);
    void put_string(const char* str);
    void put_int(int32_t n);
    void put_uint(uint32_t n);
    void put_hex(uint32_t n);
    void newline();
    void set_cursor(uint8_t col, uint8_t row);
    void get_cursor(uint8_t& col, uint8_t& row);
    void scroll_up();
    void put_char_at(char c, uint8_t col, uint8_t row, uint8_t fg, uint8_t bg);
    void draw_border(uint8_t fg = CYAN, uint8_t bg = BLACK);
}
