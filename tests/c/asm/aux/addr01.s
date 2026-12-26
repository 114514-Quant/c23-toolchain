# addr01: base+index*scale addressing
    .text
    .globl asm_sum_at
    .type asm_sum_at, @function
asm_sum_at:
    xorl %eax, %eax
    xorl %ecx, %ecx
.Lloop:
    cmpq %rsi, %rcx
    jge .Ldone
    addq (%rdi,%rcx,8), %rax
    incq %rcx
    jmp .Lloop
.Ldone:
    ret
    .globl asm_get
    .type asm_get, @function
asm_get:
    movq (%rdi,%rsi,8), %rax
    ret
    .globl asm_get_next
    .type asm_get_next, @function
asm_get_next:
    movq 8(%rdi,%rsi,8), %rax
    ret
