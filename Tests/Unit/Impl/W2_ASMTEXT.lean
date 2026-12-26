/-  Tests.Unit.Impl.W2_ASMTEXT — implementer-owned unit tests of task W2-ASMTEXT (group "impl-w2-asmtext").
    Focused tests of the GNU as AT&T-syntax parser/printer pair (`Asm.parseAsm` / `Asm.printAsm`):
    directive handling, operand forms, and the `parseAsm (printAsm p) = p` round-trip. -/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_ASMTEXT
open C23 C23 C23.Test C23.X86

-- parse `src`, expect exactly the item list `expected`
def pi (name : String) (src : String) (expected : List X86.AsmItem) : Case :=
  eqStr s!"parse: {name}" (fun _ => match Asm.parseAsm "t.s" src with
    | .ok p => if p.toList == expected then "ok" else "MISMATCH: " ++ reprStr p.toList
    | .error d => "ERROR: " ++ d.msg) "ok"
-- round-trip: parseAsm (printAsm p) = p
def rt (name : String) (p : X86.AsmProgram) : Case :=
  eqStr s!"rt: {name}" (fun _ => match Asm.parseAsm "rt.s" (Asm.printAsm p) with
    | .ok q => if q == p then "ok" else "MISMATCH: " ++ reprStr q
    | .error d => "ERROR: " ++ d.msg) "ok"
-- parse must fail
def perr (name : String) (src : String) : Case :=
  eqStr s!"err: {name}" (fun _ => match Asm.parseAsm "t.s" src with
    | .ok _ => "PARSED"
    | .error _ => "ERROR") "ERROR"
-- print one instruction exactly (PH2-FIX-ASM-PRINT: register names at operand width)
def prI (name : String) (i : X86.Instr) (expected : String) : Case :=
  eqStr s!"print: {name}" (fun _ => Asm.printInstr i) expected
-- print one whole program exactly
def prP (name : String) (p : X86.AsmProgram) (expected : String) : Case :=
  eqStr s!"print: {name}" (fun _ => Asm.printAsm p) expected
def dI (d : DataItem) : X86.AsmItem := .data d
def iI (i : X86.Instr) : X86.AsmItem := .instr i
def r (n : X86.Reg) : X86.Opnd := .reg (.phys n)
def g (n : X86.Reg) : X86.GPR := .phys n
def mD (d : Int) (b : X86.Reg) : X86.Opnd := .mem { base := .reg (.phys b), disp := d }

