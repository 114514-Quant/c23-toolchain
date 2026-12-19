# p2_15: lock or/and/xor on a global
    .data
    .globl p2_flags
p2_flags:
    .quad 0xF0
    .text
    .globl p2_or
p2_or:
    lock orq %rdi, p2_flags(%rip)
    ret
    .globl p2_and
p2_and:
    lock andq %rdi, p2_flags(%rip)
    ret
    .globl p2_xor
p2_xor:
    lock xorq %rdi, p2_flags(%rip)
    ret
