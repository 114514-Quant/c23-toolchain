/-
  C23.Asm.EncodeSSE — encoder for `Instr.sse`, `Instr.cvt` and `Instr.x87` (SSE/SSE2 scalar
  instructions with mandatory prefixes F3/F2/66 + 0F opcodes + ModRM, REX placement after the
  mandatory prefix; x87 D8–DF opcodes with /digit and st(i) forms).

  OWNER: task W2-ENCSSE. STATUS: implemented — scalar SSE/SSE2 moves (load/store direction),
  arithmetic/compare/bitwise, movd/movq GPR↔xmm forms, int↔float conversions (REX.W by integer
  width), and the x87 memory (fld/fstp/fild/fistp/fisttp/fnstcw/fldcw) and stack forms.
  Validated against the locked vectors in Tests/Unit/X86.lean (GNU as checked).
-/
import C23.Asm.Types
import C23.Asm.EncodeInt

namespace C23.Asm
open C23.X86

def xmmNum : XReg → CResult Nat
  | .phys n => if n < 16 then .ok n else fail s!"encoder: xmm register index out of range xmm{n}"
  | .virt n => fail s!"encoder: virtual xmm register v{n}"

/-- Encode a two-operand scalar SSE instruction: mandatory prefix (if any) + REX + 0F + opcode +
    ModRM(+SIB+disp). `reg` is the register number in the reg field (xmm or GPR), `rm` the r/m
    operand (xmm, GPR or memory); `rexW` sets REX.W (64-bit GPR forms). No immediates here. -/
def sseEnc (pfx : Option UInt8) (opc : UInt8) (reg : Nat) (rm : Opnd) (rexW : Bool := false) :
    CResult Enc := do
  let pfxBytes : List UInt8 := match pfx with | some b => [b] | none => []
  let rexR := if reg ≥ 8 then 4 else 0
  let rexOf (b : Nat) : List UInt8 :=
    let rex := 0x40 + (if rexW then 8 else 0) + rexR + b
    if rex == 0x40 then [] else [UInt8.ofNat rex]
  match rm with
  | .xmm x =>
    let n ← xmmNum x
    return mkEnc (pfxBytes ++ rexOf (if n ≥ 8 then 1 else 0) ++
      [0x0F, opc, UInt8.ofNat (0xC0 + (reg % 8) * 8 + (n % 8))]) none
  | .reg g =>
    let r ← physReg g
    return mkEnc (pfxBytes ++ rexOf (if r.num ≥ 8 then 1 else 0) ++
      [0x0F, opc, UInt8.ofNat (0xC0 + (reg % 8) * 8 + (r.num % 8))]) none
  | .mem m =>
    let me ← encMem reg m 0
    let rexBytes := rexOf (2 * me.rexX + me.rexB)
    let off := pfxBytes.length + rexBytes.length + 2
    return mkEnc (pfxBytes ++ rexBytes ++ [0x0F, opc] ++ me.bytes)
      (me.fixup.map (fun (o, k, s, a) => (off + o, k, s, a)))
  | _ => fail "encoder: expected xmm, gpr or memory operand"

/-- movss/movsd/movaps/movapd: load form (xmm ← xmm/m) or store form (m ← xmm). -/
def sseMove (pfx : Option UInt8) (opLoad opStore : UInt8) (dst src : Opnd) : CResult Enc := do
  match dst, src with
  | .xmm d, .xmm _ => sseEnc pfx opLoad (← xmmNum d) src
  | .xmm d, .mem _ => sseEnc pfx opLoad (← xmmNum d) src
  | .mem _, .xmm x => sseEnc pfx opStore (← xmmNum x) dst
  | _, _ => fail "encoder: invalid movss/movsd/movaps/movapd operands"

/-- (mandatory prefix, opcode) of the scalar SSE/SSE2 operations with the destination xmm in the
    reg field and the source (xmm or memory) in the r/m field. -/
