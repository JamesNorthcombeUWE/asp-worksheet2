global enable_hardware_interrupts
global disable_hardware_interrupts

section .text

enable_hardware_interrupts:
    sti                     ; set the interrupt flag: allow hardware interrupts
    ret

disable_hardware_interrupts:
    cli                     ; clear the interrupt flag: block hardware interrupts
    ret
