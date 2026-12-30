; intelaOS entry point (Multiboot, 32-bit x86)
bits 32

section .multiboot
align 4
    dd 0x1BADB002                 ; magic
    dd 0x00000003                 ; flags: align modules, memory info
    dd -(0x1BADB002 + 0x00000003) ; checksum

section .bss
align 16
stack_bottom:
    resb 16384
stack_top:

section .text
global _start
extern kernel_main
_start:
    mov esp, stack_top
    cld
    call kernel_main
.hang:
    cli
    hlt
    jmp .hang

section .note.GNU-stack noalloc noexec nowrite progbits
