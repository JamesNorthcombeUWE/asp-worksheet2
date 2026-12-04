OBJECTS = source/loader.o source/kmain.o

CC      = gcc
CFLAGS  = -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector \
          -nostartfiles -nodefaultlibs -Wall -Wextra -Werror -c
AS      = nasm
ASFLAGS = -f elf
LDFLAGS = -T ./source/link.ld -melf_i386

all: os.iso

# link all object files into the kernel, using our linker script
kernel.elf: $(OBJECTS)
	ld $(LDFLAGS) $(OBJECTS) -o kernel.elf

# copy the kernel into the GRUB folder structure, then build a bootable CD image
os.iso: kernel.elf
	cp kernel.elf iso/boot/kernel.elf
	genisoimage -R -b boot/grub/stage2_eltorito -no-emul-boot \
		-boot-load-size 4 -A os -input-charset utf8 -quiet \
		-boot-info-table -o os.iso iso

# boot the ISO in QEMU, logging CPU state to logQ.txt
run: os.iso
	qemu-system-i386 -nographic -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt

# pattern rules: build any .o from the .c or .asm with the same name
%.o: %.c
	$(CC) $(CFLAGS) $< -o $@

%.o: %.asm
	$(AS) $(ASFLAGS) $< -o $@

clean:
	rm -f source/*.o drivers/*.o kernel.elf os.iso iso/boot/kernel.elf logQ.txt

.PHONY: all run clean