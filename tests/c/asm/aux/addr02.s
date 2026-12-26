# addr02: scale-2/scale-4 addressing with sign-extending loads
    .text
    .globl asm_pick16
    .type asm_pick16, @function
asm_pick16:
    movswq (%rdi,%rsi,2), %rax
    ret
    .globl asm_pick32
    .type asm_pick32, @function
asm_pick32:
    movslq 4(%rdi,%rsi,4), %rax
    ret
