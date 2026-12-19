# sec01: .data section label shared between asm and C
    .data
    .globl asm_counter
    .align 8
asm_counter:
    .quad 41
    .text
    .globl asm_bump
    .type asm_bump, @function
asm_bump:
    movq asm_counter(%rip), %rax
    incq %rax
    movq %rax, asm_counter(%rip)
    ret
    .globl asm_read_counter
    .type asm_read_counter, @function
asm_read_counter:
    movq asm_counter(%rip), %rax
    ret
