# int07: inc/dec and lea-based arithmetic
    .text
    .globl asm_inc
    .type asm_inc, @function
asm_inc:
    incl %edi
    movl %edi, %eax
    ret
    .globl asm_dec
    .type asm_dec, @function
asm_dec:
    decl %edi
    movl %edi, %eax
    ret
    .globl asm_lea_calc
    .type asm_lea_calc, @function
asm_lea_calc:
    leaq 3(%rdi,%rsi,8), %rax
    ret
