# p2_07: bsf/bsr
    .text
    .globl p2_bsf
    .type p2_bsf, @function
p2_bsf:
    xorl %eax, %eax
    bsfq %rdi, %rax
    ret
    .globl p2_bsr
    .type p2_bsr, @function
p2_bsr:
    xorl %eax, %eax
    bsrq %rdi, %rax
    ret
