# p2_16: xchg spinlock with pause
    .data
    .globl p2_lock
p2_lock:
    .quad 0
    .text
    .globl p2_acquire
    .type p2_acquire, @function
p2_acquire:
    movl $1, %eax
.Lretry:
    xchgq %rax, p2_lock(%rip)
    testq %rax, %rax
    je .Lacquired
    pause
    movl $1, %eax
    jmp .Lretry
.Lacquired:
    ret
    .globl p2_release
p2_release:
    xorl %eax, %eax
    movq %rax, p2_lock(%rip)
    ret
