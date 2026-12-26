# W5-A-CTRL file 3/4: call/ret, push/pop in all operand forms, leave.
# Local labels only. One instruction per line, grouped by operand form.
    .text
    .globl ctrl_stack
ctrl_stack:
    # --- group: push, register operand ---
    push %rax
    push %rbx
    push %rcx
    push %rdx
    push %rsi
    push %rdi
    push %rbp
    push %r8
    push %r9
    push %r15
    # --- group: push, immediate operand ---
    push $1
    push $-1
    push $127
    push $128
    push $-128
    push $-129
    push $32767
    push $2147483647
    # --- group: push, memory operand ---
    push (%rsp)
    push (%rbp)
    push 8(%rsp)
    push -8(%rbp)
    push 16(%rbp,%rax,8)
    push 4096(%rsp)
    # --- group: pop, register operand ---
    pop %r15
    pop %r9
    pop %r8
    pop %rbp
    pop %rdi
    pop %rsi
    pop %rdx
    pop %rcx
    pop %rbx
    pop %rax
    # --- group: pop, memory operand ---
    pop (%rsp)
    pop 8(%rsp)
    # --- group: leave ---
    leave
    # --- group: call / ret, direct, forward and backward ---
    call .Lsub1
    call .Lsub2
    ret
.Lsub1:
    call .Lsub2
    ret
.Lsub2:
    ret
