/-
  Tests.Unit.Impl.W2_ENCINT — implementer-owned unit tests of task W2-ENCINT (group "impl-w2-encint").
  Focused edge cases of the integer encoder short forms: B0/B8 mov-imm, 04/05 alu-accumulator,
  A8/A9 test-accumulator, D0/D1 shift-by-1, REX handling. All expected bytes validated with GNU as.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_ENCINT
open C23 C23.Test

def group : Group := { name := "impl-w2-encint", cases := cases }
where
  hex (bs : Array UInt8) : String :=
    " ".intercalate (bs.toList.map (fun b => let s := String.mk (Nat.toDigits 16 b.toNat); if s.length < 2 then "0" ++ s else s))
  enc (name : String) (i : X86.Instr) (bytes : String) : Case :=
    eqStr s!"enc: {name}" (fun _ => match Asm.encode i with
      | .ok e => hex e.bytes
      | .error d => "ERROR: " ++ d.msg) bytes
  r (x : X86.Reg) : X86.Opnd := .reg (.phys x)
  g (x : X86.Reg) : X86.GPR := .phys x
  mD (d : Int) (b : X86.Reg) : X86.Opnd := .mem { base := .reg (.phys b), disp := d }
  cases : List Case := [
    -- mov imm→reg short forms: B0+r (8-bit), B8+r (16-bit), REX.B for r9+
    enc "movb $1, %r8b" (.mov .w8 (r .r8) (.imm 1)) "41 b0 01",
    enc "movw $0x1234, %r11w" (.mov .w16 (r .r11) (.imm 0x1234)) "66 41 bb 34 12",
    enc "movb $0x7f, %dil" (.mov .w8 (r .rdi) (.imm 0x7f)) "40 b7 7f",
    -- mov w64 keeps the C7 /0 form for imm32, movabs (B8+r) for imm64
    enc "movq $-1, %rbx" (.mov .w64 (r .rbx) (.imm (-1))) "48 c7 c3 ff ff ff ff",
    enc "movabsq $0x123456789, %r8" (.movabs (g .r8) 0x123456789) "49 b8 89 67 45 23 01 00 00 00",
    -- alu accumulator short forms: 04+8n (AL,imm8) / 05+8n (eAX,imm32)
    enc "orb $0x7f, %al" (.alu .or .w8 (r .rax) (.imm 0x7f)) "0c 7f",
    enc "xorl $0x100, %eax" (.alu .xor .w32 (r .rax) (.imm 0x100)) "35 00 01 00 00",
    enc "subq $-200, %rax" (.alu .sub .w64 (r .rax) (.imm (-200))) "48 2d 38 ff ff ff",
    enc "andw $-129, %ax" (.alu .and .w16 (r .rax) (.imm (-129))) "66 25 7f ff",
    enc "addb $0x80, %al" (.alu .add .w8 (r .rax) (.imm 0x80)) "04 80",
    -- non-accumulator 8-bit alu keeps the 80 /n form
    enc "cmpb $1, %bl" (.alu .cmp .w8 (r .rbx) (.imm 0x1)) "80 fb 01",
    -- test accumulator: A8 (AL,imm8) / A9 (eAX,imm32); REX byte regs use F6 /0
    enc "testb $0xff, %al" (.test .w8 (r .rax) (.imm 0xff)) "a8 ff",
    enc "testq $0x1000, %rax" (.test .w64 (r .rax) (.imm 0x1000)) "48 a9 00 10 00 00",
    enc "testb $0xff, %spl" (.test .w8 (r .rsp) (.imm 0xff)) "40 f6 c4 ff",
    enc "testq $0x1000, %r9" (.test .w64 (r .r9) (.imm 0x1000)) "49 f7 c1 00 10 00 00",
    -- shifts: D0/D1 for count=1, C0/C1 otherwise, D3 for %cl
    enc "shlq $2, %rcx" (.shift .shl .w64 (r .rcx) (some 2)) "48 c1 e1 02",
    enc "shrb $1, %sil" (.shift .shr .w8 (r .rsi) (some 1)) "40 d0 ee",
    enc "rorw $1, %bx" (.shift .ror .w16 (r .rbx) (some 1)) "66 d1 cb",
    enc "sarl %cl, %r13d" (.shift .sar .w32 (r .r13) none) "41 d3 fd",
    enc "shlq $1, 8(%rsp)" (.shift .shl .w64 (mD 8 .rsp) (some 1)) "48 d1 64 24 08"
  ]

end Tests.Unit.Impl.W2_ENCINT
