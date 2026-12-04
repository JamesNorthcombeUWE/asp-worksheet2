global outb                 ; make these visible to C
global outw
global inb

section .text

; outb - send a byte to an I/O port
; stack: [esp + 8] the data byte
;        [esp + 4] the I/O port
;        [esp    ] return address
outb:
    mov al, [esp + 8]       ; the data to send
    mov dx, [esp + 4]       ; the port to send it to
    out dx, al              ; send the byte to the I/O port
    ret

; outw - send a 16-bit word to an I/O port (used by shutdown)
; stack: [esp + 8] the data word
;        [esp + 4] the I/O port
outw:
    mov ax, [esp + 8]
    mov dx, [esp + 4]
    out dx, ax
    ret

; inb - read a byte from an I/O port
; stack: [esp + 4] the I/O port
;        [esp    ] return address
inb:
    mov dx, [esp + 4]       ; the port to read from
    in  al, dx              ; read a byte into al (the return value)
    ret
