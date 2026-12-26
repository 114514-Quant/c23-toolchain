# W5-A-ALU: ALU two-operand instructions with memory operands.
# reg-mem, mem-reg, mem-imm forms, with plain / disp / base+index addressing.
    .text
    # --- 64-bit reg-mem (simple base) ---
    addq %rax, (%rsp)
    subq %rax, (%rsp)
    adcq %rax, (%rsp)
    sbbq %rax, (%rsp)
    andq %rax, (%rsp)
    orq %rax, (%rsp)
    xorq %rax, (%rsp)
    cmpq %rax, (%rsp)
    testq %rax, (%rsp)
    # --- 32-bit reg-mem ---
    addl %eax, (%rsp)
    subl %eax, (%rsp)
    adcl %eax, (%rsp)
    sbbl %eax, (%rsp)
    andl %eax, (%rsp)
    orl %eax, (%rsp)
    xorl %eax, (%rsp)
    cmpl %eax, (%rsp)
    testl %eax, (%rsp)
    # --- 16-bit and 8-bit reg-mem ---
    addw %ax, (%rsp)
    subw %ax, (%rsp)
    xorw %ax, (%rsp)
    cmpw %ax, (%rsp)
    addb %al, (%rsp)
    subb %al, (%rsp)
    xorb %al, (%rsp)
    cmpb %al, (%rsp)
    # --- 64-bit mem-reg ---
    addq (%rsp), %rax
    subq (%rsp), %rax
    adcq (%rsp), %rax
    sbbq (%rsp), %rax
    andq (%rsp), %rax
    orq (%rsp), %rax
    xorq (%rsp), %rax
    cmpq (%rsp), %rax
    testq (%rsp), %rax
    # --- 32-bit mem-reg ---
    addl (%rsp), %eax
    subl (%rsp), %eax
    adcl (%rsp), %eax
    sbbl (%rsp), %eax
    andl (%rsp), %eax
    xorl (%rsp), %eax
    cmpl (%rsp), %eax
    testl (%rsp), %eax
    # --- 16-bit and 8-bit mem-reg ---
    addw (%rsp), %ax
    xorw (%rsp), %ax
    cmpw (%rsp), %ax
    addb (%rsp), %al
    xorb (%rsp), %al
    cmpb (%rsp), %al
    # --- 64-bit mem-imm ---
    addq $7, (%rsp)
    subq $7, (%rsp)
    adcq $7, (%rsp)
    sbbq $7, (%rsp)
    andq $7, (%rsp)
    orq $7, (%rsp)
    xorq $7, (%rsp)
    cmpq $7, (%rsp)
    testq $7, (%rsp)
    # --- 32-bit mem-imm ---
    addl $7, (%rsp)
    subl $7, (%rsp)
    adcl $7, (%rsp)
    sbbl $7, (%rsp)
    andl $7, (%rsp)
    orl $7, (%rsp)
    xorl $7, (%rsp)
    cmpl $7, (%rsp)
    testl $7, (%rsp)
    # --- 16-bit and 8-bit mem-imm ---
    addw $7, (%rsp)
    xorw $7, (%rsp)
    cmpw $7, (%rsp)
    addb $7, (%rsp)
    xorb $7, (%rsp)
    cmpb $7, (%rsp)
    # --- displacement addressing (rbp frame, negative disp) ---
    addq %rax, -8(%rbp)
    subq %rax, -16(%rbp)
    xorq %rax, -24(%rbp)
    addq -8(%rbp), %rax
    subq -16(%rbp), %rax
    xorq -24(%rbp), %rax
    addq $7, -8(%rbp)
    addl %eax, -4(%rbp)
    addl -4(%rbp), %eax
    addl $7, -4(%rbp)
    addw %ax, -2(%rbp)
    addw -2(%rbp), %ax
    addb %al, -1(%rbp)
    addb -1(%rbp), %al
    # --- base+index*scale addressing ---
    addq %rax, (%rsp,%rdi,8)
    subq %rax, 16(%rsp,%rdi,8)
    xorq %rax, (%rdi,%rsi,4)
    addq (%rsp,%rdi,8), %rax
    subq 16(%rsp,%rdi,8), %rax
    addl %eax, (%rsp,%rdi,4)
    addl (%rsp,%rdi,4), %eax
    addw %ax, (%rdi,%rsi,2)
    addb %al, (%rdi,%rsi,1)
    # --- large 32-bit displacements ---
    addq %rax, 4096(%rsp)
    subq 4096(%rsp), %rax
    addl $7, 8192(%rbp)
    addq %rax, -4096(%rbp)
