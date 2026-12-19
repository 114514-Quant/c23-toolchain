# p2_03: lock cmpxchg
    .data
    .globl p2_slot
    .align 8
p2_slot:
    .quad 0
    .text
    .globl p2_cas
    .type p2_cas, @function
p2_cas:
    movq %rdi, %rax
    lock cmpxchgq %rsi, p2_slot(%rip)
    ret
