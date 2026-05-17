#include "shell.h"
#include "drivers/vga.h"
#include "drivers/keyboard.h"
#include "drivers/timer.h"
#include "core/kstring.h"
#include "core/memory.h"
#include "core/scheduler.h"

using namespace VGA;
using namespace KString;

namespace Shell {

    constexpr uint8_t INPUT_MAX = 78;
    static char input_buf[INPUT_MAX + 1];
    static uint8_t input_len = 0;
    static uint8_t prompt_col = 0;
    static uint8_t prompt_row = 0;

    // -------------------------------------------------------------------------
    // Helper: print colored text
    // -------------------------------------------------------------------------
    static void print(const char* s, uint8_t fg = WHITE, uint8_t bg = BLACK) {
        set_color(fg, bg);
        put_string(s);
        set_color(WHITE, BLACK);
    }

    static void println(const char* s = "", uint8_t fg = WHITE, uint8_t bg = BLACK) {
        print(s, fg, bg);
        put_char('\n');
    }

    // -------------------------------------------------------------------------
    // Draw header banner
    // -------------------------------------------------------------------------
    static void draw_header() {
        // Top line
        set_color(CYAN, BLACK);
        put_string("================================================================");
        set_color(YELLOW, BLACK);
        put_string("   _  ____  ___   ____  _____      ___  ____  \n");
        set_color(YELLOW, BLACK);
        put_string("  | |/ /  |/ / | / /\\ \\/ / _ \\    / _ \\/ __/  \n");
        set_color(YELLOW, BLACK);
        put_string("  |   / /|  /| |/ /  \\  / // /   / // /\\ \\    \n");
        set_color(YELLOW, BLACK);
        put_string("  |_|\\_/_/ |_/|___/   /_/\\___/   /____/___/   \n");
        set_color(LIGHT_GREEN, BLACK);
        put_string("         KivaOS v1.0  -  32-bit Protected Mode\n");
        set_color(CYAN, BLACK);
        put_string("================================================================\n");
        set_color(WHITE, BLACK);
    }

    // -------------------------------------------------------------------------
    // Command: help
    // -------------------------------------------------------------------------
    static void cmd_help() {
        println("", WHITE, BLACK);
        println("Available Commands:", YELLOW, BLACK);
        println("  help      - Show this help message", LIGHT_CYAN, BLACK);
        println("  clear     - Clear the screen", LIGHT_CYAN, BLACK);
        println("  mem       - Show memory usage", LIGHT_CYAN, BLACK);
        println("  ps        - Show process list", LIGHT_CYAN, BLACK);
        println("  time      - Show system uptime", LIGHT_CYAN, BLACK);
        println("  echo [..]  - Print text to screen", LIGHT_CYAN, BLACK);
        println("  calc A op B- Simple calculator (+ - * /)", LIGHT_CYAN, BLACK);
        println("  color N   - Change shell text color (0-15)", LIGHT_CYAN, BLACK);
        println("  banner    - Show the OS banner", LIGHT_CYAN, BLACK);
        println("  reboot    - Reboot the system", LIGHT_CYAN, BLACK);
        println("  about     - About this OS", LIGHT_CYAN, BLACK);
        println("", WHITE, BLACK);
    }

    // -------------------------------------------------------------------------
    // Command: mem
    // -------------------------------------------------------------------------
    static void cmd_mem() {
        println("", WHITE, BLACK);
        println("=== Memory Status ===", YELLOW, BLACK);
        set_color(LIGHT_GREEN, BLACK);
        put_string("  Heap Start : ");
        put_hex(Memory::HEAP_START);
        put_char('\n');
        put_string("  Total      : ");
        put_uint(Memory::total_bytes() / 1024);
        put_string(" KB\n");
        set_color(LIGHT_RED, BLACK);
        put_string("  Used       : ");
        put_uint(Memory::used_bytes());
        put_string(" bytes\n");
        set_color(LIGHT_GREEN, BLACK);
        put_string("  Free       : ");
        put_uint(Memory::free_bytes());
        put_string(" bytes\n");
        set_color(CYAN, BLACK);
        put_string("  Blocks     : ");
        put_uint(Memory::block_count());
        put_char('\n');
        set_color(WHITE, BLACK);
        put_char('\n');
    }

