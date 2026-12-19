# int08: 128-bit product, high half (mulq / one-operand imulq)
    .text
    .globl asm_mulhi
    .type asm_mulhi, @function
asm_mulhi:
    movq %rdi, %rax
    mulq %rsi
    movq %rdx, %rax
    ret
    .globl asm_imulhi
    .type asm_imulhi, @function
asm_imulhi:
    movq %rdi, %rax
    imulq %rsi
    movq %rdx, %rax
    ret
