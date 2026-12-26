# call01: assembly function calls a C function
    .text
    .globl asm_use_helper
    .type asm_use_helper, @function
asm_use_helper:
    pushq %rbp
    movq %rsp, %rbp
    call c_helper
    incq %rax
    popq %rbp
    ret
