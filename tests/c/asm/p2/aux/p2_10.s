# p2_10: .set alias symbol callable from C
    .text
    .globl p2_direct_fn
    .type p2_direct_fn, @function
p2_direct_fn:
    movq $4242, %rax
    ret
    .globl p2_alias_fn
    .set p2_alias_fn, p2_direct_fn
