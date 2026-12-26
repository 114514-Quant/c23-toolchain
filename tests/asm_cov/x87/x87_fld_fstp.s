# W5-A-X87 file 1/4: fld / fstp memory forms (m32/m64/m80) and register forms.
# One instruction per line, grouped by operand form. No cross-file symbols; no local labels.
    .text
    .globl x87_fld_fstp
x87_fld_fstp:
    # --- group: fld m32 (flds) ---
    flds (%rax)
    flds 4(%rax)
    flds -8(%rbp)
    flds 1024(%rbx,%rsi,4)
    # --- group: m64 (fldl) ---
    fldl (%rax)
    fldl 8(%rax)
    fldl -16(%rbp)
    fldl 2048(%rbx,%rsi,8)
    # --- group: fld m80 (fldt) ---
    fldt (%rax)
    fldt 16(%rax)
    fldt -32(%rbp)
    # --- group: fstp m32 (fstps) ---
    fstps (%rax)
    fstps 4(%rax)
    fstps -8(%rbp)
    fstps 1024(%rbx,%rsi,4)
    # --- group: fstp m64 (fstpl) ---
    fstpl (%rax)
    fstpl 8(%rax)
    fstpl -16(%rbp)
    fstpl 2048(%rbx,%rsi,8)
    # --- group: fstp m80 (fstpt) ---
    fstpt (%rax)
    fstpt 16(%rax)
    # --- group: fld register form %st(i) ---
    fld %st(0)
    fld %st(1)
    fld %st(2)
    fld %st(3)
    fld %st(4)
    fld %st(5)
    fld %st(6)
    fld %st(7)
    # --- group: fstp register form %st(i) ---
    fstp %st(0)
    fstp %st(1)
    fstp %st(2)
    fstp %st(3)
    fstp %st(4)
    fstp %st(5)
    fstp %st(6)
    fstp %st(7)
    # --- group: mixed load/store round trip through the stack ---
    flds (%rax)
    fldl 8(%rax)
    fstpl 8(%rax)
    fstps (%rax)
    fldt (%rax)
    fstpt (%rax)
    ret
