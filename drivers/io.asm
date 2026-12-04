global outb                 ; make outb visible to C
global inb                  ; make inb visible to C (needed in part 2)

section .text

; outb - send a byte to an I/O port
; stack: [esp + 8] the data byte
;        [esp + 4] the I/O port
;        [esp    ] return address
outb:
    mov al, [esp + 8]       ; the data to send
    mov dx, [esp + 4]       ; the port to send it to
    out dx, al              ; send the data to the I/O port
    ret

; inb - read a byte from an I/O port
; stack: [esp + 4] the I/O port
;        [esp    ] return address
inb:
    mov dx, [esp + 4]       ; the port to read from
    in  al, dx              ; read a byte into al (the return value)
    ret