/-
  C23.Asm.Decode.Bytes — byte-stream helpers for the x86-64 decoder: little-endian reads,
  sign extension, legacy/REX prefix parsing and ModRM/SIB/displacement decoding.
  Written from the Intel SDM (independent of the encoder).

  OWNER: task W2-DECODE.
-/
import C23.Core.X86

namespace C23.Asm
open C23.X86

/-! ## Byte-stream reading (out-of-range reads yield 0, mirroring `Obj.readLE`) -/

/-- Byte at `off` (out of range reads as 0). -/
def dByte (bs : Array UInt8) (off : Nat) : UInt8 := bs.getD off 0

/-- Unsigned little-endian `n`-byte value at `off`. -/
def dLE (bs : Array UInt8) (off : Nat) (n : Nat) : Nat :=
  (List.range n).foldl (fun acc i => acc + (bs.getD (off + i) 0).toNat * 256 ^ i) 0

/-- Sign-extend the low `bits` bits of `v`. -/
def signExt (v : Nat) (bits : Nat) : Int :=
  let m := 2 ^ bits
  if v ≥ m / 2 then (v : Int) - m else (v : Int)

/-- Signed little-endian `n`-byte value at `off`. -/
def dSLE (bs : Array UInt8) (off : Nat) (n : Nat) : Int :=
  if n = 0 then 0 else signExt (dLE bs off n) (8 * n)

/-! ## Prefixes -/

/-- Parsed legacy + REX prefixes of one instruction. -/
structure DecPfx where
  rex : Option Nat := none   -- REX byte value 0x40..0x4F
  osize : Bool := false      -- 0x66
  rep : Option Nat := none   -- 0xF3 / 0xF2
  seg : Option SegReg := none -- 0x64 / 0x65 segment override
  lock : Bool := false       -- 0xF0
  deriving Repr, BEq, Inhabited

def DecPfx.rexW (pf : DecPfx) : Bool := pf.rex.any (fun r => (r / 8) % 2 == 1)
def DecPfx.rexR (pf : DecPfx) : Bool := pf.rex.any (fun r => (r / 4) % 2 == 1)
def DecPfx.rexX (pf : DecPfx) : Bool := pf.rex.any (fun r => (r / 2) % 2 == 1)
def DecPfx.rexB (pf : DecPfx) : Bool := pf.rex.any (fun r => r % 2 == 1)

/-- Parse legacy prefixes followed by an optional REX (which must be last). -/
def parsePfx (bs : Array UInt8) (off : Nat) : Nat × DecPfx :=
  go off {} 5
where
  go (p : Nat) (pf : DecPfx) (fuel : Nat) : Nat × DecPfx :=
    match fuel with
    | 0 => (p, pf)
    | fuel + 1 =>
      let b := (bs.getD p 0).toNat
      if b == 0x66 then go (p + 1) { pf with osize := true } fuel
      else if b == 0xF3 then go (p + 1) { pf with rep := some 0xF3 } fuel
      else if b == 0xF2 then go (p + 1) { pf with rep := some 0xF2 } fuel
      else if b == 0xF0 then go (p + 1) { pf with lock := true } fuel
      else if b == 0x64 then go (p + 1) { pf with seg := some .fs } fuel
      else if b == 0x65 then go (p + 1) { pf with seg := some .gs } fuel
      else if b == 0x67 || b == 0x26 || b == 0x2E || b == 0x36 || b == 0x3E then
        go (p + 1) pf fuel
      else if 0x40 ≤ b && b ≤ 0x4F then (p + 1, { pf with rex := some b })
      else (p, pf)

/-! ## ModRM / SIB / displacement -/

/-- A decoded r/m operand: register number (0..15) or memory. -/
inductive RM where
  | reg (n : Nat)
  | mem (m : Mem)

/-- Decode the ModRM byte (+ SIB + displacement) at `off`.
    Returns the extended `/reg` field, the r/m operand and the bytes consumed. -/
def decModRM (bs : Array UInt8) (off : Nat) (pfx : DecPfx) : Option (Nat × RM × Nat) :=
  let m := (dByte bs off).toNat
  let md := m / 64
  let regf := (m / 8) % 8 + (if pfx.rexR then 8 else 0)
  let rm := m % 8
  if md == 3 then
    some (regf, .reg (rm + (if pfx.rexB then 8 else 0)), 1)
  else
    let sib := (dByte bs (off + 1)).toNat
    let sibLen : Nat := if rm == 4 then 1 else 0
    -- base register number (0..7, before REX.B); `none` = no base register
    let baseNum : Option Nat :=
      if rm == 4 then
        if sib % 8 == 5 && md == 0 then none else some (sib % 8)
      else if rm == 5 && md == 0 then none   -- RIP-relative
      else some rm
    -- index register number and scale from the SIB byte
    let indexNum : Option (Nat × Nat) :=
      if rm == 4 then
        let idx := (sib / 8) % 8
        if idx == 4 then none else some (idx, 2 ^ (sib / 64))
      else none
    let dispLen : Nat :=
      if md == 1 then 1
      else if md == 2 then 4
      else if rm == 5 then 4                       -- mod=0 RIP-relative
      else if rm == 4 && sib % 8 == 5 then 4        -- mod=0 SIB base=5: absolute
      else 0
    let disp := dSLE bs (off + 1 + sibLen) dispLen
    let base : Base := match baseNum with
      | none => if rm == 5 then .rip else .none
      | some n => .reg (.phys (Reg.all.getD (n + (if pfx.rexB then 8 else 0)) .rax))
    let index : Option (GPR × Nat) :=
      indexNum.map (fun (n, s) => (.phys (Reg.all.getD (n + (if pfx.rexX then 8 else 0)) .rax), s))
    some (regf, .mem { base := base, index := index, disp := disp, seg := pfx.seg }, 1 + sibLen + dispLen)

end C23.Asm
