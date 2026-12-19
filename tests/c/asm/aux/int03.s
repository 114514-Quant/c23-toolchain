# int03: signed division and remainder (idiv + cltd)
    .text
    .globl asm_div
    .type asm_div, @function
asm_div:
    movl %edi, %eax
    cltd
    idivl %esi
    ret
    .globl asm_mod
    .type asm_mod, @function
asm_mod:
    movl %edi, %eax
    cltd
    idivl %esi
    movl %edx, %eax
    ret
