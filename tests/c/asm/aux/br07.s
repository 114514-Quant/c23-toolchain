# br07: population count loop
    .text
    .globl asm_popcount
    .type asm_popcount, @function
asm_popcount:
    xorl %eax, %eax
.Lloop:
    testl %edi, %edi
    jz .Ldone
    testb $1, %dil
    jz .Lskip
    incl %eax
.Lskip:
    shrl $1, %edi
    jmp .Lloop
.Ldone:
    ret
