#include "core/ktypes.h"
#include "core/portio.h"
#include "core/interrupts.h"
#include "core/pic.h"
#include "core/memory.h"
#include "core/scheduler.h"
#include "drivers/keyboard.h"
#include "drivers/timer.h"
#include "drivers/vga.h"
#include "shell.h"

using namespace PortIO;

extern "C" int kmain()
{
    // 1. Initialize VGA driver (clear screen first)
    VGA::init();

    // 2. Initialize Interrupt Descriptor Table
    InterruptManager::init();

    // 3. Remap PIC: hardware IRQs -> vectors 32-47
    PIC::remap(32, 40);

    // 4. Initialize memory allocator
    Memory::init();

    // 5. Initialize Keyboard driver
    Keyboard::init();

    // 6. Initialize Timer at 100 Hz
    Timer::init(100);

    // 7. Initialize Scheduler
    Scheduler::init();

    // 8. Enable interrupts (STI)
    enable_interrupts();

    // 9. Launch the shell (this loops forever)
    Shell::init();
    Shell::run();

    return 0;
}
