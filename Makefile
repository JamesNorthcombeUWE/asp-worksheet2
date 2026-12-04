OBJECTS = source/loader.o source/kmain.o source/terminal.o \
          drivers/io.o drivers/frame_buffer.o drivers/pic.o drivers/keyboard.o \
          drivers/input.o drivers/interrupts.o drivers/interrupt_asm.o \
          drivers/interrupt_handlers.o drivers/hardware_interrupt_enabler.o

CC      = gcc
CFLAGS  = -I. -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector \
          -nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c
AS      = nasm
ASFLAGS = -f elf
LDFLAGS = -T ./source/link.ld -melf_i386

# telnet port for the QEMU monitor: worked out from your user id, so it
# won't clash with other students on the shared server
TELNET_PORT ?= $(shell echo $$(( 40000 + $$(id -u) % 20000 )))

all: os.iso

kernel.elf: $(OBJECTS)
	ld $(LDFLAGS) $(OBJECTS) -o kernel.elf

os.iso: kernel.elf
	cp kernel.elf iso/boot/kernel.elf
	genisoimage -R -b boot/grub/stage2_eltorito -no-emul-boot \
		-boot-load-size 4 -A os -input-charset utf8 -quiet \
		-boot-info-table -o os.iso iso

# headless run: logs CPU state to logQ.txt (Tasks 1 and 2)
run: os.iso
	qemu-system-i386 -nographic -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt

# run with the screen shown in the terminal (Task 3)
# quit from another terminal with: make quit
run-curses: os.iso
	@echo "To quit: open another terminal and run  make quit"
	@sleep 2
	qemu-system-i386 -display curses -monitor telnet::$(TELNET_PORT),server,nowait \
		-serial mon:stdio -boot d -cdrom os.iso -m 32

# connect to the QEMU monitor over telnet and tell it to quit
quit:
	@echo "Connecting to QEMU monitor on port $(TELNET_PORT) - type: quit"
	telnet localhost $(TELNET_PORT)

%.o: %.c
	$(CC) $(CFLAGS) $< -o $@

%.o: %.asm
	$(AS) $(ASFLAGS) $< -o $@

clean:
	rm -f source/*.o drivers/*.o kernel.elf os.iso iso/boot/kernel.elf logQ.txt

.PHONY: all run run-curses quit clean
