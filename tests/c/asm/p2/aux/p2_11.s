# p2_11: .local helper data
    .data
    .local p2_local_const
    .align 8
p2_local_const:
    .quad 21
    .text
    .globl p2_local_test
    .type p2_local_test, @function
p2_local_test:
    movq p2_local_const(%rip), %rax
    addq p2_local_const(%rip), %rax
    ret
