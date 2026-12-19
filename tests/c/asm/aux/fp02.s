# fp02: SSE double compare and min
    .text
    .globl asm_dcmp
    .type asm_dcmp, @function
asm_dcmp:
    xorl %eax, %eax
    comisd %xmm1, %xmm0
    seta %al
    ret
    .globl asm_dmin
    .type asm_dmin, @function
asm_dmin:
    minsd %xmm1, %xmm0
    ret
