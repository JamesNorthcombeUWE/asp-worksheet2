#include "drivers/frame_buffer.h"
#include "drivers/interrupts.h"
#include "drivers/hardware_interrupt_enabler.h"
#include "source/terminal.h"

/* ---- Part 1, Task 2: functions called from loader.asm (cdecl) ---- */

int sum_of_three(int arg1, int arg2, int arg3)
{
    return arg1 + arg2 + arg3;
}

int max_of_two(int a, int b)
{
    if (a > b)
        return a;
    return b;
}

int factorial(int n)
{
    if (n <= 1)
        return 1;
    return n * factorial(n - 1);
}

/* ---- Part 1, Task 3: framebuffer API test (not called any more) ---- */

void framebuffer_test(void)
{
    fb_set_color(FB_WHITE, FB_BLUE);
    fb_clear();

    fb_move(30, 0);
    fb_write_string("Tiny OS - framebuffer test");

    fb_set_color(FB_LIGHT_GREY, FB_BLUE);
    fb_move(0, 2);
    fb_write_string("sum_of_three(1, 2, 3) = ");
    fb_write_int(sum_of_three(1, 2, 3));
    fb_write_string("\nmax_of_two(5, 9)       = ");
    fb_write_int(max_of_two(5, 9));
    fb_write_string("\nfactorial(4)           = ");
    fb_write_int(factorial(4));
    fb_write_string("\nnegative number        = ");
    fb_write_int(-42);
    fb_write_string("\nhex of 0xCAFEBABE      = ");
    fb_write_hex(0xCAFEBABE);

    fb_move(0, 9);
    fb_set_color(FB_LIGHT_RED, FB_BLUE);
    fb_write_string("Red ");
    fb_set_color(FB_LIGHT_GREEN, FB_BLUE);
    fb_write_string("Green ");
    fb_set_color(FB_YELLOW, FB_BLUE);
    fb_write_string("Yellow ");
    fb_set_color(FB_BLACK, FB_LIGHT_GREY);
    fb_write_string("Black on grey");

    fb_set_color(FB_WHITE, FB_BLUE);
    fb_move(60, 20);
    fb_write_string("(60, 20)");

    fb_move(0, 12);
    fb_write_string("Backspace test: abcX");
    fb_backspace();

    fb_move(0, 14);
    fb_write_string("Cursor should be here -> ");
}

/* ---- Part 2: the kernel ---- */

void kmain(void)
{
    fb_set_color(FB_LIGHT_GREY, FB_BLACK);
    fb_clear();
    fb_set_color(FB_LIGHT_GREEN, FB_BLACK);
    fb_write_string("Welcome to TinyOS! Type 'help' for a list of commands.\n\n");
    fb_set_color(FB_LIGHT_GREY, FB_BLACK);

    interrupts_install_idt();       /* set up the IDT and the PIC */
    enable_hardware_interrupts();   /* start receiving keyboard interrupts */

    terminal_run();                 /* never returns */
}
