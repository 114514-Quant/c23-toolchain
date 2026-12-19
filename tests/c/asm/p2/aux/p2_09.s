# p2_09: custom named section via .pushsection/.popsection
    .pushsection ".p2sec","aw"
    .globl p2_sec_val
    .align 8
p2_sec_val:
    .quad 777
    .popsection
    .text
    .globl p2_sec_get
    .type p2_sec_get, @function
p2_sec_get:
    movq p2_sec_val(%rip), %rax
    ret
