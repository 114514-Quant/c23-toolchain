# W5-A-MOV: xchg + cmovcc (all 16 conditions)
# NOTE: c23cc currently rejects every xchg and cmovcc form (see REPORT.md);
# this file is validated with GNU as only.
.text
# ---- xchg reg,reg ----
xchgq %rax, %rbx
xchgl %eax, %ecx
xchgw %ax, %bx
xchgb %al, %bl
xchgq %r8, %r9
xchgq %r10, %r11
# ---- xchg with memory ----
xchgq %rax, (%rsp)
xchgq %rbx, (%r12)
xchgl 16(%rbp), %edx
xchgw -8(%rsi), %di
xchgb 127(%r13), %al
xchgq %rcx, (%rax,%rbx,8)
xchgq %r10, 4096(%r11)
xchgb %r14b, (%r15)
# ---- cmovq reg,reg (64) ----
cmovoq %rax, %rbx
cmovnoq %rax, %rbx
cmovbq %rax, %rbx
cmovaeq %rax, %rbx
cmoveq %rax, %rbx
cmovneq %rax, %rbx
cmovbeq %rax, %rbx
cmovaq %rax, %rbx
cmovsq %rax, %rbx
cmovnsq %rax, %rbx
cmovpq %rax, %rbx
cmovnpq %rax, %rbx
cmovlq %rax, %rbx
cmovgeq %rax, %rbx
cmovleq %rax, %rbx
cmovgq %rax, %rbx
# ---- cmovcc 32/16-bit ----
cmovzl %ecx, %edx
cmovnel %r8d, %r9d
cmovll %r10d, %r11d
cmovzw %ax, %bx
cmovlw %si, %di
# ---- cmovcc mem,reg ----
cmovzq (%rax), %rbx
cmovneq 32(%r12), %r13
cmovlq -2048(%r14,%r15,8), %r8
