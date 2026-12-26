# sec04: .quad symbol addresses: function pointer table in .data
    .text
f_double:
    addq %rdi, %rdi
    movq %rdi, %rax
    ret
f_inc:
    incq %rdi
    movq %rdi, %rax
    ret
    .data
    .globl asm_ops
    .align 8
asm_ops:
    .quad f_double
    .quad f_inc
    .text
    .globl asm_dispatch
    .type asm_dispatch, @function
asm_dispatch:
    leaq asm_ops(%rip), %rax
    movq (%rax,%rdi,8), %rax
    movq %rsi, %rdi
    jmp *%rax
