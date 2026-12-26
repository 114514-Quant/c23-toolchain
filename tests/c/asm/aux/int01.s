# int01: 32-bit and 64-bit integer addition
    .text
    .globl asm_add32
    .type asm_add32, @function
asm_add32:
    movl %edi, %eax
    addl %esi, %eax
    ret
    .globl asm_add64
    .type asm_add64, @function
asm_add64:
    movq %rdi, %rax
    addq %rsi, %rax
    ret
