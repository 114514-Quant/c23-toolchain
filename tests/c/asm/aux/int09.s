# int09: push/pop and callee-saved %rbx across a C call
    .text
    .globl asm_keep
    .type asm_keep, @function
asm_keep:
    pushq %rbx
    movq %rdi, %rbx
    call c_touch
    movq %rbx, %rax
    addq $1, %rax
    popq %rbx
    ret
