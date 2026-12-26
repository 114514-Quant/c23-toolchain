# br02: sign classification (test/je/jg branches)
    .text
    .globl asm_sign
    .type asm_sign, @function
asm_sign:
    xorl %eax, %eax
    testq %rdi, %rdi
    je .Ldone
    movl $1, %eax
    jg .Ldone
    movl $-1, %eax
.Ldone:
    ret
