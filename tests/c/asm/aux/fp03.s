# fp03: int<->double conversions (cvtsi2sd / cvttsd2si)
    .text
    .globl asm_i2d2i
    .type asm_i2d2i, @function
asm_i2d2i:
    cvtsi2sd %edi, %xmm0
    addsd %xmm0, %xmm0
    cvttsd2si %xmm0, %rax
    ret
    .globl asm_d2i
    .type asm_d2i, @function
asm_d2i:
    cvttsd2si %xmm0, %rax
    ret
