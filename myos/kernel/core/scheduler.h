#pragma once
#include "ktypes.h"

namespace Scheduler {

    constexpr uint8_t  MAX_PROCESSES    = 8;
    constexpr uint32_t STACK_SIZE       = 4096;
    constexpr uint32_t QUANTUM_TICKS    = 20; // Time slice in timer ticks

    enum class ProcessState : uint8_t {
        EMPTY    = 0,
        READY    = 1,
        RUNNING  = 2,
        SLEEPING = 3,
        DEAD     = 4,
    };

    struct PCB {
        uint8_t      pid;
        char         name[16];
        ProcessState state;
        uint32_t     esp;           // Saved stack pointer
        uint32_t     stack_base;    // Bottom of stack
        uint32_t     ticks_used;    // CPU ticks consumed
        uint32_t     wake_tick;     // For sleeping processes
        uint8_t      priority;      // 1 (low) to 5 (high)
    };

    void    init();
    int     create(const char* name, void (*entry)(), uint8_t priority = 3);
    void    kill(uint8_t pid);
    void    sleep(uint32_t ms);
    void    yield();
    void    tick();              // Called by timer ISR
    PCB*    current();
    PCB*    get_process(uint8_t pid);
    uint8_t process_count();
    void    print_table();       // Print process table to screen
}
