/-
  Tests.Unit.Impl.W2_DECODE — implementer-owned unit tests of task W2-DECODE (group "impl-w2-decode").
  Focused decoder edge cases beyond the shared x86 vectors: ModRM addressing forms
  (SIB, absolute disp32, RIP-relative), group FF, accumulator forms, shift counts,
  x87 register forms, cvt, and encode→decode round trips.
-/
import C23
import C23.Test.Unit
import C23.Asm.Decode
import C23.Asm.Encode

namespace Tests.Unit.Impl.W2_DECODE
open C23 C23.Test

def group : Group := { name := "impl-w2-decode", cases := cases }
where
  parseHex (s : String) : Array UInt8 :=
    ((s.splitOn " ").filter (· != "")).toArray.map (fun h =>
      UInt8.ofNat (h.foldl (fun acc c => acc * 16 + (if c.isDigit then c.toNat - 48 else c.toLower.toNat - 87)) 0))
  /-- `dec name bytes i`: `bytes` must decode to exactly `i` and consume all bytes. -/
  dec (name : String) (bytes : String) (i : X86.Instr) : Case :=
    eqStr s!"dec: {name}" (fun _ => match Asm.decode (parseHex bytes) 0 with
      | some (j, n) => if n == (parseHex bytes).size then reprStr j else s!"length {n}"
      | none => "NONE") (reprStr i)
  /-- `len name bytes n`: `bytes` must decode consuming exactly `n` bytes. -/
  len (name : String) (bytes : String) (n : Nat) : Case :=
    check s!"len: {name}" (fun _ => match Asm.decode (parseHex bytes) 0 with
      | some (_, m) => m == n
      | none => false)
  /-- `rt name i`: encode `i`, decode it back, expect the same instruction. -/
  rt (name : String) (i : X86.Instr) : Case :=
    eqStr s!"rt: {name}" (fun _ => match Asm.encode i with
      | .ok e => match Asm.decode e.bytes 0 with
        | some (j, n) => if n == e.bytes.size then reprStr j else s!"length {n}"
        | none => "NONE"
      | .error d => "ERROR: " ++ d.msg) (reprStr i)
  r (x : X86.Reg) : X86.Opnd := .reg (.phys x)
  g (x : X86.Reg) : X86.GPR := .phys x
  xr (n : Nat) : X86.Opnd := .xmm (.phys n)
  mD (d : Int) (b : X86.Reg) : X86.Opnd := .mem { base := .reg (.phys b), disp := d }
  mRip (d : Int) : X86.Opnd := .mem { base := .rip, disp := d }
  mAbs (d : Int) : X86.Opnd := .mem { base := .none, disp := d }
  mB (b : X86.Reg) : X86.Opnd := .mem { base := .reg (.phys b) }
  memB (b : X86.Reg) : X86.Mem := { base := .reg (.phys b) }
  memRip (d : Int) : X86.Mem := { base := .rip, disp := d }
  cases := [
    -- ModRM addressing forms
    dec "movq (%rax), %rbx" "48 8b 18" (.mov .w64 (r .rbx) (mB .rax)),
    dec "movq 8(%rsp), %rax" "48 8b 44 24 08" (.mov .w64 (r .rax) (mD 8 .rsp)),
    dec "movq 16, %rax" "48 8b 04 25 10 00 00 00" (.mov .w64 (r .rax) (mAbs 16)),
    dec "movq 16(%rip), %rax" "48 8b 05 10 00 00 00" (.mov .w64 (r .rax) (mRip 16)),
    dec "leaq 1(%rip), %rdi" "48 8d 3d 01 00 00 00" (.lea .w64 (g .rdi) (memRip 1)),
    dec "movl 16, %eax" "8b 04 25 10 00 00 00" (.mov .w32 (r .rax) (mAbs 16)),
    -- mov r/m, imm (C6/C7) with SIB + disp8
    dec "movl $5, 4(%rsp)" "c7 44 24 04 05 00 00 00" (.mov .w32 (mD 4 .rsp) (.imm 5)),
    -- test acc, imm (A8/A9)
    dec "testb $255, %al" "a8 ff" (.test .w8 (r .rax) (.imm 255)),
    dec "testl $305419896, %eax" "a9 78 56 34 12" (.test .w32 (r .rax) (.imm 305419896)),
    -- shift counts: imm8 / by 1 / by %cl
    dec "shll $3, %eax" "c1 e0 03" (.shift .shl .w32 (r .rax) (some 3)),
    dec "shll $1, %eax" "d1 e0" (.shift .shl .w32 (r .rax) (some 1)),
    dec "shll %cl, %edx" "d3 e2" (.shift .shl .w32 (r .rdx) none),
    -- unary group F6/F7
    dec "divb %cl" "f6 f1" (.unary .div .w8 (r .rcx)),
    dec "notl %eax" "f7 d0" (.unary .not .w32 (r .rax)),
    -- group FF
    dec "incq %rax" "48 ff c0" (.unary .inc .w64 (r .rax)),
    dec "decq %r9" "49 ff c9" (.unary .dec .w64 (r .r9)),
    dec "call *%rax" "ff d0" (.call (.ind (r .rax))),
    dec "jmp *%rax" "ff e0" (.jmp (.ind (r .rax))),
    -- misc one-byte
    dec "ret" "c3" .ret,
    dec "leave" "c9" .leave,
    dec "nop" "90" .nop,
    dec "pushq %rax" "50" (.push (r .rax)),
    dec "popq %rsp" "5c" (.pop (r .rsp)),
    dec "cdql" "99" (.cdq .w32),
    dec "cltq" "48 98" .cltq,
    dec "movabsq" "48 b8 78 56 34 12 78 56 34 12" (.movabs (g .rax) 0x1234567812345678),
    -- two-operand 0F opcodes
    dec "sete %al" "0f 94 c0" (.setcc .e (r .rax)),
    dec "cmovne %eax, %ecx" "0f 45 c8" (.cmov .ne .w32 (g .rcx) (r .rax)),
    dec "movzbl %al, %eax" "0f b6 c0" (.movzx .w32 .w8 (g .rax) (r .rax)),
    dec "movsbl %al, %eax" "0f be c0" (.movsx .w32 .w8 (g .rax) (r .rax)),
    dec "movslq %eax, %rax" "48 63 c0" (.movsx .w64 .w32 (g .rax) (r .rax)),
    dec "imulq $5, %rcx, %rax" "48 6b c1 05" (.imul3 .w64 (g .rax) (r .rcx) 5),
    -- SSE / cvt / x87
    dec "movd %eax, %xmm0" "66 0f 6e c0" (.sse .movdToX (xr 0) (r .rax)),
    dec "movd %xmm0, %eax" "66 0f 7e c0" (.sse .movdFromX (r .rax) (xr 0)),
    dec "cvtsi2ssl %eax, %xmm0" "f3 0f 2a c0" (.cvt .cvtsi2ss .w32 (xr 0) (r .rax)),
    dec "cvttsd2siq %xmm0, %rax" "f2 48 0f 2c c0" (.cvt .cvttsd2si .w64 (r .rax) (xr 0)),
    dec "fld (%rax)" "d9 00" (.x87 (.fldMem 4 (memB .rax))),
    dec "fstp %st(4)" "dd dc" (.x87 (.fstpSt 4)),
    -- lengths of forms whose instruction text depends on a symbol
    len "jcc rel32" "0f 84 00 00 00 00" 6,
    len "movq (%rip), %rax" "48 8b 05 01 00 00 00" 7
  ]

end Tests.Unit.Impl.W2_DECODE
