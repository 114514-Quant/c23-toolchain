# br04: iterative fibonacci
    .text
    .globl asm_fib
    .type asm_fib, @function
asm_fib:
    xorl %eax, %eax
    movl $1, %edx
    testl %edi, %edi
    jle .Ldone
    movl %edi, %ecx
.Lloop:
    movl %edx, %r8d
    addl %eax, %r8d
    movl %edx, %eax
    movl %r8d, %edx
    decl %ecx
    jnz .Lloop
.Ldone:
    ret
