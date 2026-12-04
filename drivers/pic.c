#include "drivers/pic.h"
#include "drivers/io.h"

/* The PIC starts out sending IRQs 0-7 as interrupts 8-15, which clash with
   the CPU's own exceptions (e.g. 8 = double fault). Remapping moves them
   to offset1.. and offset2.. instead. */
void pic_remap(s32int offset1, s32int offset2)
{
    outb(PIC_1_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);  /* ICW1: start init */
    outb(PIC_2_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);
    outb(PIC_1_DATA, offset1);       /* ICW2: master's new offset */
    outb(PIC_2_DATA, offset2);       /* ICW2: slave's new offset */
    outb(PIC_1_DATA, 4);             /* ICW3: slave is on master's IRQ 2 */
    outb(PIC_2_DATA, 2);             /* ICW3: slave's cascade identity */
    outb(PIC_1_DATA, PIC_ICW4_8086); /* ICW4: 8086 mode */
    outb(PIC_2_DATA, PIC_ICW4_8086);

    /* Mask (turn off) every IRQ. Callers unmask only the ones they handle,
       so e.g. the timer can't fire into an interrupt we have no handler for. */
    outb(PIC_1_DATA, 0xFF);
    outb(PIC_2_DATA, 0xFF);
}

/* Tell the PIC we've finished with an interrupt, so it can send the next one */
void pic_acknowledge(u32int interrupt)
{
    if (interrupt < PIC_1_OFFSET || interrupt > PIC_2_END)
        return;                      /* not from the PIC */

    if (interrupt >= PIC_2_OFFSET)
        outb(PIC_2_COMMAND, PIC_ACKNOWLEDGE);   /* slave needs telling too */
    outb(PIC_1_COMMAND, PIC_ACKNOWLEDGE);
}
