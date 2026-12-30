CC      = gcc
CFLAGS  = -m32 -march=i686 -std=c11 -O2 -Wall -Wextra -ffreestanding -fno-builtin \
          -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables -Ikernel
KERNEL  = intelaos.bin

all: $(KERNEL)

boot.o: boot/boot.asm
	nasm -f elf32 $< -o $@
kernel.o: kernel/kernel.c
	$(CC) $(CFLAGS) -c $< -o $@
shell.o: kernel/shell.c
	$(CC) $(CFLAGS) -c $< -o $@
$(KERNEL): boot.o kernel.o shell.o linker.ld
	ld -m elf_i386 -T linker.ld -o $@ boot.o kernel.o shell.o

run: $(KERNEL)
	qemu-system-i386 -kernel $(KERNEL)

iso: $(KERNEL)
	mkdir -p iso/boot/grub
	cp $(KERNEL) iso/boot/
	printf 'set timeout=0\nmenuentry "intelaOS" {\n multiboot /boot/$(KERNEL)\n}\n' > iso/boot/grub/grub.cfg
	grub-mkrescue -o intelaos.iso iso

sim: sim/sim.c kernel/shell.c
	$(CC) -std=c11 -Wall -Wextra -Ikernel $^ -o intelaos-sim

clean:
	rm -rf *.o $(KERNEL) intelaos-sim intelaos.iso iso

.PHONY: all run iso clean
