#include "scheduler.h"
#include "memory.h"
#include "kstring.h"
#include "../drivers/timer.h"

namespace Scheduler {

    static PCB processes[MAX_PROCESSES];
    static uint8_t current_pid = 0;
    static uint8_t process_cnt = 0;
    static uint32_t quantum_counter = 0;
    static bool initialized = false;

    void init() {
        KString::memset(processes, 0, sizeof(processes));
        process_cnt = 0;
        current_pid = 0;
        quantum_counter = 0;
        initialized = true;
    }

    int create(const char* name, void (*entry)(), uint8_t priority) {
        if (!initialized || process_cnt >= MAX_PROCESSES) return -1;

        // Find empty slot
        int slot = -1;
        for (int i = 0; i < MAX_PROCESSES; i++) {
            if (processes[i].state == ProcessState::EMPTY) {
                slot = i;
                break;
            }
        }
        if (slot < 0) return -1;

        // Allocate stack
        uint8_t* stack = (uint8_t*)Memory::alloc(STACK_SIZE);
        if (!stack) return -1;

        PCB& p = processes[slot];
        KString::memset(&p, 0, sizeof(PCB));
        p.pid        = slot;
        p.state      = ProcessState::READY;
        p.stack_base = (uint32_t)stack;
        p.priority   = priority;
        p.ticks_used = 0;
        p.wake_tick  = 0;
        KString::strncpy(p.name, name, 15);
        p.name[15] = 0;

        // Set up initial stack frame so we can "resume" into entry()
        uint32_t* stk = (uint32_t*)(stack + STACK_SIZE);

        // Simulate what IRET / context switch expects on stack
        // We push a simple return address pointing to entry
        *(--stk) = (uint32_t)entry;  // EIP
        *(--stk) = 0x00000202;       // EFLAGS (IF=1, reserved bit 1)
        *(--stk) = 0;                // EAX
        *(--stk) = 0;                // ECX
        *(--stk) = 0;                // EDX
        *(--stk) = 0;                // EBX
        *(--stk) = 0;                // ESP (dummy)
        *(--stk) = 0;                // EBP
        *(--stk) = 0;                // ESI
        *(--stk) = 0;                // EDI

        p.esp = (uint32_t)stk;

        process_cnt++;
        return slot;
    }

    void kill(uint8_t pid) {
        if (pid >= MAX_PROCESSES) return;
        PCB& p = processes[pid];
        if (p.state == ProcessState::EMPTY) return;

        if (p.stack_base) {
            Memory::free((void*)p.stack_base);
        }

        p.state = ProcessState::DEAD;
        process_cnt--;
    }

    void sleep(uint32_t ms) {
        if (!initialized) return;
        uint32_t wake = Timer::get_ticks() + (ms * 100) / 1000;
        processes[current_pid].state = ProcessState::SLEEPING;
        processes[current_pid].wake_tick = wake;
        yield();
    }

    void yield() {
        // Simply reset quantum so next tick switches
        quantum_counter = QUANTUM_TICKS;
        tick();
    }

    void tick() {
        if (!initialized || process_cnt == 0) return;

        // Wake up sleeping processes
        uint32_t now = Timer::get_ticks();
        for (uint8_t i = 0; i < MAX_PROCESSES; i++) {
            if (processes[i].state == ProcessState::SLEEPING &&
                now >= processes[i].wake_tick) {
                processes[i].state = ProcessState::READY;
            }
        }

        quantum_counter++;
        if (quantum_counter < QUANTUM_TICKS) return;
        quantum_counter = 0;

        // Round-Robin: find next READY process
        uint8_t next = current_pid;
        for (uint8_t i = 1; i <= MAX_PROCESSES; i++) {
            uint8_t candidate = (current_pid + i) % MAX_PROCESSES;
            if (processes[candidate].state == ProcessState::READY) {
                next = candidate;
                break;
            }
        }

        if (next == current_pid) return; // No switch needed

        // Mark old as READY (if it was RUNNING)
        if (processes[current_pid].state == ProcessState::RUNNING) {
            processes[current_pid].state = ProcessState::READY;
        }

        processes[next].state = ProcessState::RUNNING;
        current_pid = next;
        processes[next].ticks_used++;
    }

    PCB* current() {
        return &processes[current_pid];
    }

    PCB* get_process(uint8_t pid) {
        if (pid >= MAX_PROCESSES) return nullptr;
        return &processes[pid];
    }

    uint8_t process_count() {
        return process_cnt;
    }
}
