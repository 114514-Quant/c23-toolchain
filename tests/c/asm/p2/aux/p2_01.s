# p2_01: lock inc/dec/add on a global
    .data
    .globl p2_counter
    .align 8
p2_counter:
    .quad 0
    .text
    .globl p2_inc
    .type p2_inc, @function
p2_inc:
    lock incq p2_counter(%rip)
    ret
    .globl p2_dec
    .type p2_dec, @function
p2_dec:
    lock decq p2_counter(%rip)
    ret
    .globl p2_add
    .type p2_add, @function
p2_add:
    lock addq %rdi, p2_counter(%rip)
    ret
