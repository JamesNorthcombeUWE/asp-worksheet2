global loader                   ; the entry symbol for ELF
extern sum_of_three             ; C functions defined in kmain.c
extern max_of_two
extern factorial
extern kmain

MAGIC_NUMBER      equ 0x1BADB002    ; define the magic number constant
FLAGS             equ 0x0           ; multiboot flags
CHECKSUM          equ -MAGIC_NUMBER ; magic number + flags + checksum = 0
KERNEL_STACK_SIZE equ 4096          ; size of the stack in bytes

section .bss
align 4
kernel_stack:                       ; reserve memory for the stack
    resb KERNEL_STACK_SIZE

section .text
align 4
    dd MAGIC_NUMBER                 ; multiboot header
    dd FLAGS
    dd CHECKSUM

loader:
    ; set up the stack: esp points to the END, because the stack grows down
    mov esp, kernel_stack + KERNEL_STACK_SIZE

    ; sum_of_three(1, 2, 3) -> eax = 6
    push dword 3                    ; arguments pushed right to left
    push dword 2
    push dword 1
    call sum_of_three
    add esp, 12                     ; remove the 3 arguments (3 x 4 bytes)
    mov esi, eax                    ; keep result in esi

    ; max_of_two(5, 9) -> eax = 9
    push dword 9
    push dword 5
    call max_of_two
    add esp, 8                      ; remove 2 arguments
    mov ebx, eax                    ; keep result in ebx

    ; factorial(4) -> eax = 24 (0x18)
    push dword 4
    call factorial
    add esp, 4                      ; remove 1 argument
    mov edi, eax                    ; keep result in edi

    call kmain                      ; hand control to the C kernel
    mov eax, 0xCAFEBABE             ; marker so we can find this point in the log
.loop:
    jmp .loop                       ; loop forever