    // -------------------------------------------------------------------------
    // Command: ps
    // -------------------------------------------------------------------------
    static void cmd_ps() {
        println("", WHITE, BLACK);
        println("=== Process Table ===", YELLOW, BLACK);
        set_color(LIGHT_CYAN, BLACK);
        put_string("  PID  NAME            STATE    PRIO  TICKS\n");
        set_color(DARK_GREY, BLACK);
        put_string("  ---  ----            -----    ----  -----\n");

        const char* state_names[] = {"EMPTY  ", "READY  ", "RUNNING", "SLEEP  ", "DEAD   "};

        for (uint8_t i = 0; i < Scheduler::MAX_PROCESSES; i++) {
            Scheduler::PCB* p = Scheduler::get_process(i);
            if (!p || p->state == Scheduler::ProcessState::EMPTY) continue;

            uint8_t s = (uint8_t)p->state;
            if (s > 4) s = 0;

            set_color(p->state == Scheduler::ProcessState::RUNNING ? LIGHT_GREEN : WHITE, BLACK);
            put_string("  ");
            put_uint(p->pid);
            put_string("    ");
            // Pad name to 16 chars
            put_string(p->name);
            uint32_t nlen = strlen(p->name);
            for (uint32_t j = nlen; j < 16; j++) put_char(' ');
            put_string(state_names[s]);
            put_string("  ");
            put_uint(p->priority);
            put_string("     ");
            put_uint(p->ticks_used);
            put_char('\n');
        }
        set_color(WHITE, BLACK);
        put_char('\n');
    }

    // -------------------------------------------------------------------------
    // Command: time
    // -------------------------------------------------------------------------
    static void cmd_time() {
        uint32_t secs = Timer::get_seconds();
        uint32_t mins = secs / 60;
        uint32_t hrs  = mins / 60;
        secs %= 60;
        mins %= 60;

        println("", WHITE, BLACK);
        set_color(LIGHT_CYAN, BLACK);
        put_string("  Uptime: ");
        put_uint(hrs); put_string("h ");
        put_uint(mins); put_string("m ");
        put_uint(secs); put_string("s");
        put_char('\n');
        set_color(WHITE, BLACK);
        put_string("  Ticks : ");
        put_uint(Timer::get_ticks());
        put_char('\n');
        put_char('\n');
    }

    // -------------------------------------------------------------------------
    // Command: echo
    // -------------------------------------------------------------------------
    static void cmd_echo(const char* args) {
        put_char('\n');
        println(args, LIGHT_GREEN, BLACK);
        put_char('\n');
    }

    // -------------------------------------------------------------------------
    // Command: calc
    // -------------------------------------------------------------------------
    static void cmd_calc(const char* args) {
        // Parse: A op B
        int32_t a = atoi(args);
        while (*args && *args != ' ') args++;
        while (*args == ' ') args++;
        char op = *args;
        args++;
        while (*args == ' ') args++;
        int32_t b = atoi(args);

        int32_t result = 0;
        bool valid = true;

        if      (op == '+') result = a + b;
        else if (op == '-') result = a - b;
        else if (op == '*') result = a * b;
        else if (op == '/') {
            if (b == 0) { println("\n  Error: Division by zero!", LIGHT_RED, BLACK); return; }
            result = a / b;
        }
        else { println("\n  Error: Unknown operator. Use + - * /", LIGHT_RED, BLACK); valid = false; }

        if (valid) {
            put_char('\n');
            set_color(LIGHT_GREEN, BLACK);
            put_string("  Result: ");
            put_int(a); put_char(' '); put_char(op); put_char(' ');
            put_int(b); put_string(" = "); put_int(result);
            put_char('\n');
            set_color(WHITE, BLACK);
            put_char('\n');
        }
    }

    // -------------------------------------------------------------------------
    // Command: color
    // -------------------------------------------------------------------------
    static uint8_t shell_fg = WHITE;
    static void cmd_color(const char* args) {
        int n = atoi(args);
        if (n < 0 || n > 15) {
            println("\n  Color must be 0-15", LIGHT_RED, BLACK);
            return;
        }
        shell_fg = (uint8_t)n;
        put_char('\n');
        set_color(shell_fg, BLACK);
        put_string("  Color changed! Numbers: 0=Black 1=Blue 2=Green 3=Cyan\n");
        put_string("  4=Red 5=Magenta 6=Brown 7=LGrey 8=DGrey 9=LBlue\n");
        put_string("  10=LGreen 11=LCyan 12=LRed 13=LMagenta 14=Yellow 15=White\n");
        set_color(WHITE, BLACK);
        put_char('\n');
    }

