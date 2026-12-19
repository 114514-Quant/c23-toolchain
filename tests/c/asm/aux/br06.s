# br06: Collatz step count (odd/even branch, lea 3n+1)
    .text
    .globl asm_collatz
    .type asm_collatz, @function
asm_collatz:
    xorl %ecx, %ecx
.Lloop:
    cmpq $1, %rdi
    jle .Ldone
    testb $1, %dil
    jz .Leven
    leaq 1(%rdi,%rdi,2), %rdi
    jmp .Lnext
.Leven:
    shrq $1, %rdi
.Lnext:
    incl %ecx
    jmp .Lloop
.Ldone:
    movl %ecx, %eax
    ret
