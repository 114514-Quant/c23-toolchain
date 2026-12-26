# W5-A-CTRL file 5/5: multi-byte nop forms and the int3 trap.
# NOTE: c23cc currently rejects every instruction in this file (see REPORT.md);
# GNU as 2.41 accepts all of them, which is what the acceptance gate checks.
    .text
    # --- group: canonical 2-byte nop via xchg ---
    xchg %ax, %ax
    # --- group: 3/4/5-byte nop with an explicit operand ---
    nopl %eax
    nopl (%rax)
    nopl 0(%rax)
    # --- group: nopw forms ---
    nopw 0(%rax, %rax, 1)
    nopw %cs:0x0(%rax, %rax, 1)
    # --- group: int3 trap instruction ---
    int3
    # --- group: nop padding around the trap ---
    nop
    int3
