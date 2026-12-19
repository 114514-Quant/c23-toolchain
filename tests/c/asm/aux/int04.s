# int04: unsigned division and remainder (div)
    .text
    .globl asm_udiv
    .type asm_udiv, @function
asm_udiv:
    movl %edi, %eax
    xorl %edx, %edx
    divl %esi
    ret
    .globl asm_umod
    .type asm_umod, @function
asm_umod:
    movl %edi, %eax
    xorl %edx, %edx
    divl %esi
    movl %edx, %eax
    ret
    .globl asm_udiv64
    .type asm_udiv64, @function
asm_udiv64:
    movq %rdi, %rax
    xorl %edx, %edx
    divq %rsi
    ret
