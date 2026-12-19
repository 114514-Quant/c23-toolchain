/-
  Tests.Unit.Impl.W2_ENCSSE — implementer-owned unit tests of task W2-ENCSSE (group "impl-w2-encsse").
  Add focused tests for your own code here (test-driven). Every case must pass.

  Cases focus on forms the locked `x86` vectors do not cover: REX combinations of the
  int↔float conversions (W bit, high GPR/xmm registers), movq/movd GPR↔xmm directions,
  memory addressing (disp32, SIB with high index, RIP-relative fixups), x87 disp forms and
  the error paths (virtual registers, invalid sizes, wrong operand kinds).
  Expected bytes of the positive cases were checked against GNU as.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_ENCSSE
open C23 C23.Test

def group : Group := { name := "impl-w2-encsse", cases := cases }
where
  hex (bs : Array UInt8) : String :=
    " ".intercalate (bs.toList.map (fun b => let s := String.mk (Nat.toDigits 16 b.toNat); if s.length < 2 then "0" ++ s else s))
  enc (i : X86.Instr) : String :=
    match Asm.encode i with | .ok e => hex e.bytes | .error d => "ERROR: " ++ d.msg
  fixupsOf (i : X86.Instr) : List Asm.Fixup :=
    match Asm.encode i with | .ok e => e.fixups | .error _ => []
  isErr (i : X86.Instr) : Bool := match Asm.encode i with | .error _ => true | .ok _ => false
  r (x : X86.Reg) : X86.Opnd := .reg (.phys x)
  xr (n : Nat) : X86.Opnd := .xmm (.phys n)
  memB (b : X86.Reg) : X86.Mem := { base := .reg (.phys b) }
  memD (d : Int) (b : X86.Reg) : X86.Mem := { base := .reg (.phys b), disp := d }
  memRI (i : X86.Reg) (s : Nat) (b : X86.Reg) : X86.Mem := { base := .reg (.phys b), index := some (.phys i, s) }
  memDI (d : Int) (i : X86.Reg) (s : Nat) (b : X86.Reg) : X86.Mem := { base := .reg (.phys b), index := some (.phys i, s), disp := d }
  memRip (s : String) : X86.Mem := { base := .rip, sym := some s }
  mB (b : X86.Reg) : X86.Opnd := .mem (memB b)
  mD (d : Int) (b : X86.Reg) : X86.Opnd := .mem (memD d b)
  mRI (i : X86.Reg) (s : Nat) (b : X86.Reg) : X86.Opnd := .mem (memRI i s b)
  mDI (d : Int) (i : X86.Reg) (s : Nat) (b : X86.Reg) : X86.Opnd := .mem (memDI d i s b)
  mRip (s : String) : X86.Opnd := .mem (memRip s)
  cases : List Case := [
    -- ===== int↔float conversions: REX.W / high registers (GNU as checked) =====
    eqStr "cvt: cvtsi2ss reg source keeps F3" (fun _ => enc (.cvt .cvtsi2ss .w32 (xr 0) (r .rax))) "f3 0f 2a c0",
    eqStr "cvt: cvtsi2ss mem source keeps F3" (fun _ => enc (.cvt .cvtsi2ss .w32 (xr 1) (mB .rax))) "f3 0f 2a 08",
    eqStr "cvt: cvtsi2ssq high gpr source" (fun _ => enc (.cvt .cvtsi2ss .w64 (xr 0) (r .r9))) "f3 49 0f 2a c1",
    eqStr "cvt: cvtsi2ssq xmm5" (fun _ => enc (.cvt .cvtsi2ss .w64 (xr 5) (r .rax))) "f3 48 0f 2a e8",
    eqStr "cvt: cvttsd2siq gpr destination in reg field" (fun _ => enc (.cvt .cvttsd2si .w64 (r .r11) (xr 0))) "f2 4c 0f 2c d8",
    eqStr "cvt: cvttss2si memory source" (fun _ => enc (.cvt .cvttss2si .w32 (r .rax) (mB .rcx))) "f3 0f 2c 01",
    -- ===== movd/movq directions and high registers (GNU as checked) =====
    eqStr "sse: movq xmm←xmm" (fun _ => enc (.sse .movqToX (xr 1) (xr 0))) "f3 0f 7e c8",
    eqStr "sse: movd to high gpr" (fun _ => enc (.sse .movdFromX (r .r9) (xr 0))) "66 41 0f 7e c1",
    eqStr "sse: movq from high gpr" (fun _ => enc (.sse .movqToX (xr 0) (r .r15))) "66 49 0f 6e c7",
    -- ===== memory addressing (GNU as checked) =====
    eqStr "sse: movaps disp32" (fun _ => enc (.sse .movaps (xr 0) (mD 4096 .rax))) "0f 28 80 00 10 00 00",
    eqStr "sse: movaps sib with high index" (fun _ => enc (.sse .movaps (xr 0) (mRI .r9 8 .rax))) "42 0f 28 04 c8",
    eqStr "sse: movsd store sib disp8" (fun _ => enc (.sse .movsd (mDI 16 .rcx 4 .rbx) (xr 3))) "f2 0f 11 5c 8b 10",
    eqStr "sse: ucomisd high registers" (fun _ => enc (.sse .ucomisd (xr 9) (xr 8))) "66 45 0f 2e c8",
    -- ===== RIP-relative fixups =====
    eqStr "sse: movss rip-relative bytes" (fun _ => enc (.sse .movss (xr 0) (mRip "foo"))) "f3 0f 10 05 00 00 00 00",
    eq "sse: movss rip-relative fixup" (fun _ => fixupsOf (.sse .movss (xr 0) (mRip "foo")))
      [{ offset := 4, kind := .pc32, sym := "foo", addend := -4 }],
    eqStr "sse: movd rip-relative bytes" (fun _ => enc (.sse .movdToX (xr 0) (mRip "foo"))) "66 0f 6e 05 00 00 00 00",
    eq "sse: movd rip-relative fixup" (fun _ => fixupsOf (.sse .movdToX (xr 0) (mRip "foo")))
      [{ offset := 4, kind := .pc32, sym := "foo", addend := -4 }],
    -- ===== x87 (GNU as checked) =====
    eqStr "x87: fistpl disp8 rbp" (fun _ => enc (.x87 (.fistpMem 4 (memD 8 .rbp)))) "db 5d 08",
    eqStr "x87: fldl disp8" (fun _ => enc (.x87 (.fldMem 8 (memD 8 .rax)))) "dd 40 08",
    -- ===== error paths =====
    check "err: x87 stack index out of range" (fun _ => isErr (.x87 (.fldSt 9))),
    check "err: x87 invalid memory size" (fun _ => isErr (.x87 (.fldMem 6 (memB .rax)))),
    check "err: virtual xmm register" (fun _ => isErr (.sse .addss (.xmm (.virt 0)) (xr 0))),
    check "err: movd with xmm source" (fun _ => isErr (.sse .movdToX (xr 0) (xr 1))),
    check "err: conversion with 16-bit integer width" (fun _ => isErr (.cvt .cvtsi2ss .w16 (xr 0) (r .rax)))
  ]

end Tests.Unit.Impl.W2_ENCSSE
