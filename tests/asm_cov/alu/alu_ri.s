# W5-A-ALU: ALU two-operand instructions, register-immediate form.
# imm8 group and imm32 group, per width. One instruction per line.
    .text
    # --- 64-bit reg-imm8 ---
    addq $7, %rax
    subq $7, %rax
    adcq $7, %rax
    sbbq $7, %rax
    andq $7, %rax
    orq $7, %rax
    xorq $7, %rax
    cmpq $7, %rax
    testq $7, %rax
    # --- 64-bit reg-imm32 (fits in imm32, not imm8) ---
    addq $0x12345678, %rax
    subq $0x12345678, %rax
    adcq $0x12345678, %rax
    sbbq $0x12345678, %rax
    andq $0x12345678, %rax
    orq $0x12345678, %rax
    xorq $0x12345678, %rax
    cmpq $0x12345678, %rax
    testq $0x12345678, %rax
    # --- 32-bit reg-imm8 ---
    addl $7, %eax
    subl $7, %eax
    adcl $7, %eax
    sbbl $7, %eax
    andl $7, %eax
    orl $7, %eax
    xorl $7, %eax
    cmpl $7, %eax
    testl $7, %eax
    # --- 32-bit reg-imm32 ---
    addl $0x12345678, %eax
    subl $0x12345678, %eax
    adcl $0x12345678, %eax
    sbbl $0x12345678, %eax
    andl $0x12345678, %eax
    orl $0x12345678, %eax
    xorl $0x12345678, %eax
    cmpl $0x12345678, %eax
    testl $0x12345678, %eax
    # --- 16-bit reg-imm8 ---
    addw $7, %ax
    subw $7, %ax
    adcw $7, %ax
    sbbw $7, %ax
    andw $7, %ax
    orw $7, %ax
    xorw $7, %ax
    cmpw $7, %ax
    testw $7, %ax
    # --- 16-bit reg-imm16 ---
    addw $0x1234, %ax
    subw $0x1234, %ax
    adcw $0x1234, %ax
    sbbw $0x1234, %ax
    andw $0x1234, %ax
    orw $0x1234, %ax
    xorw $0x1234, %ax
    cmpw $0x1234, %ax
    testw $0x1234, %ax
    # --- 8-bit reg-imm8 ---
    addb $7, %al
    subb $7, %al
    adcb $7, %al
    sbbb $7, %al
    andb $7, %al
    orb $7, %al
    xorb $7, %al
    cmpb $7, %al
    testb $7, %al
    # --- immediates on REX-extended registers ---
    addq $7, %r8
    subq $0x12345678, %r9
    addl $7, %r10d
    xorl $0x12345678, %r11d
    addw $7, %r12w
    addb $7, %r13b
    # --- negative immediates ---
    addq $-1, %rax
    subq $-128, %rbx
    addl $-1, %ecx
    subw $-2, %dx
    addb $-1, %bl
