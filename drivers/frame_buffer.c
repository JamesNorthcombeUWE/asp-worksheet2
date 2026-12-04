#include "drivers/frame_buffer.h"
#include "drivers/io.h"

/* The framebuffer is memory-mapped at 0xB8000. Each cell on screen is
   16 bits: the low byte is the ASCII character, the high byte is the
   colour (high 4 bits = background, low 4 bits = foreground). */
static volatile unsigned short *fb = (volatile unsigned short *) 0x000B8000;

/* I/O ports for the cursor */
#define FB_COMMAND_PORT      0x3D4
#define FB_DATA_PORT         0x3D5
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND  15

/* Current state of the driver */
static unsigned short cursor_x = 0;
static unsigned short cursor_y = 0;
static unsigned char  colour   = (FB_BLACK << 4) | FB_LIGHT_GREY;

/* Put character c with the current colour into cell (x, y) */
static void fb_write_cell(unsigned short x, unsigned short y, char c)
{
    fb[y * FB_WIDTH + x] = ((unsigned short) colour << 8) | (unsigned char) c;
}

/* Tell the hardware where to draw the blinking cursor. The position is
   16 bits but the data port takes 8 bits, so we send it in two halves. */
static void fb_update_cursor(void)
{
    unsigned short pos = cursor_y * FB_WIDTH + cursor_x;

    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
    outb(FB_DATA_PORT, (pos >> 8) & 0xFF);
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
    outb(FB_DATA_PORT, pos & 0xFF);
}

/* When we go off the bottom, move every row up one and blank the last row */
static void fb_scroll(void)
{
    unsigned short x, y;

    for (y = 1; y < FB_HEIGHT; y++)
        for (x = 0; x < FB_WIDTH; x++)
            fb[(y - 1) * FB_WIDTH + x] = fb[y * FB_WIDTH + x];

    for (x = 0; x < FB_WIDTH; x++)
        fb_write_cell(x, FB_HEIGHT - 1, ' ');

    cursor_y = FB_HEIGHT - 1;
}

void fb_clear(void)
{
    unsigned short x, y;

    for (y = 0; y < FB_HEIGHT; y++)
        for (x = 0; x < FB_WIDTH; x++)
            fb_write_cell(x, y, ' ');

    fb_move(0, 0);
}

void fb_set_color(unsigned char fg, unsigned char bg)
{
    colour = ((bg & 0x0F) << 4) | (fg & 0x0F);
}

void fb_move(unsigned short x, unsigned short y)
{
    if (x >= FB_WIDTH)  x = FB_WIDTH - 1;     /* keep the cursor on screen */
    if (y >= FB_HEIGHT) y = FB_HEIGHT - 1;
    cursor_x = x;
    cursor_y = y;
    fb_update_cursor();
}

void fb_newline(void)
{
    cursor_x = 0;
    cursor_y++;
    if (cursor_y >= FB_HEIGHT)
        fb_scroll();
    fb_update_cursor();
}

void fb_write_char(char c)
{
    if (c == '\n') {
        fb_newline();
        return;
    }

    fb_write_cell(cursor_x, cursor_y, c);
    cursor_x++;
    if (cursor_x >= FB_WIDTH)           /* wrap at the end of the line */
        fb_newline();
    else
        fb_update_cursor();
}

void fb_backspace(void)
{
    if (cursor_x > 0) {
        cursor_x--;
    } else if (cursor_y > 0) {          /* go back to the end of the line above */
        cursor_y--;
        cursor_x = FB_WIDTH - 1;
    } else {
        return;                         /* already at the top-left */
    }
    fb_write_cell(cursor_x, cursor_y, ' ');
    fb_update_cursor();
}

void fb_write_string(const char *s)
{
    while (*s != '\0') {
        fb_write_char(*s);
        s++;
    }
}

void fb_write_int(int n)
{
    char digits[12];                    /* enough for -2147483648 */
    int i = 0;
    unsigned int u;

    if (n < 0) {
        fb_write_char('-');
        u = (unsigned int) (-(n + 1)) + 1;  /* safe even for the most negative int */
    } else {
        u = (unsigned int) n;
    }

    do {                                /* digits come out backwards... */
        digits[i++] = '0' + (u % 10);
        u /= 10;
    } while (u > 0);

    while (i > 0)                       /* ...so print them in reverse */
        fb_write_char(digits[--i]);
}

void fb_write_hex(unsigned int n)
{
    const char *hex = "0123456789ABCDEF";
    int shift;

    fb_write_string("0x");
    for (shift = 28; shift >= 0; shift -= 4)
        fb_write_char(hex[(n >> shift) & 0xF]);
}