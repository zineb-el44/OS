#include "timer.h"
#include "../core/portio.h"
#include "../core/pic.h"
#include "../core/interrupts.h"

using namespace PortIO;

namespace Timer {

    // PIT Constants
    constexpr uint16_t PIT_DATA0   = 0x40;  // Channel 0 data port
    constexpr uint16_t PIT_CMD    = 0x43;  // Command register
    constexpr uint32_t PIT_BASE   = 1193182; // Base frequency in Hz

    static volatile uint32_t ticks = 0;
    static uint32_t frequency_hz = 100; // Default 100 Hz

    static interruption intr_def;

    void handler() {
        ticks++;
        PIC::acknowledge(0); // IRQ0 = Timer
    }

    void init(uint32_t frequency) {
        frequency_hz = frequency;

        // Calculate divisor
        uint32_t divisor = PIT_BASE / frequency;

        // PIT Mode 3 (Square Wave), Channel 0, Access lo/hi byte
        outb(PIT_CMD, 0x36);

        // Send divisor low byte then high byte
        outb(PIT_DATA0, (uint8_t)(divisor & 0xFF));
        outb(PIT_DATA0, (uint8_t)((divisor >> 8) & 0xFF));

        // Register handler for IRQ0 (vector 32)
        intr_def.code = 32;
        intr_def.callback = reinterpret_cast<uint32_t>(&handler);
        InterruptManager::add_interrupt(&intr_def);

        // Enable IRQ0
        PIC::enable_irq(0);
    }

    uint32_t get_ticks() {
        return ticks;
    }

    uint32_t get_seconds() {
        return ticks / frequency_hz;
    }

    void sleep(uint32_t ms) {
        uint32_t target_ticks = ticks + (ms * frequency_hz) / 1000;
        while (ticks < target_ticks) {
            __asm__ volatile("hlt");
        }
    }
}
