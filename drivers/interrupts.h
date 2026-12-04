#ifndef INCLUDE_INTERRUPTS
#define INCLUDE_INTERRUPTS

#include "drivers/type.h"

/* What lidt is given: the size and address of the IDT */
struct IDT {
    u16int size;
    u32int address;
} __attribute__((packed));

/* One entry in the IDT */
struct IDTDescriptor {
    u16int offset_low;          /* handler address bits 0..15 */
    u16int segment_selector;    /* code segment the handler runs in */
    u8int  reserved;            /* always 0 */
    u8int  type_and_attr;       /* present, privilege level, gate type */
    u16int offset_high;         /* handler address bits 16..31 */
} __attribute__((packed));

/* Registers pushed by common_interrupt_handler */
struct cpu_state {
    u32int edi;
    u32int esi;
    u32int ebp;
    u32int edx;
    u32int ecx;
    u32int ebx;
    u32int eax;
} __attribute__((packed));

/* Pushed by the CPU (and our error-code push) when the interrupt happened */
struct stack_state {
    u32int error_code;
    u32int eip;
    u32int cs;
    u32int eflags;
} __attribute__((packed));

void interrupt_handler(struct cpu_state cpu, u32int interrupt, struct stack_state stack);
void interrupts_install_idt(void);

/* Wrappers around assembly */
void load_idt(u32int idt_address);
void interrupt_handler_33(void);

#endif /* INCLUDE_INTERRUPTS */
