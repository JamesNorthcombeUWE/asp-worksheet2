#ifndef INCLUDE_PIC_H
#define INCLUDE_PIC_H

#include "drivers/type.h"

/* I/O ports */
#define PIC_1         0x20          /* IO base address for master PIC */
#define PIC_2         0xA0          /* IO base address for slave PIC */
#define PIC_1_COMMAND PIC_1
#define PIC_1_DATA    (PIC_1 + 1)
#define PIC_2_COMMAND PIC_2
#define PIC_2_DATA    (PIC_2 + 1)

/* Where the PIC's interrupts start after remapping */
#define PIC_1_OFFSET  0x20          /* IRQ 0-7  -> interrupts 32-39 */
#define PIC_2_OFFSET  0x28          /* IRQ 8-15 -> interrupts 40-47 */
#define PIC_2_END     (PIC_2_OFFSET + 7)

#define PIC_ACKNOWLEDGE 0x20

#define PIC_ICW1_ICW4   0x01        /* ICW4 needed */
#define PIC_ICW1_INIT   0x10        /* initialisation - required! */
#define PIC_ICW4_8086   0x01        /* 8086/88 mode */

void pic_remap(s32int offset1, s32int offset2);
void pic_acknowledge(u32int interrupt);

#endif /* INCLUDE_PIC_H */
