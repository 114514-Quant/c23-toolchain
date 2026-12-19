# W5-A-MOV: movzx / movsx / movsxd + lea (all addressing modes)
.text
# ---- movzx: 8->16, 8->32, 8->64, 16->32, 16->64, 32->64 ----
movzbl (%rax), %ebx
movzbl (%r8), %r9d
movzwl (%rcx), %edx
movzwl (%r9), %r10d
movzwq (%rdx), %rsi
movzbl 16(%rdi), %r11d
movzwl -32(%rsi), %r12d
# ---- movzx reg,reg ----
movzbw %al, %bx
movzbl %bl, %ecx
movzbq %r8b, %r9
movzwl %cx, %edx
movzwq %si, %rdi
# ---- movsx ----
movsbl (%rax), %ebx
movsbw %al, %bx
movswl (%rcx), %edx
movswq (%rdx), %rsi
movslq 32(%rdi), %r11
movsbl %bl, %ecx
movswl %cx, %edx
movslq %edx, %r8
movsbq %r9b, %r10
movslq -128(%rbp), %r13
# ---- movsxd (32->64 sign extend, AT&T spelling movslq) ----
movslq (%rax), %rbx
# ---- lea: base ----
leaq (%rbx), %rax
leal (%ecx), %edx
# ---- lea: base + disp8 ----
leaq 16(%rsp), %rax
leaq -32(%rbp), %rbx
leal 64(%r12), %r13d
leaq 127(%r13), %r14
leaq -128(%r14), %r15
# ---- lea: base + disp32 ----
leaq 4096(%rax), %rbx
leaq -4096(%rcx), %rdx
# ---- lea: base + index*scale ----
leaq (%rax,%rbx,8), %rcx
leaq (%rdx,%rsi,4), %rdi
leal (%r8d,%r9d,2), %r10d
leaq -2048(%r11,%r12,8), %r13
# ---- lea: index*scale, no base ----
leaq (,%rax,8), %rbx
leaq (,%rcx,4), %rdx
leaq (,%r10,1), %r11
# ---- lea: rip-relative ----
leaq .Ldat2(%rip), %rax
leaq .Ldat2+8(%rip), %r9
# ---- lea: special encodings rsp/rbp/r12/r13 ----
leaq (%rsp), %rax
leaq 8(%rsp), %rbx
leaq (%r12), %rcx
leaq 0(%r13), %rdx
leaq (%rbp), %rsi
leaq (%rsp,%r14,1), %r15
.data
.Ldat2:
.quad 1
.quad 2
