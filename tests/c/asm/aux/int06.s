# int06: bitwise operations (and/or/xor/not/neg)
    .text
    .globl asm_and
    .type asm_and, @function
asm_and:
    movl %edi, %eax
    andl %esi, %eax
    ret
    .globl asm_or
    .type asm_or, @function
asm_or:
    movl %edi, %eax
    orl %esi, %eax
    ret
    .globl asm_xor
    .type asm_xor, @function
asm_xor:
    movl %edi, %eax
    xorl %esi, %eax
    ret
    .globl asm_not
    .type asm_not, @function
asm_not:
    movl %edi, %eax
    notl %eax
    ret
    .globl asm_neg
    .type asm_neg, @function
asm_neg:
    movl %edi, %eax
    negl %eax
    ret
