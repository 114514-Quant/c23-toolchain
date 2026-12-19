# W5-A-CTRL file 2/4: jmp and jcc with 32-bit (near) displacements.
# Targets are placed beyond a +127-byte gap so the assembler must emit a rel32
# encoding; backward near jumps follow. Padding is c23cc-compatible 3-byte
# `mov %rax,%rax` so both assemblers can be compared byte for byte.
    .text
    .globl ctrl_jcc_near
ctrl_jcc_near:
    # --- group: near jmp, forward (gap > 127 bytes) ---
    jmp .Ln1
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
.Ln1:
    # --- group: near je, forward ---
    cmp %rax, %rbx
    je .Ln2
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
.Ln2:
    # --- group: near jne, forward ---
    jne .Ln3
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
.Ln3:
    # --- group: near ja, forward ---
    ja .Ln4
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
.Ln4:
    # --- group: near js, forward ---
    js .Ln5
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
.Ln5:
    # --- group: near jmp, backward (gap > 127 bytes above) ---
    jmp .Ln1
    # --- group: near jl, backward ---
    jl .Ln2
    # --- group: near jg, backward ---
    jg .Ln3
    # --- group: near jump chain, forward then back ---
    jmp .Ln6
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
    mov %rax, %rax
.Ln6:
    jmp .Ln4
    xorl %eax, %eax
    ret
