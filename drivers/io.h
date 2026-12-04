#ifndef INCLUDE_IO_H
#define INCLUDE_IO_H

/* Defined in io.asm */

/** outb: send a byte to an I/O port */
void outb(unsigned short port, unsigned char data);

/** outw: send a 16-bit word to an I/O port */
void outw(unsigned short port, unsigned short data);

/** inb: read a byte from an I/O port */
unsigned char inb(unsigned short port);

#endif /* INCLUDE_IO_H */
