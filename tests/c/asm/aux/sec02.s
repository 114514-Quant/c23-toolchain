# sec02: .rodata string and table read from asm and C
    .section .rodata
msg:
    .string "hello from asm"
    .align 4
table:
    .long 10, 20, 30
    .text
    .globl asm_msg
    .type asm_msg, @function
asm_msg:
    leaq msg(%rip), %rax
    ret
    .globl asm_table_get
    .type asm_table_get, @function
asm_table_get:
    movl table(,%rdi,4), %eax
    ret
