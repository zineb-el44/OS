# KivaOS Makefile
AS_SOURCES  = $(wildcard kernel/core/*.asm kernel/drivers/*.asm)
C_SOURCES   = $(wildcard kernel/*.cpp kernel/core/*.cpp kernel/drivers/*.cpp)
HEADERS     = $(wildcard kernel/*.h kernel/core/*.h kernel/drivers/*.h)

OBJ   = ${C_SOURCES:.cpp=.o}
ASOBJ = ${AS_SOURCES:.asm=.o}

CFLAGS  = -Wall -m32 -ffreestanding -fno-asynchronous-unwind-tables -fno-pie -fno-exceptions -fno-rtti -O2

all: os.iso

os.iso: kernel.img
	cp $< iso/
	mkisofs -o $@ -V KivaOS -b kernel.img iso/

run: all
	qemu-system-x86_64 -monitor stdio -boot d -cdrom os.iso -m 128M

run-nokvm: all
	qemu-system-i386 -boot a -fda kernel.img -m 128M

kernel.img: bin/bootsect.bin bin/kernel.bin
	dd if=/dev/zero of=kernel.img bs=512 count=2880
	dd seek=0 conv=notrunc if=bin/bootsect.bin of=kernel.img bs=512 count=1
	dd seek=1 conv=notrunc if=bin/kernel.bin  of=kernel.img bs=512 count=127

bin/kernel.bin: kernel/kernel_entry.o ${ASOBJ} ${OBJ}
	i686-elf-ld -m elf_i386 -T link.ld --oformat binary $^ -o $@

%.o: %.cpp ${HEADERS}
	i686-elf-g++ $(CFLAGS) -c $< -o $@

%.o: %.asm
	nasm -f elf32 $< -o $@

kernel/kernel_entry.o: kernel/kernel_entry.asm
	nasm -f elf32 $< -o $@

bin/%.bin: boot/%.asm
	nasm $< -f bin -o $@

clean:
	rm -f bin/*.bin bin/*.elf *.dis kernel.img iso/kernel.img os.iso
	rm -f kernel/kernel_entry.o ${OBJ} ${ASOBJ}

image.dis: kernel.img
	ndisasm -b 32 $< > $@

.PHONY: all run run-nokvm clean
