# sec03: .bss buffer defined in asm, filled by asm, read from C
    .bss
    .globl asm_buf
asm_buf:
    .zero 16
    .text
    .globl asm_fill
    .type asm_fill, @function
asm_fill:
    leaq asm_buf(%rip), %rax
    xorl %ecx, %ecx
.Lfill:
    cmpl %edi, %ecx
    jge .Ldone
    leal 65(%rcx), %edx
    movb %dl, (%rax,%rcx)
    incl %ecx
    jmp .Lfill
.Ldone:
    ret
