#ifndef INCLUDE_INPUT_H
#define INCLUDE_INPUT_H

#include "drivers/type.h"

#define INPUT_BUFFER_SIZE 256

/* Called by the keyboard interrupt handler to store a character */
void input_put(char c);

/* Remove and return one character, waiting until one is typed */
char getc(void);

/* Read characters until Enter into buf (at most size - 1 of them, then a
   0 byte). Returns the number of characters stored. */
s32int readline(char *buf, s32int size);

#endif /* INCLUDE_INPUT_H */
