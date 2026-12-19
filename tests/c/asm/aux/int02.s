# int02: subtraction and multiplication (imul two-operand)
    .text
    .globl asm_sub3
    .type asm_sub3, @function
asm_sub3:
    movl %edi, %eax
    subl %esi, %eax
    subl %edx, %eax
    ret
    .globl asm_mul32
    .type asm_mul32, @function
asm_mul32:
    movl %edi, %eax
    imull %esi, %eax
    ret
    .globl asm_mul64
    .type asm_mul64, @function
asm_mul64:
    movq %rdi, %rax
    imulq %rsi, %rax
    ret
