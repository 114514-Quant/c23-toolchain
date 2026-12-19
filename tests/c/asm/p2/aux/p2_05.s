# p2_05: bswap
    .text
    .globl p2_bswap32
    .type p2_bswap32, @function
p2_bswap32:
    movl %edi, %eax
    bswap %eax
    ret
    .globl p2_bswap64
    .type p2_bswap64, @function
p2_bswap64:
    movq %rdi, %rax
    bswapq %rax
    ret
