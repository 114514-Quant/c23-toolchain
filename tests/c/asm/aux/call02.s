# call02: assembly calls printf with a .rodata format string
    .section .rodata
fmt_str:
    .string "asm says %ld\n"
    .text
    .globl asm_print_twice
    .type asm_print_twice, @function
asm_print_twice:
    pushq %rbp
    movq %rsp, %rbp
    subq $16, %rsp
    movq %rdi, -16(%rbp)
    leaq fmt_str(%rip), %rdi
    movq -16(%rbp), %rsi
    xorl %eax, %eax
    call printf
    leaq fmt_str(%rip), %rdi
    movq -16(%rbp), %rsi
    xorl %eax, %eax
    call printf
    leave
    ret