def sseBinOp : SseOp → Option (Option UInt8 × UInt8)
  | .addss => some (some 0xF3, 0x58)
  | .addsd => some (some 0xF2, 0x58)
  | .subss => some (some 0xF3, 0x5C)
  | .subsd => some (some 0xF2, 0x5C)
  | .mulss => some (some 0xF3, 0x59)
  | .mulsd => some (some 0xF2, 0x59)
  | .divss => some (some 0xF3, 0x5E)
  | .divsd => some (some 0xF2, 0x5E)
  | .sqrtss => some (some 0xF3, 0x51)
  | .sqrtsd => some (some 0xF2, 0x51)
  | .minss => some (some 0xF3, 0x5D)
  | .minsd => some (some 0xF2, 0x5D)
  | .maxss => some (some 0xF3, 0x5F)
  | .maxsd => some (some 0xF2, 0x5F)
  | .ucomiss => some (none, 0x2E)
  | .ucomisd => some (some 0x66, 0x2E)
  | .comiss => some (none, 0x2F)
  | .comisd => some (some 0x66, 0x2F)
  | .andps => some (none, 0x54)
  | .andpd => some (some 0x66, 0x54)
  | .andnps => some (none, 0x55)
  | .andnpd => some (some 0x66, 0x55)
  | .orps => some (none, 0x56)
  | .orpd => some (some 0x66, 0x56)
  | .xorps => some (none, 0x57)
  | .xorpd => some (some 0x66, 0x57)
  | .pxor => some (some 0x66, 0xEF)
  | .cvtss2sd => some (some 0xF3, 0x5A)
  | .cvtsd2ss => some (some 0xF2, 0x5A)
  | _ => none

/-- x87 memory-form instruction: pick (opcode, /digit) by operand size, then opcode + ModRM. -/
def x87MemF (bytes : Nat) (m : Mem) : List (Nat × UInt8 × Nat) → CResult Enc
  | [] => fail s!"encoder: invalid x87 memory operand size {bytes}"
  | (n, opc, d) :: rest =>
    if n == bytes then do
      let me ← encMem d m 0
      return mkEnc ([opc] ++ me.bytes) (me.fixup.map (fun (o, k, s, a) => (1 + o, k, s, a)))
    else x87MemF bytes m rest

/-- x87 register-form instruction: opcode + ModRM C0 + digit*8 + i (st(i) in the r/m field). -/
def x87Reg (opc : UInt8) (digit i : Nat) : CResult Enc :=
  if i < 8 then .ok (mkEnc [opc, UInt8.ofNat (0xC0 + digit * 8 + i)] none)
  else do fail s!"encoder: x87 stack index out of range st({i})"

