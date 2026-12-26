# W5-A-ALU: unary ALU instructions (inc/dec/neg/not), all widths, reg and mem.
    .text
    # --- 64-bit unary, register ---
    incq %rax
    decq %rax
    negq %rax
    notq %rax
    incq %r8
    decq %r9
    negq %r10
    notq %r11
    # --- 32-bit unary, register ---
    incl %eax
    decl %eax
    negl %eax
    notl %eax
    incl %r8d
    decl %r9d
    negl %r10d
    notl %r11d
    # --- 16-bit unary, register ---
    incw %ax
    decw %ax
    negw %ax
    notw %ax
    incw %r8w
    decw %r9w
    negw %r10w
    notw %r11w
    # --- 8-bit unary, register ---
    incb %al
    decb %al
    negb %al
    notb %al
    incb %sil
    decb %dil
    negb %bpl
    notb %spl
    incb %r8b
    decb %r9b
    negb %r10b
    notb %r11b
    # --- 64-bit unary, memory ---
    incq (%rsp)
    decq (%rsp)
    negq (%rsp)
    notq (%rsp)
    incq -8(%rbp)
    decq -16(%rbp)
    negq 16(%rsp,%rdi,8)
    notq 4096(%rsp)
    # --- 32/16/8-bit unary, memory ---
    incl (%rsp)
    decl (%rsp)
    negl (%rsp)
    notl (%rsp)
    incw (%rsp)
    decw (%rsp)
    incb (%rsp)
    decb (%rsp)
    negb (%rsp)
    notb (%rsp)
