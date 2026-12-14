[bits 32]

%define ENOSYS 38

section .text
global _start
extern kernel_main
extern __bss_start
extern __bss_end
extern dscic
global Int128Handler


_start:
    cli
    cld

    mov edi, __bss_start
    mov ecx, __bss_end
    sub ecx, edi
    xor eax, eax
    rep stosb

    push ebx
    call kernel_main

.hang:
    cli
    hlt
    jmp .hang




Int128Handler:
    push eax
    push gs
    push fs
    push es
    push ds
    push dword -ENOSYS
    push ebp
    push edi
    push esi
    push edx
    push ecx
    push ebx

    cld
    sti                     ; keep timer/keyboard interrupts alive inside syscalls

    push esp                ; argument: pointer to the saved registers
    call dscic
    add esp, 4

    pop ebx
    pop ecx
    pop edx
    pop esi
    pop edi
    pop ebp
    add esp, 4              ; skip the -ENOSYS slot
    pop ds
    pop es
    pop fs
    pop gs
    add esp, 4              ; drop saved eax: C return value stays in eax
    iretd