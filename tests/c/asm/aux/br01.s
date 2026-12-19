# br01: max of three values via conditional branches
    .text
    .globl asm_max3
    .type asm_max3, @function
asm_max3:
    movl %edi, %eax
    cmpl %esi, %eax
    jg .Lhave_ab
    movl %esi, %eax
.Lhave_ab:
    cmpl %edx, %eax
    jg .Ldone
    movl %edx, %eax
.Ldone:
    ret
