# fp01: SSE double add/mul
    .text
    .globl asm_dadd
    .type asm_dadd, @function
asm_dadd:
    addsd %xmm1, %xmm0
    ret
    .globl asm_dmul
    .type asm_dmul, @function
asm_dmul:
    mulsd %xmm1, %xmm0
    ret