    // -------------------------------------------------------------------------
    // Command: about
    // -------------------------------------------------------------------------
    static void cmd_about() {
        println("", WHITE, BLACK);
        println("  KivaOS - A simple 32-bit OS", YELLOW, BLACK);
        println("  Built on x86 Protected Mode", LIGHT_CYAN, BLACK);
        println("  Features:", WHITE, BLACK);
        println("    * VGA Text Mode Driver (80x25)", LIGHT_GREEN, BLACK);
        println("    * PIC & IDT Interrupt Management", LIGHT_GREEN, BLACK);
        println("    * PS/2 Keyboard Driver", LIGHT_GREEN, BLACK);
        println("    * PIT Timer (100 Hz)", LIGHT_GREEN, BLACK);
        println("    * Simple Block Memory Allocator", LIGHT_GREEN, BLACK);
        println("    * Round-Robin Process Scheduler", LIGHT_GREEN, BLACK);
        println("    * Interactive Shell", LIGHT_GREEN, BLACK);
        println("", WHITE, BLACK);
    }

    // -------------------------------------------------------------------------
    // Command: reboot
    // -------------------------------------------------------------------------
    static void cmd_reboot() {
        println("\n  Rebooting...", LIGHT_RED, BLACK);
        Timer::sleep(500);
        // Use keyboard controller to trigger reboot
        using namespace PortIO;
        outb(0x64, 0xFE); // Pulse CPU reset line
        __asm__ volatile("hlt");
    }

    // -------------------------------------------------------------------------
    // Parse and dispatch command
    // -------------------------------------------------------------------------
    static void dispatch(const char* line) {
        // Skip leading spaces
        while (*line == ' ') line++;

        if (strcmp(line, "") == 0) return;

        // Extract command (first word)
        char cmd[32];
        const char* args = line;
        uint32_t i = 0;
        while (*args && *args != ' ' && i < 31) { cmd[i++] = *args++; }
        cmd[i] = 0;
        while (*args == ' ') args++; // skip spaces before args

        if      (strcmp(cmd, "help")   == 0) cmd_help();
        else if (strcmp(cmd, "clear")  == 0) { clear(); draw_header(); }
        else if (strcmp(cmd, "mem")    == 0) cmd_mem();
        else if (strcmp(cmd, "ps")     == 0) cmd_ps();
        else if (strcmp(cmd, "time")   == 0) cmd_time();
        else if (strcmp(cmd, "echo")   == 0) cmd_echo(args);
        else if (strcmp(cmd, "calc")   == 0) cmd_calc(args);
        else if (strcmp(cmd, "color")  == 0) cmd_color(args);
        else if (strcmp(cmd, "banner") == 0) { clear(); draw_header(); }
        else if (strcmp(cmd, "reboot") == 0) cmd_reboot();
        else if (strcmp(cmd, "about")  == 0) cmd_about();
        else {
            put_char('\n');
            set_color(LIGHT_RED, BLACK);
            put_string("  Unknown command: '");
            put_string(cmd);
            put_string("'. Type 'help' for commands.\n");
            set_color(WHITE, BLACK);
            put_char('\n');
        }
    }

    // -------------------------------------------------------------------------
    // Draw prompt
    // -------------------------------------------------------------------------
    static void draw_prompt() {
        set_color(LIGHT_GREEN, BLACK);
        put_string("KivaOS");
        set_color(WHITE, BLACK);
        put_char(':');
        set_color(LIGHT_CYAN, BLACK);
        put_char('~');
        set_color(YELLOW, BLACK);
        put_string("$ ");
        set_color(shell_fg, BLACK);
    }

    // -------------------------------------------------------------------------
    // Public API
    // -------------------------------------------------------------------------
    void init() {
        shell_fg = WHITE;
        input_len = 0;
        input_buf[0] = 0;
    }

    void run() {
        clear();
        draw_header();
        println("  Type 'help' to see available commands.", LIGHT_GREY, BLACK);
        println("", WHITE, BLACK);
        draw_prompt();

        while (true) {
            char c = Keyboard::get_char();

            if (c == '\n') {
                // Execute command
                input_buf[input_len] = 0;
                put_char('\n');
                dispatch(input_buf);
                // Reset
                input_len = 0;
                input_buf[0] = 0;
                draw_prompt();
            }
            else if (c == '\b') {
                if (input_len > 0) {
                    input_len--;
                    input_buf[input_len] = 0;
                    put_char('\b');
                }
            }
            else if (c >= 0x20 && input_len < INPUT_MAX) {
                input_buf[input_len++] = c;
                put_char(c);
            }
        }
    }
}
