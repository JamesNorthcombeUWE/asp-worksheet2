; Generic interrupt handlers

extern interrupt_handler    ; the C function in interrupts.c

; Handler for an interrupt where the CPU does NOT push an error code:
; push a 0 so the stack always looks the same to the C code.
%macro no_error_code_interrupt_handler 1
global interrupt_handler_%1
interrupt_handler_%1:
    push dword 0            ; dummy error code
    push dword %1           ; the interrupt number
    jmp common_interrupt_handler
%endmacro

; Handler for an interrupt where the CPU DOES push an error code
%macro error_code_interrupt_handler 1
global interrupt_handler_%1
interrupt_handler_%1:
    push dword %1           ; the interrupt number
    jmp common_interrupt_handler
%endmacro

section .text

common_interrupt_handler:
    ; save the registers of whatever code was interrupted
    push eax
    push ebx
    push ecx
    push edx
    push ebp
    push esi
    push edi

    call interrupt_handler  ; handle it in C

    ; restore the registers
    pop edi
    pop esi
    pop ebp
    pop edx
    pop ecx
    pop ebx
    pop eax

    add esp, 8              ; remove the interrupt number and error code
    iret                    ; return to the code that was interrupted

no_error_code_interrupt_handler 33      ; keyboard (IRQ 1 after remapping)
