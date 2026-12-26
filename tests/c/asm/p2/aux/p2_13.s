# p2_13: .p2align alignment
    .data
    .globl p2_byte
p2_byte:
    .byte 1
    .globl p2_aligned
    .p2align 4
p2_aligned:
    .quad 99
