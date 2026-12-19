# p2_08: fences
    .data
p2_fval:
    .quad 0
    .text
    .globl p2_store_fence
    .type p2_store_fence, @function
p2_store_fence:
    movq %rdi, p2_fval(%rip)
    sfence
    ret
    .globl p2_load_fence
    .type p2_load_fence, @function
p2_load_fence:
    lfence
    movq p2_fval(%rip), %rax
    ret
    .globl p2_barrier
    .type p2_barrier, @function
p2_barrier:
    mfence
    ret
