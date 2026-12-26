# p2_06: popcnt
    .text
    .globl p2_popcnt
    .type p2_popcnt, @function
p2_popcnt:
    xorl %eax, %eax
    popcntq %rdi, %rax
    ret
    .globl p2_popcnt32
    .type p2_popcnt32, @function
p2_popcnt32:
    xorl %eax, %eax
    popcntl %edi, %eax
    ret
