# int05: shifts (shl/sar/shr by %cl, shlq by immediate)
    .text
    .globl asm_shl
    .type asm_shl, @function
asm_shl:
    movl %esi, %ecx
    movl %edi, %eax
    shll %cl, %eax
    ret
    .globl asm_sar
    .type asm_sar, @function
asm_sar:
    movl %esi, %ecx
    movl %edi, %eax
    sarl %cl, %eax
    ret
    .globl asm_shr
    .type asm_shr, @function
asm_shr:
    movl %esi, %ecx
    movl %edi, %eax
    shrl %cl, %eax
    ret
    .globl asm_shl64
    .type asm_shl64, @function
asm_shl64:
    movl %esi, %ecx
    movq %rdi, %rax
    shlq %cl, %rax
    ret
    .globl asm_shr64_imm
    .type asm_shr64_imm, @function
asm_shr64_imm:
    shrq $4, %rdi
    movq %rdi, %rax
    ret
