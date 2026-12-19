# p2_14: 32-bit lock ops on an int
    .data
    .globl p2_i
p2_i:
    .long 0
    .text
    .globl p2_lock_addl
    .type p2_lock_addl, @function
p2_lock_addl:
    lock addl %edi, p2_i(%rip)
    ret
    .globl p2_xaddl
    .type p2_xaddl, @function
p2_xaddl:
    movl %edi, %eax
    lock xaddl %eax, p2_i(%rip)
    ret
    .globl p2_lock_subl
p2_lock_subl:
    lock subl %edi, p2_i(%rip)
    ret
