# W5-A-MOV: mov -- all widths, reg/imm/mem forms, movabs, special encodings
# (immediates in decimal: c23cc does not accept hex literals, see report)
.text
# ---- mov reg,reg (64) ----
movq %rax, %rbx
movq %rcx, %rdx
movq %r8, %r15
movq %rsi, %rdi
# ---- mov reg,reg (32) ----
movl %eax, %ebx
movl %r8d, %r11d
movl %r14d, %r9d
# ---- mov reg,reg (16) ----
movw %ax, %bx
movw %si, %di
movw %r8w, %r12w
# ---- mov reg,reg (8) ----
movb %al, %bl
movb %sil, %dil
movb %r8b, %r11b
movb %r14b, %r9b
# ---- mov imm,reg ----
movb $127, %al
movb $-1, %bl
movw $4660, %cx
movw $-2, %dx
movl $305419896, %eax
movl $-1, %r10d
movq $305419896, %rax
movq $-1, %r11
movq $2147483647, %r14
# ---- movabs imm64 ----
movabsq $1234605616436508552, %rax
movabsq $-9223372036854775808, %r10
movabsq $-1, %rdi
# ---- mov imm,mem ----
movq $1, (%rsp)
movl $2, (%rbp)
movw $3, (%r12)
movb $4, (%r13)
# ---- mov mem,reg: base only ----
movq (%rax), %rbx
movl (%rcx), %edx
movw (%rsi), %di
movb (%r8), %cl
movq (%r9), %r10
# ---- base + disp8 ----
movq 8(%rsp), %rax
movq -16(%rbp), %rbx
movl 32(%r12), %r13d
movb 127(%r13), %al
movb -128(%rbx), %cl
movw 100(%r14), %r15w
# ---- base + disp32 ----
movq 4096(%rax), %rbx
movl -4096(%rcx), %edx
movq 2147483647(%r8), %r9
# ---- rip-relative (local data symbol) ----
movq .Ldat(%rip), %rax
movb .Ldat(%rip), %cl
movl .Ldat+4(%rip), %edx
# ---- special encodings: %rsp/%rbp/%r12/%r13 ----
movq %rax, (%rsp)
movq %rbx, (%r12)
movq 0(%r13), %rax
movq %rbp, 0(%rsp)
movq %r12, (%rbp)
movb %r13b, (%rsp)
movw %r14w, (%r12)
movq (%rsp,%r12,1), %r13
.data
.Ldat:
.quad 4886713520267939372
.quad 0
