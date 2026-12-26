# W5-A-X87 file 2/4: integer load/store between x87 stack and memory.
# fild (m16/m32/m64), fistp (m16/m32/m64), fisttp (m16/m32/m64).
# One instruction per line, grouped by operand form. No cross-file symbols; no local labels.
    .text
    .globl x87_int_io
x87_int_io:
    # --- group: fild m16 (filds) ---
    filds (%rax)
    filds 2(%rax)
    filds -2(%rbp)
    # --- group: fild m32 (fildl) ---
    fildl (%rax)
    fildl 4(%rax)
    fildl -4(%rbp)
    fildl 4096(%rdx,%rcx,4)
    # --- m64 (fildll) ---
    fildll (%rax)
    fildll 8(%rax)
    fildll -8(%rbp)
    # --- fistp m16 (fistps) ---
    fistps (%rax)
    fistps 2(%rax)
    fistps -2(%rbp)
    # --- fistp m32 (fistpl) ---
    fistpl (%rax)
    fistpl 4(%rax)
    fistpl -4(%rbp)
    # --- fistp m64 (fistpq) ---
    fistpq (%rax)
    fistpq 8(%rax)
    fistpq -8(%rbp)
    # --- fisttp m16/m32/m64 ---
    fisttps (%rax)
    fisttps 2(%rax)
    fisttpl (%rax)
    fisttpl 4(%rax)
    fisttpq (%rax)
    fisttpq 8(%rax)
    # --- load/store round trips through the integer types ---
    filds (%rax)
    fistps 2(%rax)
    fildl 4(%rax)
    fistpl 4(%rax)
    fildll 8(%rax)
    fistpq 8(%rax)
    ret
