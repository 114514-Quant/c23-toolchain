# W5-A-CTRL file 4/5: syscall, ud2 and single-byte nop in control-flow contexts.
# Local labels only. One instruction per line, grouped by operand form.
    .text
    .globl ctrl_misc
ctrl_misc:
    # --- group: syscall with the conventional register setup ---
    movl $1, %eax
    movl $0, %edi
    syscall
    # --- group: ud2 trap between control-flow edges ---
    jmp .Lm1
    ud2
.Lm1:
    ud2
    je .Lm2
    nop
.Lm2:
    nop
    # --- group: syscall after a failed compare (flags do not gate syscall) ---
    xorl %eax, %eax
    cmp %rax, %rax
    syscall
    # --- group: nop immediately before ret ---
    nop
    ret
