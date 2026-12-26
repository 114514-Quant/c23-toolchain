# p2_12: .string / .asciz data
    .section .rodata
    .globl p2_greeting
    .globl p2_short
p2_greeting:
    .string "phase2"
p2_short:
    .asciz "ok"
    .text
    .globl p2_first_char
    .type p2_first_char, @function
p2_first_char:
    movsbl p2_greeting(%rip), %eax
    ret
