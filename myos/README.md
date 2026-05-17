# KivaOS - Simple x86 Operating System

A working 32-bit x86 OS built in C++ and x86 Assembly.

---

## Project Structure

```
myos/
├── boot/
│   ├── bootsect.asm        - Bootloader (Real Mode → Protected Mode)
│   ├── disk_load.asm       - BIOS disk read routine
│   ├── gdt.asm             - Global Descriptor Table
│   ├── print_string.asm    - Real-mode print
│   ├── print_string_pm.asm - Protected-mode print
│   └── switch_to_pm.asm    - Mode switch routine
├── kernel/
│   ├── kernel.cpp          ★ Main kernel entry (kmain)
│   ├── kernel_entry.asm    - Calls kmain() from ASM
│   ├── shell.cpp           ★ Interactive shell
│   ├── shell.h
│   ├── core/
│   │   ├── interrupts.cpp  - IDT setup & interrupt dispatcher
│   │   ├── interrupts.h
│   │   ├── interrupts_s.asm- ASM ISR stubs
│   │   ├── ktypes.h        - Kernel integer types
│   │   ├── kstring.h       ★ String utilities (strlen, strcmp…)
│   │   ├── memory.cpp      ★ Block memory allocator
│   │   ├── memory.h
│   │   ├── scheduler.cpp   ★ Round-Robin process scheduler
│   │   ├── scheduler.h
│   │   ├── pic.cpp         - Programmable Interrupt Controller
│   │   ├── pic.h
│   │   ├── portio.cpp      - x86 I/O port access
│   │   └── portio.h
│   └── drivers/
│       ├── keyboard.cpp    - PS/2 Keyboard (IRQ1)
│       ├── keyboard.h
│       ├── timer.cpp       ★ PIT Timer at 100 Hz (IRQ0)
│       ├── timer.h
│       ├── vga.cpp         ★ VGA Text Mode 80x25 driver
│       └── vga.h
├── link.ld                 - Linker script
└── Makefile                - Build system
```

★ = New files added on top of original skeleton

---

## Features

| Component              | Description                                      |
|------------------------|--------------------------------------------------|
| **VGA Driver**         | Full 80×25 text mode, 16 colors, hardware cursor |
| **Keyboard Driver**    | PS/2 scancode → ASCII, non-blocking IRQ1         |
| **Timer Driver**       | PIT at 100 Hz, uptime tracking, sleep()          |
| **Memory Manager**     | Block allocator at 2MB mark, merge-on-free       |
| **Process Scheduler**  | Round-Robin, PCB table, sleep/yield/kill         |
| **Interactive Shell**  | 10 built-in commands (see below)                 |

---

## Shell Commands

| Command          | Description                         |
|------------------|-------------------------------------|
| `help`           | List all commands                   |
| `clear`          | Clear the screen                    |
| `mem`            | Show heap usage (used/free/blocks)  |
| `ps`             | Show process table (PID/state/ticks)|
| `time`           | Show system uptime (h:m:s)          |
| `echo [text]`    | Print text to screen                |
| `calc A op B`    | Calculator: `calc 10 * 7`           |
| `color N`        | Change text color (0-15)            |
| `about`          | Show OS info                        |
| `reboot`         | Reboot the system                   |

---

## Build Requirements

You need a **cross-compiler** targeting i686-elf. Build it once from source,
or use a pre-built Docker image.

### Option A — Docker (Easiest)

```bash
# Build using the osdev cross-compiler Docker image
docker run --rm -v $(pwd):/os randomdude/gcc-cross-x86_64-elf \
  bash -c "cd /os && make"
```

### Option B — Build Cross-Compiler (Linux/macOS)

```bash
# 1. Install prerequisites
sudo apt install build-essential bison flex libgmp-dev \
                 libmpc-dev libmpfr-dev texinfo nasm genisoimage

# 2. Download & build binutils
export PREFIX="$HOME/opt/cross"
export TARGET=i686-elf
export PATH="$PREFIX/bin:$PATH"

wget https://ftp.gnu.org/gnu/binutils/binutils-2.41.tar.xz
tar -xf binutils-2.41.tar.xz
mkdir build-binutils && cd build-binutils
../binutils-2.41/configure --target=$TARGET --prefix=$PREFIX \
  --with-sysroot --disable-nls --disable-werror
make && make install
cd ..

# 3. Download & build GCC
wget https://ftp.gnu.org/gnu/gcc/gcc-13.2.0/gcc-13.2.0.tar.xz
tar -xf gcc-13.2.0.tar.xz
mkdir build-gcc && cd build-gcc
../gcc-13.2.0/configure --target=$TARGET --prefix=$PREFIX \
  --disable-nls --enable-languages=c,c++ --without-headers
make all-gcc && make all-target-libgcc
make install-gcc && make install-target-libgcc
cd ..
```

### Option C — macOS Homebrew

```bash
brew install x86_64-elf-gcc nasm
# Then change i686-elf-g++ → x86_64-elf-g++ in Makefile
```

---

## Build & Run

```bash
# Build the OS image
make

# Run in QEMU (recommended)
make run

# Or run with floppy image (no CD)
make run-nokvm
```

QEMU will open and boot KivaOS directly. You'll see the banner and shell prompt.

---

## How It Works (Boot Sequence)

```
BIOS
  └─► bootsect.asm     (512 bytes, loaded at 0x7C00)
        ├─ print "Starting in Real Mode"
        ├─ disk_load: read 127 sectors from disk → 0x1000
        ├─ switch_to_pm: setup GDT, set PE bit, far-jump
        └─► kernel_entry.asm (32-bit, at 0x1000)
              └─► kmain() in kernel.cpp
                    ├─ VGA::init()       - Clear screen
                    ├─ InterruptManager::init() - Load IDT
                    ├─ PIC::remap(32,40) - Avoid IRQ/exception clash
                    ├─ Memory::init()    - Setup heap at 2MB
                    ├─ Keyboard::init()  - Register IRQ1 handler
                    ├─ Timer::init(100)  - PIT at 100Hz, register IRQ0
                    ├─ Scheduler::init() - Init PCB table
                    ├─ enable_interrupts() (STI)
                    └─ Shell::run()      - Loop forever
```

---

## Memory Map

```
0x00000 - 0x007FF   IVT + BIOS Data Area
0x07C00 - 0x07DFF   Boot Sector (512 bytes)
0x01000 - 0x1FFFF   Kernel Image (~127KB)
0x90000 - 0x9FFFF   Kernel Stack
0x200000 - 0x2FFFFF Heap (1MB, managed by Memory::)
```
