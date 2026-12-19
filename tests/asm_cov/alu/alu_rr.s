# W5-A-ALU: ALU two-operand instructions, register-register form.
# Grouped by width; one instruction per line. No symbols, no labels.
    .text
    # --- 64-bit reg-reg: add/sub/adc/sbb/and/or/xor/cmp/test ---
    addq %rbx, %rax
    subq %rbx, %rax
    adcq %rbx, %rax
    sbbq %rbx, %rax
    andq %rbx, %rax
    orq %rbx, %rax
    xorq %rbx, %rax
    cmpq %rbx, %rax
    testq %rbx, %rax
    # --- 32-bit reg-reg ---
    addl %ebx, %eax
    subl %ebx, %eax
    adcl %ebx, %eax
    sbbl %ebx, %eax
    andl %ebx, %eax
    orl %ebx, %eax
    xorl %ebx, %eax
    cmpl %ebx, %eax
    testl %ebx, %eax
    # --- 16-bit reg-reg ---
    addw %bx, %ax
    subw %bx, %ax
    adcw %bx, %ax
    sbbw %bx, %ax
    andw %bx, %ax
    orw %bx, %ax
    xorw %bx, %ax
    cmpw %bx, %ax
    testw %bx, %ax
    # --- 8-bit reg-reg ---
    addb %bl, %al
    subb %bl, %al
    adcb %bl, %al
    sbbb %bl, %al
    andb %bl, %al
    orb %bl, %al
    xorb %bl, %al
    testb %bl, %al
    # --- 64-bit reg-reg, REX-extended registers ---
    addq %r9, %r8
    subq %r10, %r8
    adcq %r11, %r8
    sbbq %r12, %r8
    andq %r13, %r8
    orq %r14, %r8
    xorq %r15, %r8
    cmpq %r9, %r10
    testq %r10, %r11
    # --- 32-bit reg-reg, REX-extended registers ---
    addl %r9d, %r8d
    subl %r10d, %r8d
    adcl %r11d, %r8d
    sbbl %r12d, %r8d
    andl %r13d, %r8d
    orl %r14d, %r8d
    xorl %r15d, %r8d
    cmpl %r9d, %r10d
    testl %r10d, %r11d
    # --- 8-bit reg-reg, REX-extended byte registers (sil/dil/bpl/spl) ---
    addb %sil, %dil
    subb %dil, %sil
    adcb %bpl, %spl
    sbbb %spl, %bpl
    andb %r9b, %r10b
    orb %r11b, %r12b
    xorb %r13b, %r14b
    cmpb %r15b, %r8b
    testb %r8b, %r9b
    # --- 16-bit reg-reg, REX-extended word registers ---
    addw %r9w, %r8w
    subw %r10w, %r8w
    adcw %r11w, %r8w
    sbbw %r12w, %r8w
    andw %r13w, %r8w
    orw %r14w, %r8w
    xorw %r15w, %r8w
    cmpw %r9w, %r10w
    testw %r10w, %r11w
    # --- mixed register pairs, 64-bit ---
    addq %rcx, %rdx
    subq %rsi, %rdi
    adcq %rbp, %rsp
    sbbq %rdi, %rsi
    andq %rdx, %rcx
    orq %rax, %rcx
    xorq %rcx, %rdx
    cmpq %rsi, %rdi
    testq %rbp, %rbx
