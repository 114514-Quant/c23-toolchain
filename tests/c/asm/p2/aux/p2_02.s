# p2_02: lock xadd fetch-and-add
    .data
    .globl p2_acc
    .align 8
p2_acc:
    .quad 0
    .text
    .globl p2_fetch_add
    .type p2_fetch_add, @function
p2_fetch_add:
    movq %rdi, %rax
    lock xaddq %rax, p2_acc(%rip)
    ret
