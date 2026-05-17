#include "vga.h"
#include "../core/portio.h"

using namespace PortIO;

namespace VGA {

    static volatile uint16_t* video_mem = (uint16_t*)VGA_ADDRESS;
    static uint8_t cursor_col = 0;
    static uint8_t cursor_row = 0;
    static uint8_t current_fg = WHITE;
    static uint8_t current_bg = BLACK;

    static uint16_t make_entry(char c, uint8_t fg, uint8_t bg) {
        uint8_t attr = (bg << 4) | (fg & 0x0F);
        return ((uint16_t)attr << 8) | (uint8_t)c;
    }

    static void update_hw_cursor() {
        uint16_t pos = cursor_row * VGA_WIDTH + cursor_col;
        outb(0x3D4, 0x0F);
        outb(0x3D5, (uint8_t)(pos & 0xFF));
        outb(0x3D4, 0x0E);
        outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
    }

    void init() {
        current_fg = WHITE;
        current_bg = BLACK;
        cursor_col = 0;
        cursor_row = 0;
        // Enable cursor (scanlines 14-15 for underline cursor)
        outb(0x3D4, 0x0A);
        outb(0x3D5, (inb(0x3D5) & 0xC0) | 14);
        outb(0x3D4, 0x0B);
        outb(0x3D5, (inb(0x3D5) & 0xE0) | 15);
        clear();
    }

    void clear(uint8_t fg, uint8_t bg) {
        uint16_t blank = make_entry(' ', fg, bg);
        for (uint32_t i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
            video_mem[i] = blank;
        }
        cursor_col = 0;
        cursor_row = 0;
        update_hw_cursor();
    }

    void set_color(uint8_t fg, uint8_t bg) {
        current_fg = fg;
        current_bg = bg;
    }

    void scroll_up() {
        // Move all rows up by 1
        for (uint8_t row = 1; row < VGA_HEIGHT; row++) {
            for (uint8_t col = 0; col < VGA_WIDTH; col++) {
                video_mem[(row - 1) * VGA_WIDTH + col] = video_mem[row * VGA_WIDTH + col];
            }
        }
        // Clear the last row
        uint16_t blank = make_entry(' ', current_fg, current_bg);
        for (uint8_t col = 0; col < VGA_WIDTH; col++) {
            video_mem[(VGA_HEIGHT - 1) * VGA_WIDTH + col] = blank;
        }
        cursor_row = VGA_HEIGHT - 1;
    }

    void newline() {
        cursor_col = 0;
        cursor_row++;
        if (cursor_row >= VGA_HEIGHT) {
            scroll_up();
        }
        update_hw_cursor();
    }

    void put_char(char c) {
        if (c == '\n') {
            newline();
            return;
        }
        if (c == '\r') {
            cursor_col = 0;
            update_hw_cursor();
            return;
        }
        if (c == '\b') {
            if (cursor_col > 0) {
                cursor_col--;
                video_mem[cursor_row * VGA_WIDTH + cursor_col] = make_entry(' ', current_fg, current_bg);
                update_hw_cursor();
            }
            return;
        }
        if (c == '\t') {
            // Tab = 4 spaces
            uint8_t spaces = 4 - (cursor_col % 4);
            for (uint8_t i = 0; i < spaces; i++) put_char(' ');
            return;
        }

        video_mem[cursor_row * VGA_WIDTH + cursor_col] = make_entry(c, current_fg, current_bg);
        cursor_col++;

        if (cursor_col >= VGA_WIDTH) {
            newline();
        }
        update_hw_cursor();
    }

    void put_string(const char* str) {
        while (*str) {
            put_char(*str++);
        }
    }

    void put_int(int32_t n) {
        if (n < 0) {
            put_char('-');
            n = -n;
        }
        put_uint((uint32_t)n);
    }

    void put_uint(uint32_t n) {
        if (n == 0) {
            put_char('0');
            return;
        }
        char buf[12];
        int len = 0;
        while (n > 0) {
            buf[len++] = '0' + (n % 10);
            n /= 10;
        }
        for (int i = len - 1; i >= 0; i--) {
            put_char(buf[i]);
        }
    }

    void put_hex(uint32_t n) {
        put_string("0x");
        const char* digits = "0123456789ABCDEF";
        bool leading = true;
        for (int i = 28; i >= 0; i -= 4) {
            uint8_t d = (n >> i) & 0xF;
            if (d != 0 || !leading || i == 0) {
                put_char(digits[d]);
                leading = false;
            }
        }
    }

    void set_cursor(uint8_t col, uint8_t row) {
        cursor_col = col;
        cursor_row = row;
        update_hw_cursor();
    }

    void get_cursor(uint8_t& col, uint8_t& row) {
        col = cursor_col;
        row = cursor_row;
    }

    void put_char_at(char c, uint8_t col, uint8_t row, uint8_t fg, uint8_t bg) {
        video_mem[row * VGA_WIDTH + col] = make_entry(c, fg, bg);
    }

    void draw_border(uint8_t fg, uint8_t bg) {
        // Top border
        put_char_at('+', 0, 0, fg, bg);
        for (uint8_t c = 1; c < VGA_WIDTH - 1; c++) put_char_at('-', c, 0, fg, bg);
        put_char_at('+', VGA_WIDTH - 1, 0, fg, bg);

        // Bottom border
        put_char_at('+', 0, VGA_HEIGHT - 1, fg, bg);
        for (uint8_t c = 1; c < VGA_WIDTH - 1; c++) put_char_at('-', c, VGA_HEIGHT - 1, fg, bg);
        put_char_at('+', VGA_WIDTH - 1, VGA_HEIGHT - 1, fg, bg);

        // Side borders
        for (uint8_t r = 1; r < VGA_HEIGHT - 1; r++) {
            put_char_at('|', 0, r, fg, bg);
            put_char_at('|', VGA_WIDTH - 1, r, fg, bg);
        }
    }
}
