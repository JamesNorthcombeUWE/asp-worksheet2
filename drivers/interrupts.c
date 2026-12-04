#include "drivers/interrupts.h"
#include "drivers/pic.h"
#include "drivers/io.h"
#include "drivers/frame_buffer.h"
#include "drivers/keyboard.h"
#include "drivers/input.h"

#define INTERRUPTS_DESCRIPTOR_COUNT 256
#define INTERRUPTS_KEYBOARD         33
#define KEYBOARD_STATUS_PORT        0x64

static struct IDTDescriptor idt_descriptors[INTERRUPTS_DESCRIPTOR_COUNT];
static struct IDT idt;

/* How many characters have been typed on the current line. Backspace only
   rubs out characters the user typed, so it can't delete the prompt. */
static u32int line_length = 0;

/* The code segment we're running in, read from the cs register. Handlers
   must run in this segment (the book assumes it is 0x08). */
static u16int current_code_segment(void)
{
    u16int cs;
    __asm__ volatile ("mov %%cs, %0" : "=r" (cs));
    return cs;
}

static void interrupts_init_descriptor(s32int index, u32int address)
{
    idt_descriptors[index].offset_high      = (address >> 16) & 0xFFFF;
    idt_descriptors[index].offset_low       = address & 0xFFFF;
    idt_descriptors[index].segment_selector = current_code_segment();
    idt_descriptors[index].reserved         = 0x00;

    /* P = 1 (present), DPL = 0 (kernel only), type 0xE = 32-bit interrupt gate */
    idt_descriptors[index].type_and_attr = (0x01 << 7) | (0x00 << 5) | 0x0E;
}

void interrupts_install_idt(void)
{
    interrupts_init_descriptor(INTERRUPTS_KEYBOARD, (u32int) interrupt_handler_33);

    idt.address = (u32int) &idt_descriptors;
    idt.size    = sizeof(struct IDTDescriptor) * INTERRUPTS_DESCRIPTOR_COUNT - 1;
    load_idt((u32int) &idt);

    pic_remap(PIC_1_OFFSET, PIC_2_OFFSET);

    /* Unmask the keyboard (IRQ 1) by clearing bit 1 of the master's mask */
    outb(PIC_1_DATA, inb(PIC_1_DATA) & ~(1 << 1));
}

/* Called from common_interrupt_handler in interrupt_asm.asm */
void interrupt_handler(__attribute__((unused)) struct cpu_state cpu,
                       u32int interrupt,
                       __attribute__((unused)) struct stack_state stack)
{
    u8int scan_code;
    u8int ascii;

    switch (interrupt) {
    case INTERRUPTS_KEYBOARD:
        /* Bit 0 of the status port is set while there's data to read */
        while (inb(KEYBOARD_STATUS_PORT) & 1) {
            scan_code = keyboard_read_scan_code();

            if (scan_code & 0x80)           /* key released: ignore */
                continue;
            if (scan_code > KEYBOARD_MAX_ASCII)
                continue;

            ascii = keyboard_scan_code_to_ascii(scan_code);
            if (ascii == 0)
                continue;                   /* a key we don't handle */

            if (ascii == '\b') {
                if (line_length > 0) {      /* only rub out what was typed */
                    fb_backspace();
                    line_length--;
                    input_put('\b');
                }
            } else if (ascii == '\n') {
                fb_newline();
                line_length = 0;
                input_put('\n');
            } else {
                fb_write_char(ascii);       /* show it on screen */
                line_length++;
                input_put(ascii);           /* and save it for getc */
            }
        }
        pic_acknowledge(interrupt);         /* ready for the next interrupt */
        break;

    default:
        break;
    }
}