def cases : List Case := [
    -- directives: label, .globl, .type, .size
    pi "label-globl" ".text\nfoo:\n.globl foo\n.type foo,@function\n.size foo,16\n"
      [X86.AsmItem.section .text, X86.AsmItem.label "foo", X86.AsmItem.globl "foo",
       X86.AsmItem.symType "foo" .func, X86.AsmItem.symSize "foo" 16],
    -- .byte/.word/.long/.quad little-endian, .zero
    pi "data" ".data\n.byte 1,2,255\n.word 258\n.long 7\n.quad 8\n.zero 4\n"
      [X86.AsmItem.section .data, dI (DataItem.bytes #[1,2,255]), dI (DataItem.bytes #[2,1]),
       dI (DataItem.bytes #[7,0,0,0]), dI (DataItem.bytes #[8,0,0,0,0,0,0,0]),
       dI (DataItem.zero 4)],
    -- .asciz appends the NUL terminator
    pi "asciz" ".data\n.asciz \"hi\"\n" [X86.AsmItem.section .data, dI (DataItem.bytes #[104,105,0])],
    -- .long/.quad of a symbol (with addend) become relocations, plain ints stay constants
    pi "addr" ".data\n.long foo\n.quad foo+4\n.quad 12\n"
      [X86.AsmItem.section .data, dI (DataItem.addr "foo" 0 4), dI (DataItem.addr "foo" 4 8), dI (DataItem.bytes #[12,0,0,0,0,0,0,0])],
    -- scale is packed into the index pair
    pi "mem-sib" "movq (%rax,%rbx,4), %rcx\n"
      [iI (.mov .w64 (r .rcx) (.mem { base := .reg (.phys .rax), index := some (.phys .rbx, 4) }))],
    pi "mem-rip" "movl foo(%rip), %eax\n"
      [iI (.mov .w32 (r .rax) (.mem { base := .rip, sym := some "foo" }))],
    pi "mem-scale8" "leaq 16(,%r12,8), %rdi\n"
      [iI (.lea .w64 (g .rdi) { index := some (.phys .r12, 8), disp := 16 })],
    -- immediates, including negative
    pi "imm-neg" "addq $-1, %rbx\n" [iI (.alu .add .w64 (r .rbx) (.imm (-1)))],
    -- shift with no immediate count means %cl
    pi "shift-cl" "shlq %cl, %rbx\n" [iI (.shift .shl .w64 (r .rbx) none)],
    -- cmov: AT&T `cmovcc src, dst`
    pi "cmov" "cmove %edx, %eax\n" [iI (.cmov .e .w32 (g .rax) (r .rdx))],
    -- movzx / movsx with explicit widths
    pi "movzx" "movzbl (%rax), %edx\n" [iI (.movzx .w32 .w8 (g .rdx) (mD 0 .rax))],
    pi "movsx" "movslq %eax, %rdi\n" [iI (.movsx .w64 .w32 (g .rdi) (r .rax))],
    -- three-operand imul: AT&T `imul $imm, src, dst`
    pi "imul3" "imulq $7, %rcx, %rax\n" [iI (.imul3 .w64 (g .rax) (r .rcx) 7)],
    -- parse must reject junk
    perr "bad-mnemonic" "bogusq %rax, %rbx\n",
    perr "missing-operand" "movq %rax\n",
    perr "bad-imm" "movq $xyz, %rax\n",
    perr "bad-reg" "movq %qax, %rbx\n",
    -- round-trips: parseAsm (printAsm p) = p
    rt "basic"
      #[X86.AsmItem.instr (.mov .w64 (r .rax) (.imm 1)), X86.AsmItem.label "foo",
        X86.AsmItem.globl "foo", X86.AsmItem.instr (.jmp (X86.Target.sym "foo"))],
    rt "directives"
      #[.section .text, .globl "f", .symType "f" .func, .label "f",
        .instr (.mov .w64 (r .rax) (mD (-8) .rbp)), .instr (.call (X86.Target.sym "puts")),
        .symSize "f" 16, .align 8, .section .data,
        .data (DataItem.bytes #[1,2,3]), .data (DataItem.zero 4),
        .data (DataItem.addr "f" 0 8)],
    rt "instrs"
      #[.instr (.mov .w64 (r .rax) (mD 8 .rsp)),
        .instr (.movzx .w32 .w8 (g .rdx) (mD 0 .rax)),
        .instr (.movsx .w64 .w32 (g .rdi) (r .rax)),
        .instr (.lea .w64 (g .rdi) { index := some (.phys .rsi, 4) }),
        .instr (.alu .xor .w64 (r .rbx) (r .rcx)),
        .instr (.test .w32 (r .rax) (r .rdx)),
        .instr (.imul2 .w64 (g .rax) (r .rcx)),
        .instr (.imul3 .w32 (g .rax) (r .rcx) 7),
        .instr (.unary .neg .w64 (r .rbx)),
        .instr (.shift .sar .w64 (r .rdx) none),
        .instr (.setcc .e (r .rax)),
        .instr (.cdq .w32), .instr (.cltq),
        .instr (.push (.imm 42)), .instr (.pop (r .rbx)),
        .instr (.jcc .ne "L1"), .instr (.call (X86.Target.sym "puts")),
        .instr (.jmp (.ind (r .rax))),
        .instr (.ret), .instr (.syscall), .instr (.nop), .instr (.ud2),
        .instr (.sse .movss (.xmm (.phys 0)) (mD 4 .rsp)),
        .instr (.sse .pxor (.xmm (.phys 0)) (.xmm (.phys 1))),
        .instr (.sse .movdToX (.xmm (.phys 0)) (r .rax)),
        .instr (.sse .movdFromX (r .rax) (.xmm (.phys 0))),
        .instr (.sse .cvtss2sd (.xmm (.phys 0)) (.xmm (.phys 1))),
        .instr (.cvt .cvtsi2sd .w64 (.xmm (.phys 0)) (r .rax)),
        .instr (.cvt .cvttsd2si .w64 (r .rax) (.xmm (.phys 0))),
        .instr (.x87 (.fstpSt 1)), .instr (.x87 .faddp)]
  ]
  ++ [
    -- W4-ASMTEXT: GNU as mnemonic aliases normalize to canonical condition codes
    pi "alias-jnz" "jnz .Lloop\n" [iI (.jcc .ne ".Lloop")],
    pi "alias-setz" "setz %al\n" [iI (.setcc .e (r .rax))],
    pi "alias-cmovnae" "cmovnae %edx, %eax\n" [iI (.cmov .b .w32 (g .rax) (r .rdx))],
    -- dot-labels: `.Ldone:` must define a label, not be swallowed as a directive
    pi "dot-label" ".text\n.Ldone:\nret\n"
      [X86.AsmItem.section .text, X86.AsmItem.label ".Ldone", iI .ret],
    -- numeric local labels (setjmp.s): `1:` defines, `1f`/`1b` reference
    pi "local-label" "jnz 1f\n1:\nret\n"
      [iI (.jcc .ne "1"), X86.AsmItem.label "1", iI .ret],
    -- `;` statement separator (outside string literals)
    pi "semicolon-sep" "nop; ret\n" [iI .nop, iI .ret],
    pi "semicolon-in-string" ".asciz \"a;b\"\n" [dI (DataItem.bytes #[97,59,98,0])],
    -- `#` line comments and `/* */` block comments (inline and multi-line)
    pi "hash-comment" "ret # trailing\n" [iI .ret],
    pi "block-comment" "/* pre */\nret /* inline */\n" [iI .ret],
    -- .string/.asciz escape sequences
    pi "escape-nl" ".asciz \"a\\n\"\n" [dI (DataItem.bytes #[97,10,0])],
    pi "escape-oct-hex" ".string \"\\101\\x41\\t\\\\\\\"\"\n"
      [dI (DataItem.bytes #[65,65,9,92,34,0])],
    -- two-argument `.section` with flags
    pi "section-flags" ".section .rodata,\"a\"\n" [X86.AsmItem.section .rodata],
    -- `hlt` is a real phase-2 instruction
    pi "hlt-insn" "hlt\n" [iI .hlt],
    pi "int3-insn" "int3\n" [iI .int3],
    pi "lock-prefix" "lock\nincq (%rax)\n"
      [iI (.lock (.unary .inc .w64 (mD 0 .rax)))],
    pi "cpuid-insn" "cpuid\n" [iI .cpuid],
    pi "rdtsc-insn" "rdtsc\n" [iI .rdtsc],
    pi "pause-insn" "pause\n" [iI .pause],
    pi "mfence-insn" "mfence\n" [iI .mfence],
    pi "lfence-insn" "lfence\n" [iI .lfence],
    pi "sfence-insn" "sfence\n" [iI .sfence],
    pi "bswap-insn" "bswap %eax\n" [iI (.bswap .w32 (g .rax))],
    pi "popcnt-insn" "popcntq %rbx, %rcx\n" [iI (.popcnt .w64 (g .rcx) (r .rbx))],
    pi "bsf-insn" "bsfq %rax, %rdi\n" [iI (.bsf .w64 (g .rdi) (r .rax))],
    pi "bsr-insn" "bsrq %rax, %rdi\n" [iI (.bsr .w64 (g .rdi) (r .rax))],
    pi "xchg-insn" "xchgq %rbx, %rcx\n" [iI (.xchg .w64 (r .rcx) (g .rbx))],
    pi "xadd-insn" "xaddq %rbx, (%rax)\n" [iI (.xadd .w64 (mD 0 .rax) (g .rbx))],
    pi "cmpxchg-insn" "cmpxchgq %rbx, (%rax)\n" [iI (.cmpxchg .w64 (mD 0 .rax) (g .rbx))],
    pi "fs-prefix" "movl %fs:0, %eax\n"
      [iI (.mov .w32 (r .rax) (.mem { base := .none, disp := 0, seg := some .fs }))],
    pi "gotpcrel" "movq foo@GOTPCREL(%rip), %rax\n"
      [iI (.mov .w64 (r .rax) (.mem { base := .rip, sym := some "foo", symMod := .gotpcrel }))],
    pi "tpoff-mem" "movl $6, foo@tpoff\n"
      [iI (.mov .w32 (.mem { base := .none, disp := 0, sym := some "foo", symMod := .tpoff }) (.imm 6))],
    pi "set-directive" ".text\n.set alias, foo\n"
      [X86.AsmItem.section .text, X86.AsmItem.setSym "alias" "foo"],
    pi "local-directive" ".text\n.local foo\n"
      [X86.AsmItem.section .text, X86.AsmItem.localSym "foo"],
    pi "file-loc" ".file 1 \"a.c\"\n.loc 1 3 5\n"
      [X86.AsmItem.file 1 "a.c", X86.AsmItem.loc 1 3 5],
    pi "pushsection" ".pushsection .data\n.popsection\n"
      [X86.AsmItem.section .data, X86.AsmItem.section .text],
    pi "p2align" ".p2align 3\n" [X86.AsmItem.align 8]
  ]
  ++ [
    -- PH2-FIX-ASM-PRINT: every GPR operand is named at the instruction's operand width
    -- (GNU as / clang IAS reject `movl %rdi, %rax`).
    prI "mov-32" (.mov .w32 (r .rax) (r .rdi)) "movl %edi, %eax",
    prI "mov-64" (.mov .w64 (r .rax) (r .rdi)) "movq %rdi, %rax",
    prI "mov-16" (.mov .w16 (r .rax) (r .rdi)) "movw %di, %ax",
    prI "mov-8" (.mov .w8 (r .rax) (r .rdi)) "movb %dil, %al",
    prI "mov-8-spl" (.mov .w8 (r .rax) (r .rsp)) "movb %spl, %al",
    prI "mov-32-r8" (.mov .w32 (r .r8) (r .r9)) "movl %r9d, %r8d",
    prI "mov-8-mem" (.mov .w8 (mD 0 .rax) (r .rdi)) "movb %dil, 0(%rax)",
    prI "movzx-8-32" (.movzx .w32 .w8 (g .rax) (r .rdi)) "movzbl %dil, %eax",
    prI "movzx-16-64" (.movzx .w64 .w16 (g .rax) (r .rdi)) "movzwq %di, %rax",
    prI "movslq" (.movsx .w64 .w32 (g .rcx) (r .rax)) "movslq %eax, %rcx",
    prI "movsbl" (.movsx .w32 .w8 (g .rdx) (r .rdi)) "movsbl %dil, %edx",
    prI "add-32" (.alu .add .w32 (r .rcx) (r .rdx)) "addl %edx, %ecx",
    prI "xor-64-mem" (.alu .xor .w64 (r .rbx) (mD 0 .rax)) "xorq 0(%rax), %rbx",
    prI "test-32" (.test .w32 (r .rax) (r .rdx)) "testl %edx, %eax",
    prI "shl-32-cl" (.shift .shl .w32 (r .rax) none) "shll %cl, %eax",
    prI "sar-64-imm" (.shift .sar .w64 (r .rax) (some 3)) "sarq $3, %rax",
    prI "shr-8-r8b" (.shift .shr .w8 (r .r8) none) "shrb %cl, %r8b",
    prI "imul2-32" (.imul2 .w32 (g .rcx) (r .rdx)) "imull %edx, %ecx",
    prI "imul3-32" (.imul3 .w32 (g .rcx) (r .rcx) 3) "imull $3, %ecx, %ecx",
    prI "imul2-64-mem" (.imul2 .w64 (g .rax) (mD 8 .rsp)) "imulq 8(%rsp), %rax",
    prI "inc-32" (.unary .inc .w32 (r .rax)) "incl %eax",
    prI "dec-64-mem" (.unary .dec .w64 (mD 0 .rax)) "decq 0(%rax)",
    prI "neg-32" (.unary .neg .w32 (r .rax)) "negl %eax",
    prI "not-16" (.unary .not .w16 (r .rax)) "notw %ax",
    prI "sete-al" (.setcc .e (r .rax)) "sete %al",
    prI "setne-r8b" (.setcc .ne (r .r8)) "setne %r8b",
    prI "setg-dil" (.setcc .g (r .rdi)) "setg %dil",
    prI "cmovae-64" (.cmov .ae .w64 (g .rax) (r .rbx)) "cmovae %rbx, %rax",
    prI "cmovl-32" (.cmov .l .w32 (g .rax) (r .rdx)) "cmovl %edx, %eax",
    prI "xchg-32" (.xchg .w32 (r .rcx) (g .rbx)) "xchgl %ebx, %ecx",
    prI "xchg-64-mem" (.xchg .w64 (mD 0 .rax) (g .rbx)) "xchgq %rbx, 0(%rax)",
    prI "cmpxchg-32" (.cmpxchg .w32 (mD 0 .rax) (g .rbx)) "cmpxchgl %ebx, 0(%rax)",
    prI "popcnt-32" (.popcnt .w32 (g .rcx) (r .rdx)) "popcntl %edx, %ecx",
    prI "bsf-64" (.bsf .w64 (g .rdi) (r .rax)) "bsfq %rax, %rdi",
    prI "bsr-16" (.bsr .w16 (g .rax) (r .rbx)) "bsrw %bx, %ax",
    prI "bswap-32" (.bswap .w32 (g .rax)) "bswapl %eax",
    prI "lea-64-sib" (.lea .w64 (g .rcx) { base := .reg (.phys .rax), index := some (.phys .rbx, 4) })
      "leaq 0(%rax,%rbx,4), %rcx",
    prI "lea-32" (.lea .w32 (g .rax) { base := .reg (.phys .rax) }) "leal 0(%rax), %eax",
    prI "movd-to-x" (.sse .movdToX (.xmm (.phys 0)) (r .rax)) "movd %eax, %xmm0",
    prI "movq-to-x" (.sse .movqToX (.xmm (.phys 0)) (r .rax)) "movq %rax, %xmm0",
    prI "movd-from-x" (.sse .movdFromX (r .rax) (.xmm (.phys 0))) "movd %xmm0, %eax",
    prI "cvtsi2ss-32" (.cvt .cvtsi2ss .w32 (.xmm (.phys 0)) (r .rax)) "cvtsi2ssl %eax, %xmm0",
    prI "cvtsi2sd-64" (.cvt .cvtsi2sd .w64 (.xmm (.phys 0)) (r .rax)) "cvtsi2sdq %rax, %xmm0",
    prI "cvttsd2si-32" (.cvt .cvttsd2si .w32 (r .rax) (.xmm (.phys 0))) "cvttsd2si %xmm0, %eax",
    -- round trips of the width-correct forms
    rt "widths-1"
      #[.instr (.mov .w32 (r .rax) (r .rdi)), .instr (.mov .w8 (r .rax) (r .rsp)),
        .instr (.movzx .w32 .w8 (g .rax) (r .rdi)), .instr (.movsx .w64 .w32 (g .rcx) (r .rax)),
        .instr (.alu .add .w32 (r .rcx) (r .rdx)), .instr (.test .w32 (r .rax) (r .rdx)),
        .instr (.imul3 .w32 (g .rcx) (r .rcx) 3), .instr (.shift .sar .w64 (r .rax) (some 3)),
        .instr (.setcc .e (r .rax)), .instr (.cmov .ae .w64 (g .rax) (r .rbx))],
    rt "widths-2"
      #[.instr (.xchg .w32 (r .rcx) (g .rbx)), .instr (.cmpxchg .w32 (mD 0 .rax) (g .rbx)),
        .instr (.popcnt .w32 (g .rcx) (r .rdx)), .instr (.bsf .w64 (g .rdi) (r .rax)),
        .instr (.mov .w16 (r .r9) (r .r10)), .instr (.lea .w32 (g .rax) { base := .reg (.phys .rbp) })],
    rt "sections"
      #[.section .rodata, .section .initArray, .section .finiArray,
        .section .tdata, .section .tbss, .section .text],
    prP "sections-text"
      #[.section .rodata, .section .initArray] ".section .rodata\n.section .init_array,\"aw\"\n"
  ]

def group : Group := { name := "impl-w2-asmtext", cases := cases }
end Tests.Unit.Impl.W2_ASMTEXT
