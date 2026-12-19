# W5-A-MOV: setcc (all 16 conditions, reg + mem forms)
.text
# ---- setcc reg ----
seto %al
setno %bl
setb %cl
setae %dl
sete %sil
setne %dil
sets %r8b
setns %r9b
setp %r10b
setnp %r11b
setl %r12b
setge %r13b
setle %r14b
setg %r15b
# ---- setcc mem ----
sete (%rsp)
setne (%rbp)
setb 64(%r12)
seta (%r13,%r14,1)
setge -128(%rbx)
setl 4096(%r8)
