# br03: sum of 1..n in a loop
    .text
    .globl asm_sum
    .type asm_sum, @function
asm_sum:
    xorl %eax, %eax
    movl $1, %ecx
.Lloop:
    cmpq %rdi, %rcx
    jg .Ldone
    addq %rcx, %rax
    incq %rcx
    jmp .Lloop
.Ldone:
    ret
