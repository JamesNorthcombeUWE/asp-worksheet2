#ifndef INCLUDE_FRAME_BUFFER_H
#define INCLUDE_FRAME_BUFFER_H

/* Screen size in characters */
#define FB_WIDTH  80
#define FB_HEIGHT 25

/* The 16 colours the framebuffer supports */
#define FB_BLACK         0
#define FB_BLUE          1
#define FB_GREEN         2
#define FB_CYAN          3
#define FB_RED           4
#define FB_MAGENTA       5
#define FB_BROWN         6
#define FB_LIGHT_GREY    7
#define FB_DARK_GREY     8
#define FB_LIGHT_BLUE    9
#define FB_LIGHT_GREEN   10
#define FB_LIGHT_CYAN    11
#define FB_LIGHT_RED     12
#define FB_LIGHT_MAGENTA 13
#define FB_YELLOW        14
#define FB_WHITE         15

void fb_clear(void);                                  /* blank screen, cursor to (0,0) */
void fb_set_color(unsigned char fg, unsigned char bg); /* colour for future text */
void fb_move(unsigned short x, unsigned short y);     /* move cursor to column x, row y */
void fb_write_char(char c);                           /* write one char at the cursor */
void fb_write_string(const char *s);                  /* write a null-terminated string */
void fb_write_int(int n);                             /* write a number in decimal */
void fb_write_hex(unsigned int n);                    /* write a number as 0x... */
void fb_newline(void);                                /* move to start of next line */
void fb_backspace(void);                              /* delete the char before the cursor */

#endif /* INCLUDE_FRAME_BUFFER_H */