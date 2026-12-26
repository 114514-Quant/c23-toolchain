# br05: Euclid gcd (idivq inside a loop)
    .text
    .globl asm_gcd
    .type asm_gcd, @function
asm_gcd:
.Lloop:
    testq %rsi, %rsi
    je .Ldone
    movq %rdi, %rax
    cqto
    idivq %rsi
    movq %rsi, %rdi
    movq %rdx, %rsi
    jmp .Lloop
.Ldone:
    movq %rdi, %rax
    ret
