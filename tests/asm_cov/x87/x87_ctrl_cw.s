# W5-A-X87 file 4/4: x87 compare/control.
# fucomip/fcomip followed by conditional jumps (the CTRL group, local labels only here),
# fldz/fld1 constants, fnstcw/fldcw control-word store/load, fnstsw status word.
# One instruction per line, grouped by operand form. No cross-file symbols.
    .text
    .globl x87_ctrl_cw
x87_ctrl_cw:
    # --- group: fldz / fld1 constants ---
    fldz
    fld1
    # --- group: fnstcw / fldcw control word ---
    fnstcw (%rsp)
    fnstcw 2(%rsp)
    fnstcw -2(%rbp)
    fldcw (%rsp)
    fldcw 2(%rsp)
    fldcw -2(%rbp)
    # --- group: fnstsw status word ---
    fnstsw (%rsp)
    fnstsw 2(%rsp)
    fnstsw %ax
    # --- CTRL group: fucomip/fcomip + conditional branches on local labels ---
    fucomip %st(1), %st
    jbe .Lx1
.Lx1:
    fucomip %st(1), %st
    ja .Lx2
.Lx2:
    fucomip %st(1), %st
    je .Lx3
.Lx3:
    fucomip %st(1), %st
    jne .Lx4
.Lx4:
    fucomip %st(1), %st
    jae .Lx5
.Lx5:
    fucomip %st(1), %st
    jb .Lx6
.Lx6:
    fcomip %st(1), %st
    jbe .Lx7
.Lx7:
    fcomip %st(1), %st
    ja .Lx8
.Lx8:
    fcomip %st(1), %st
    jne .Lx9
.Lx9:
    fucomip
    jz .Lx10
.Lx10:
    fucomip %st(2), %st
    jz .Lx11
.Lx11:
    # --- group: compare then branch on numeric local labels ---
    fucomip %st(1), %st
    jbe 1f
1:
    fcomip %st(1), %st
    je 1f
1:
    ret
