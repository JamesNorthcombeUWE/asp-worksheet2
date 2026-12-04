#include "drivers/input.h"
#include "drivers/hardware_interrupt_enabler.h"

/* A circular buffer: the interrupt handler adds at head, getc removes at
   tail, and both wrap round to 0 at the end of the array. */
static char   buffer[INPUT_BUFFER_SIZE];
static u32int head  = 0;     /* where the next character goes in */
static u32int tail  = 0;     /* where the next character comes out */
static u32int count = 0;     /* how many characters are waiting */

void input_put(char c)
{
    if (count == INPUT_BUFFER_SIZE)
        return;                         /* buffer full: drop the key */

    buffer[head] = c;
    head = (head + 1) % INPUT_BUFFER_SIZE;
    count++;
}

char getc(void)
{
    char c;

    while (1) {
        /* Turn interrupts off while we look at the buffer, so the keyboard
           handler can't change head/count halfway through. */
        disable_hardware_interrupts();

        if (count > 0) {
            c = buffer[tail];
            tail = (tail + 1) % INPUT_BUFFER_SIZE;
            count--;
            enable_hardware_interrupts();
            return c;
        }

        /* Nothing typed yet: turn interrupts back on and sleep until the
           next one. sti only takes effect after the next instruction, so no
           key can slip in between them and be missed. */
        __asm__ volatile ("sti; hlt");
    }
}

s32int readline(char *buf, s32int size)
{
    s32int len   = 0;    /* characters stored in buf */
    s32int typed = 0;    /* characters on screen (can be more than len if
                            the line was too long for buf) */
    char c;

    while (1) {
        c = getc();

        if (c == '\n')
            break;

        if (c == '\b') {
            if (typed > 0) {
                typed--;
                if (len > typed)
                    len = typed;        /* remove the last stored char */
            }
        } else {
            if (len < size - 1)         /* leave room for the 0 at the end */
                buf[len++] = c;
            typed++;                    /* extra chars are shown but not stored */
        }
    }

    buf[len] = '\0';
    return len;
}
