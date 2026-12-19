# W5-A-X87 file 3/4: x87 stack arithmetic.
# fadd/fsub/fsubr/fmul/fdiv/fdivr in st-register form and p (pop) form, fxch, fchs, fabs.
# One instruction per line, grouped by operand form. No cross-file symbols; no local labels.
    .text
    .globl x87_arith
x87_arith:
    # --- group: p forms, no operands (pop variants, st(1) <- st(1) op st(0)) ---
    faddp
    fsubp
    fsubrp
    fmulp
    fdivp
    fdivrp
    # --- group: st-register form, destination st(0) (D8 C0+i encodings) ---
    fadd %st(1), %st
    fadd %st(2), %st
    fsub %st(1), %st
    fsub %st(2), %st
    fsubr %st(1), %st
    fsubr %st(2), %st
    fmul %st(1), %st
    fmul %st(2), %st
    fdiv %st(1), %st
    fdiv %st(2), %st
    fdivr %st(1), %st
    fdivr %st(2), %st
    # --- group: st-register form, destination st(i) (DC C0+i encodings) ---
    fadd %st, %st(1)
    fadd %st, %st(3)
    fsub %st, %st(1)
    fsub %st, %st(3)
    fsubr %st, %st(1)
    fsubr %st, %st(3)
    fmul %st, %st(1)
    fmul %st, %st(3)
    fdiv %st, %st(1)
    fdiv %st, %st(3)
    fdivr %st, %st(1)
    fdivr %st, %st(3)
    # --- group: p forms with explicit register operands (DE C0+i encodings) ---
    faddp %st, %st(1)
    faddp %st, %st(2)
    fsubp %st, %st(1)
    fsubp %st, %st(2)
    fsubrp %st, %st(1)
    fsubrp %st, %st(2)
    fmulp %st, %st(1)
    fmulp %st, %st(2)
    fdivp %st, %st(1)
    fdivp %st, %st(2)
    fdivrp %st, %st(1)
    fdivrp %st, %st(2)
    # --- group: fxch ---
    fxch
    fxch %st(1)
    fxch %st(2)
    fxch %st(3)
    fxch %st(4)
    fxch %st(5)
    fxch %st(6)
    fxch %st(7)
    # --- group: fchs / fabs (unary, no operands) ---
    fchs
    fabs
    fchs
    fabs
    # --- group: arithmetic interleaved with stack traffic ---
    fld1
    fchs
    fxch %st(1)
    faddp
    fmulp
    fdivrp
    ret
