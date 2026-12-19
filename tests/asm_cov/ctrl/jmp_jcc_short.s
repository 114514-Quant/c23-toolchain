# W5-A-CTRL file 1/4: jmp and jcc with 8-bit (short) displacements.
# Local labels only; forward and backward targets. One instruction per line,
# grouped by operand form. GNU as 2.41 reference encoding.
    .text
    .globl ctrl_jcc_short
ctrl_jcc_short:
    # --- group: unconditional jmp, short, forward ---
    jmp .Ls1
    nop
.Ls1:
    jmp .Ls2
    nop
    nop
.Ls2:
    # --- group: signed conditional jumps, short, forward ---
    cmp %rax, %rbx
    jg .Lg1
    nop
.Lg1:
    jge .Lg2
    nop
.Lg2:
    jl .Lg3
    nop
.Lg3:
    jle .Lg4
    nop
.Lg4:
    # --- group: unsigned conditional jumps, short, forward ---
    ja .Lu1
    nop
.Lu1:
    jae .Lu2
    nop
.Lu2:
    jb .Lu3
    nop
.Lu3:
    jbe .Lu4
    nop
.Lu4:
    # --- group: equality conditional jumps, short, forward ---
    je .Le1
    nop
.Le1:
    jne .Le2
    nop
.Le2:
    # --- group: flag conditional jumps, short, forward ---
    js .Lf1
    nop
.Lf1:
    jns .Lf2
    nop
.Lf2:
    jo .Lf3
    nop
.Lf3:
    jno .Lf4
    nop
.Lf4:
    jp .Lf5
    nop
.Lf5:
    jnp .Lf6
    nop
.Lf6:
    jpe .Lf7
    nop
.Lf7:
    jpo .Lf8
    nop
.Lf8:
    # --- group: carry conditional jumps, short, forward ---
    jc .Lc1
    nop
.Lc1:
    jnc .Lc2
    nop
.Lc2:
    # --- group: negated-range aliases, short, forward ---
    jna .Ln1
    nop
.Ln1:
    jnae .Ln2
    nop
.Ln2:
    jnb .Ln3
    nop
.Ln3:
    jnbe .Ln4
    nop
.Ln4:
    jng .Ln5
    nop
.Ln5:
    jnge .Ln6
    nop
.Ln6:
    jnl .Ln7
    nop
.Ln7:
    jnle .Ln8
    nop
.Ln8:
    # --- group: backward short jumps (displacement negative) ---
    jmp .Lb1
.Lb1:
    jmp .Lb2
    nop
.Lb2:
    je .Lb3
    nop
.Lb3:
    jne .Lb4
    nop
.Lb4:
    jg .Lb5
    nop
.Lb5:
    jb .Lb6
    nop
.Lb6:
    js .Lb7
    nop
.Lb7:
    jo .Lb8
    nop
.Lb8:
    # --- group: short jump over exactly one instruction ---
    jmp .Lone
    ret
.Lone:
    # --- group: backward jump to the very next instruction (disp -1 chain) ---
    jmp .Lz2
.Lz1:
    jmp .Lz3
.Lz2:
    jmp .Lz1
.Lz3:
    # --- group: short jump skipping two instructions ---
    jmp .Ltwo
    nop
    nop
.Ltwo:
    xorl %eax, %eax
    ret
