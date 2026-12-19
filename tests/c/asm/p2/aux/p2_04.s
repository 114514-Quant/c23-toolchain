# p4: xchg exchange
    .data
    .globl p2_box
p2_box:
    .quad 0
    .text
    .globl p2_swap
    .type p2_swap, @function
p2_swap:
    movq %rdi, %rax
    xchgq %rax, p2_box(%rip)
    ret