def encodeSse (i : Instr) : CResult Enc := do
  match i with
  | .sse op dst src =>
    match op with
    | .movss => sseMove (some 0xF3) 0x10 0x11 dst src
    | .movsd => sseMove (some 0xF2) 0x10 0x11 dst src
    | .movaps => sseMove none 0x28 0x29 dst src
    | .movapd => sseMove (some 0x66) 0x28 0x29 dst src
    | .movdToX =>
      -- movd: 66 0F 6E /r, xmm ← r32/m32
      match dst, src with
      | .xmm d, .reg _ => sseEnc (some 0x66) 0x6E (← xmmNum d) src
      | .xmm d, .mem _ => sseEnc (some 0x66) 0x6E (← xmmNum d) src
      | _, _ => fail "encoder: movd expects xmm ← r32/m32"
    | .movqToX =>
      -- movq: xmm ← r64 is 66 REX.W 0F 6E; xmm ← m64/xmm is F3 0F 7E
      match dst, src with
      | .xmm d, .reg _ => sseEnc (some 0x66) 0x6E (← xmmNum d) src (rexW := true)
      | .xmm d, .mem _ => sseEnc (some 0xF3) 0x7E (← xmmNum d) src
      | .xmm d, .xmm _ => sseEnc (some 0xF3) 0x7E (← xmmNum d) src
      | _, _ => fail "encoder: movq expects xmm ← r64/m64/xmm"
    | .movdFromX =>
      -- movd: 66 0F 7E /r, r32/m32 ← xmm
      match dst, src with
      | .reg _, .xmm x => sseEnc (some 0x66) 0x7E (← xmmNum x) dst
      | .mem _, .xmm x => sseEnc (some 0x66) 0x7E (← xmmNum x) dst
      | _, _ => fail "encoder: movd expects r32/m32 ← xmm"
    | .movqFromX =>
      -- movq: r64 ← xmm is 66 REX.W 0F 7E; m64 ← xmm is 66 0F D6
      match dst, src with
      | .reg _, .xmm x => sseEnc (some 0x66) 0x7E (← xmmNum x) dst (rexW := true)
      | .mem _, .xmm x => sseEnc (some 0x66) 0xD6 (← xmmNum x) dst
      | _, _ => fail "encoder: movq expects r64/m64 ← xmm"
    | _ =>
      match dst, sseBinOp op with
      | .xmm d, some (p, o) =>
        match src with
        | .xmm _ => sseEnc p o (← xmmNum d) src
        | .mem _ => sseEnc p o (← xmmNum d) src
        | _ => fail s!"encoder: invalid source operand of {repr i}"
      | _, _ => fail s!"encoder: unsupported SSE form {repr i}"
  | .cvt op w dst src =>
    if w != .w32 && w != .w64 then fail s!"encoder: invalid conversion width {repr w}"
    let rw := w == .w64
    match op, dst, src with
    -- cvtsi2ss/cvtsi2sd: xmm ← r/m32 or r/m64 (REX.W marks the 64-bit integer form).
    -- (phase 2 / ELEC-500: the wrong locked vector that paired `.cvtsi2ss` + memory with F2 is fixed)
    | .cvtsi2ss, .xmm d, .mem _ => sseEnc (some 0xF3) 0x2A (← xmmNum d) src (rexW := rw)
    | .cvtsi2ss, .xmm d, .reg _ => sseEnc (some 0xF3) 0x2A (← xmmNum d) src (rexW := rw)
    | .cvtsi2sd, .xmm d, .reg _ => sseEnc (some 0xF2) 0x2A (← xmmNum d) src (rexW := rw)
    | .cvtsi2sd, .xmm d, .mem _ => sseEnc (some 0xF2) 0x2A (← xmmNum d) src (rexW := rw)
    -- cvttss2si/cvttsd2si: r32/r64 ← xmm/m (truncate); the integer destination is the reg
    -- field, the xmm/memory source the r/m field; the integer width gives REX.W.
    | .cvttss2si, .reg g, .xmm x => sseEnc (some 0xF3) 0x2C (← regFieldOf g) (.xmm x) (rexW := rw)
    | .cvttss2si, .reg g, .mem _ => sseEnc (some 0xF3) 0x2C (← regFieldOf g) src (rexW := rw)
    | .cvttsd2si, .reg g, .xmm x => sseEnc (some 0xF2) 0x2C (← regFieldOf g) (.xmm x) (rexW := rw)
    | .cvttsd2si, .reg g, .mem _ => sseEnc (some 0xF2) 0x2C (← regFieldOf g) src (rexW := rw)
    | _, _, _ => fail s!"encoder: unsupported conversion form {repr i}"
  | .x87 op =>
    match op with
    | .fldMem b m => x87MemF b m [(4, 0xD9, 0), (8, 0xDD, 0), (10, 0xDB, 5)]
    | .fstpMem b m => x87MemF b m [(4, 0xD9, 3), (8, 0xDD, 3), (10, 0xDB, 7)]
    | .fildMem b m => x87MemF b m [(2, 0xDF, 0), (4, 0xDB, 0), (8, 0xDF, 5)]
    | .fistpMem b m => x87MemF b m [(2, 0xDF, 3), (4, 0xDB, 3), (8, 0xDF, 7)]
    | .fisttpMem b m => x87MemF b m [(2, 0xDF, 1), (4, 0xDB, 1), (8, 0xDD, 1)]
    | .fnstcw m => x87MemF 2 m [(2, 0xD9, 7)]
    | .fldcw m => x87MemF 2 m [(2, 0xD9, 5)]
    | .fldSt i => x87Reg 0xD9 0 i
    | .fstpSt i => x87Reg 0xDD 3 i
    | .fxch i => x87Reg 0xD9 1 i
    | .fucomip i => x87Reg 0xDF 5 i
    | .faddp => x87Reg 0xDE 0 1
    | .fmulp => x87Reg 0xDE 1 1
    | .fsubp => x87Reg 0xDE 4 1
    | .fsubrp => x87Reg 0xDE 5 1
    | .fdivp => x87Reg 0xDE 6 1
    | .fdivrp => x87Reg 0xDE 7 1
    | .fchs => x87Reg 0xD9 4 0
    | .fabs => x87Reg 0xD9 4 1
    | .fldz => x87Reg 0xD9 5 6
    | .fld1 => x87Reg 0xD9 5 0
  | _ => fail s!"encoder: SSE/x87 encoder got {repr i}"

end C23.Asm
