/-
  C23.Asm.EncodeInt — x86-64 machine-code encoder for the integer / control-flow subset of
  `X86.Instr` (everything except `sse`, `cvt`, `x87`): legacy prefixes (0x66 operand size),
  REX (W/R/X/B, forced REX for spl/bpl/sil/dil), ModRM/SIB/displacement (disp8/disp32, RIP-relative,
  absolute, rsp/r12 and rbp/r13 special cases), immediates (imm8 sign-extended forms preferred),
  and fixups for symbol references.

  OWNER: task W2-ENCINT. SEED STATUS: general ModRM/SIB machinery plus the common instruction forms
  used by the skeleton code generator. The task completes all forms/widths (8/16-bit, every AluOp,
  imm8 vs imm32 selection, `test` imm forms, `xchg`, ...), validates against the vectors in
  tests/unit/x86 (checked against GNU as) and proves the obligations `Obl.enc_*`.
-/
import C23.Asm.Types

namespace C23.Asm
open C23.X86

def fitsI8 (v : Int) : Bool := -128 ≤ v && v ≤ 127
def fitsI32 (v : Int) : Bool := -2147483648 ≤ v && v ≤ 2147483647

def leI (n : Nat) (v : Int) : List UInt8 := Obj.leBytesInt n v

def physReg : GPR → CResult Reg
  | .phys r => .ok r
  | .virt n => fail s!"encoder: virtual register v{n}"

/-- ModRM (+SIB, +disp) for a register-direct r/m operand. Returns (rexB, bytes). -/
def modrmReg (regField : Nat) (rm : Reg) : Nat × List UInt8 :=
  (rm.num / 8, [UInt8.ofNat (0xC0 + (regField % 8) * 8 + rm.num % 8)])

/-- Relocation kind for a RIP-relative symbolic operand, chosen by its `@mod` modifier. -/
def ripFixKind : SymMod → Obj.RelocType
  | .plt => .plt32
  | .gotpcrel => .rexGotpcrelx
  | .gottpoff => .gottpoff
  | _ => .pc32

/-- Relocation kind for an absolute (disp32) symbolic operand. -/
def absFixKind : SymMod → Obj.RelocType
  | .tpoff => .tpoff32
  | _ => .abs32s

/-- Encoded memory operand: REX.X, REX.B bits, ModRM+SIB+disp bytes, optional fixup at byte index
    (relative to the start of these bytes). `trailing` = number of immediate bytes that follow the
    displacement (needed for RIP-relative addends). -/
structure MemEnc where
  rexX : Nat
  rexB : Nat
  bytes : List UInt8
  fixup : Option (Nat × Obj.RelocType × String × Int)

def encMem (regField : Nat) (m : Mem) (trailing : Nat) : CResult MemEnc := do
  let r := regField % 8
  match m.base with
  | .rip =>
    let some s := m.sym | fail "encoder: RIP-relative operand without symbol"
    -- mod=00 rm=101: disp32 relative to next instruction
    return { rexX := 0, rexB := 0, bytes := [UInt8.ofNat (r * 8 + 5)] ++ leI 4 0,
             fixup := some (1, ripFixKind m.symMod, s, m.disp - 4 - trailing) }
  | .slot _ | .incomingArgs => fail "encoder: unresolved frame pseudo address"
  | .none =>
    -- absolute: mod=00 rm=100, SIB base=101 (none), index=100 (none) unless index given
    let (sib, rexX) ← match m.index with
      | none => pure (0x25, 0)
      | some (ig, sc) => do
        let ir ← physReg ig
        if ir == .rsp then fail "encoder: %rsp cannot be an index"
        let ss := match sc with | 1 => 0 | 2 => 1 | 4 => 2 | _ => 3
        pure (ss * 64 + (ir.num % 8) * 8 + 5, ir.num / 8)
    let fix := m.sym.map (fun s => (2, absFixKind m.symMod, s, m.disp))
    return { rexX := rexX, rexB := 0, bytes := [UInt8.ofNat (r * 8 + 4), UInt8.ofNat sib] ++ leI 4 (if m.sym.isSome then 0 else m.disp), fixup := fix }
  | .reg bg =>
    let b ← physReg bg
    let hasSym := m.sym.isSome
    -- choose mod
    let modv : Nat := if hasSym then 2 else if m.disp == 0 && b.num % 8 != 5 then 0 else if fitsI8 m.disp then 1 else 2
    if !hasSym && !fitsI32 m.disp then fail "encoder: displacement out of range"
    let dispBytes : List UInt8 := match modv with | 0 => [] | 1 => leI 1 m.disp | _ => leI 4 (if hasSym then 0 else m.disp)
    let needSib := m.index.isSome || b.num % 8 == 4
    if needSib then
      let (sib, rexX) ← match m.index with
        | none => pure (0x20 + b.num % 8, 0)    -- index=100 (none)
        | some (ig, sc) => do
          let ir ← physReg ig
          if ir == .rsp then fail "encoder: %rsp cannot be an index"
          let ss := match sc with | 1 => 0 | 2 => 1 | 4 => 2 | _ => 3
          pure (ss * 64 + (ir.num % 8) * 8 + b.num % 8, ir.num / 8)
      let fix := m.sym.map (fun s => (2, absFixKind m.symMod, s, m.disp))
      return { rexX := rexX, rexB := b.num / 8, bytes := [UInt8.ofNat (modv * 64 + r * 8 + 4), UInt8.ofNat sib] ++ dispBytes, fixup := fix }
    else
      let fix := m.sym.map (fun s => (1, absFixKind m.symMod, s, m.disp))
      return { rexX := 0, rexB := b.num / 8, bytes := [UInt8.ofNat (modv * 64 + r * 8 + b.num % 8)] ++ dispBytes, fixup := fix }

/-- Is `r` one of spl/bpl/sil/dil (needs a REX prefix to be addressed as a byte register)? -/
def needsRexForByte (r : Reg) : Bool := r.num ≥ 4 && r.num ≤ 7

/-- Assemble prefix bytes + REX + opcode + modrm part. `w` selects 0x66 / REX.W. -/
def assemble1 (w : Width) (opcode : List UInt8) (regField : Nat) (rm : Opnd) (trailing : Nat)
    (forceRex : Bool := false) (noRexW : Bool := false) : CResult (List UInt8 × Option (Nat × Obj.RelocType × String × Int)) := do
  let pfx : List UInt8 := if w == .w16 then [0x66] else []
  let rexW := if w == .w64 && !noRexW then 8 else 0
  let rexR := if regField ≥ 8 then 4 else 0
  match rm with
  | .reg g =>
    let r ← physReg g
    let (b, mb) := modrmReg regField r
    let rex := 0x40 + rexW + rexR + b
    let byteRex := w == .w8 && needsRexForByte r
    let rexBytes : List UInt8 := if rex != 0x40 || forceRex || byteRex then [UInt8.ofNat rex] else []
    return (pfx ++ rexBytes ++ opcode ++ mb, none)
  | .mem m =>
    -- segment-override prefix goes before 0x66 / REX
    let segB : List UInt8 := match m.seg with | some .fs => [0x64] | some .gs => [0x65] | none => []
    let pfx := segB ++ pfx
    let me ← encMem regField m trailing
    let rex := 0x40 + rexW + rexR + me.rexX * 2 + me.rexB
    let rexBytes : List UInt8 := if rex != 0x40 || forceRex then [UInt8.ofNat rex] else []
    let off := pfx.length + rexBytes.length + opcode.length
    return (pfx ++ rexBytes ++ opcode ++ me.bytes, me.fixup.map (fun (o, k, s, a) => (off + o, k, s, a)))
  | _ => fail "encoder: expected register or memory operand"

def mkEnc (bs : List UInt8) (fx : Option (Nat × Obj.RelocType × String × Int)) (extra : List Fixup := []) : Enc :=
  { bytes := bs.toArray, fixups := (fx.map (fun (o, k, s, a) => [{ offset := o, kind := k, sym := s, addend := a : Fixup }])).getD [] ++ extra }

def immBytes (w : Width) (v : Int) : List UInt8 :=
  match w with | .w8 => leI 1 v | .w16 => leI 2 v | _ => leI 4 v

def regFieldOf (g : GPR) : CResult Nat := do return (← physReg g).num

def aluNum : AluOp → Nat
  | .add => 0 | .or => 1 | .adc => 2 | .sbb => 3 | .and => 4 | .sub => 5 | .xor => 6 | .cmp => 7

def shiftNum : ShiftOp → Nat
  | .rol => 0 | .ror => 1 | .shl => 4 | .shr => 5 | .sar => 7

def unaryNum : UnaryOp → Nat
  | .not => 2 | .neg => 3 | .mul => 4 | .imul => 5 | .div => 6 | .idiv => 7 | .inc => 0 | .dec => 1

/-- `op` byte for an 8-bit vs wider form. -/
def wop (w : Width) (b8 b : UInt8) : List UInt8 := if w == .w8 then [b8] else [b]

/-- Insert a legacy prefix byte after any leading segment-override (0x64/0x65) and operand-size
    (0x66) prefixes, keeping REX last (x86 prefix order: seg, 0x66, 0xF0/0xF3, REX). -/
def insertPfx (b : UInt8) (bs : List UInt8) : List UInt8 :=
  let n := (bs.takeWhile (fun x => x == 0x64 || x == 0x65 || x == 0x66)).length
  bs.take n ++ [b] ++ bs.drop n

/-- Re-encode with an extra legacy prefix (0xF0 `lock`, 0xF3 `popcnt`), shifting fixup offsets. -/
def withPfx (b : UInt8) (e : Enc) : Enc :=
  let n := (e.bytes.toList.takeWhile (fun x => x == 0x64 || x == 0x65 || x == 0x66)).length
  { bytes := (e.bytes.toList.take n ++ [b] ++ e.bytes.toList.drop n).toArray,
    fixups := e.fixups.map (fun f => if n ≤ f.offset then { f with offset := f.offset + 1 } else f) }

/-- Direct branch with rel32 to a symbol: opcode bytes then rel32 fixup. -/
def rel32 (opcode : List UInt8) (kind : Obj.RelocType) (s : String) : Enc :=
  { bytes := (opcode ++ leI 4 0).toArray, fixups := [{ offset := opcode.length, kind := kind, sym := s, addend := -4 }] }

/-! ## High-byte instructions (`%ah`/`%ch`/`%dh`/`%bh`) -/

/-- ModRM byte for two register-direct operands of a high-byte instruction. -/
def hiModrm (reg rm : Nat) : UInt8 := UInt8.ofNat (0xC0 + reg % 8 * 8 + rm % 8)

/-- A register operand of a high-byte instruction must not require a REX prefix:
    `%r8`..`%r15` need REX.B/X, and the byte registers `%spl`/`%bpl`/`%sil`/`%dil`
    would collide with the high-byte register itself. -/
def hiCheckGpr (g : GPR) (isByte : Bool) : CResult Nat := do
  let r ← physReg g
  if r.num ≥ 8 then
    fail s!"encoder: cannot combine a high-byte register with %r{r.num} (REX prefix needed)"
  else if isByte && r.num ≥ 4 then
    fail "encoder: cannot use %spl/%bpl/%sil/%dil next to a high-byte register (REX prefix needed)"
  else return r.num

/-- The base/index registers of a memory operand of a high-byte instruction must not
    require a REX.B/X extension either. -/
def hiCheckMem (m : Mem) : CResult Unit := do
  match m.base with
  | .reg g =>
    let _ ← hiCheckGpr g false
    pure ()
  | _ => pure ()
  match m.index with
  | some (g, _) =>
    let _ ← hiCheckGpr g false
    pure ()
  | none => pure ()

def hiEnc (bs : List UInt8) : Enc :=
  { bytes := bs.toArray }

def hiMovx (sx : Bool) (dw : Width) (d : GPR) (s : HiReg) : CResult Enc := do
  if dw == .w64 then
    fail "encoder: 64-bit movx out of a high-byte register needs REX.W and is not supported"
  else
    let n ← hiCheckGpr d false
    let pre : List UInt8 := if dw == .w16 then [0x66] else []
    let opc : List UInt8 := [0x0F, if sx then 0xBE else 0xB6]
    pure (hiEnc (pre ++ opc ++ [hiModrm n s.num]))

def hiEncM (opcode : List UInt8) (reg : Nat) (m : Mem) : CResult Enc := do
  hiCheckMem m
  let e ← assemble1 .w8 opcode reg (.mem m) 0
  pure (mkEnc e.1 e.2)

def encHi8 (i : Hi8Instr) : CResult Enc := do
  match i with
  | .movImm d v => pure (hiEnc ([UInt8.ofNat (0xB0 + d.num)] ++ leI 1 v))
  | .movToHi d (.imm v) => pure (hiEnc ([UInt8.ofNat (0xB0 + d.num)] ++ leI 1 v))
  | .movToHi d (.reg r) =>
    let n ← hiCheckGpr r true
    pure (hiEnc [0x88, hiModrm n d.num])
  | .movToHi d (.mem m) => hiEncM [0x8A] d.num m
  | .movFromHi (.reg r) s =>
    let n ← hiCheckGpr r true
    pure (hiEnc [0x88, hiModrm s.num n])
  | .movFromHi (.mem m) s => hiEncM [0x88] s.num m
  | .movHiHi d s => pure (hiEnc [0x88, hiModrm s.num d.num])
  | .movzx dw d s => hiMovx false dw d s
  | .movsx dw d s => hiMovx true dw d s
  | .aluImm op d v => pure (hiEnc ([0x80, hiModrm (aluNum op) d.num] ++ leI 1 v))
  | .aluToHi op d (.imm v) => pure (hiEnc ([0x80, hiModrm (aluNum op) d.num] ++ leI 1 v))
  | .aluToHi op d (.reg r) =>
    let n ← hiCheckGpr r true
    pure (hiEnc [UInt8.ofNat (aluNum op * 8), hiModrm n d.num])
  | .aluToHi op d (.mem m) => hiEncM [UInt8.ofNat (0x02 + aluNum op * 8)] d.num m
  | .aluFromHi op (.reg r) s =>
    let n ← hiCheckGpr r true
    pure (hiEnc [UInt8.ofNat (aluNum op * 8), hiModrm s.num n])
  | .aluFromHi op (.mem m) s => hiEncM [UInt8.ofNat (aluNum op * 8)] s.num m
  | .aluHiHi op d s => pure (hiEnc [UInt8.ofNat (aluNum op * 8), hiModrm s.num d.num])
  | .unary op d =>
    let opc : UInt8 := match op with | .inc | .dec => 0xFE | _ => 0xF6
    pure (hiEnc [opc, hiModrm (unaryNum op) d.num])
  | .shift op d none => pure (hiEnc [0xD2, hiModrm (shiftNum op) d.num])
  | .shift op d (some 1) => pure (hiEnc [0xD0, hiModrm (shiftNum op) d.num])
  | .shift op d (some n) => pure (hiEnc ([0xC0, hiModrm (shiftNum op) d.num] ++ leI 1 (Int.ofNat n)))
  | .testImm d v => pure (hiEnc ([0xF6, hiModrm 0 d.num] ++ leI 1 v))
  | .testHi a b => pure (hiEnc [0x84, hiModrm a.num b.num])
  | .testOp h (.imm v) => pure (hiEnc ([0xF6, hiModrm 0 h.num] ++ leI 1 v))
  | .testOp h (.reg r) =>
    let n ← hiCheckGpr r true
    pure (hiEnc [0x84, hiModrm h.num n])
  | .testOp h (.mem m) => hiEncM [0x84] h.num m
  | .xchgHi h (.reg r) =>
    let n ← hiCheckGpr r true
    pure (hiEnc [0x86, hiModrm h.num n])
  | .xchgHi h (.mem m) => hiEncM [0x86] h.num m
  | .xchgHiHi a b => pure (hiEnc [0x86, hiModrm a.num b.num])
  | _ => fail "encoder: unsupported high-byte operand form"

def encodeInt (i : Instr) : CResult Enc := do
  match i with
  | .mov w (.reg d) (.imm v) =>
    let r ← physReg d
    if w == .w64 && !fitsI32 v then
      return mkEnc ([UInt8.ofNat (0x48 + r.num / 8), UInt8.ofNat (0xB8 + r.num % 8)] ++ leI 8 v) none
    if w == .w64 then
      let (bs, fx) ← assemble1 w [0xC7] 0 (.reg d) 0
      return mkEnc (bs ++ leI 4 v) fx
    -- short forms B0+r (8-bit) / B8+r (16-bit with 0x66, 32-bit)
    if w == .w32 then
      let rex : List UInt8 := if r.num ≥ 8 then [0x41] else []
      return mkEnc (rex ++ [UInt8.ofNat (0xB8 + r.num % 8)] ++ leI 4 v) none
    let rex : List UInt8 := if w == .w8 then (if r.num ≥ 4 then [UInt8.ofNat (0x40 + r.num / 8)] else [])
                            else if r.num ≥ 8 then [0x41] else []
    let opc : Nat := if w == .w8 then 0xB0 else 0xB8
    return mkEnc ((if w == .w16 then [0x66] else []) ++ rex ++ [UInt8.ofNat (opc + r.num % 8)] ++ immBytes w v) none
  | .mov w (.mem m) (.imm v) =>
    let n := (immBytes w v).length
    let (bs, fx) ← assemble1 w (wop w 0xC6 0xC7) 0 (.mem m) n
    return mkEnc (bs ++ immBytes w v) fx
  | .mov w dst (.reg s) =>
    let (bs, fx) ← assemble1 w (wop w 0x88 0x89) (← regFieldOf s) dst 0 (forceRex := w == .w8 && needsRexForByte (← physReg s))
    return mkEnc bs fx
  | .mov w (.reg d) (.mem m) =>
    if m.sym.isSome && m.symMod == .tpoff then
      -- `mov $sym@tpoff, %r`: C7 /0 imm32 (sign-extended to 64-bit)
      let r ← physReg d
      let rex : List UInt8 := if w == .w64 then [UInt8.ofNat (0x48 + r.num / 8)] else if r.num ≥ 8 then [0x41] else []
      let pfx : List UInt8 := if w == .w16 then [0x66] else []
      return mkEnc (pfx ++ rex ++ [0xC7, UInt8.ofNat (0xC0 + r.num % 8)] ++ leI 4 m.disp)
        (some (pfx.length + rex.length + 2, .tpoff32, m.sym.getD "", m.disp))
    else
      let (bs, fx) ← assemble1 w (wop w 0x8A 0x8B) (← physReg d).num (.mem m) 0
        (forceRex := w == .w8 && needsRexForByte (← physReg d))
      return mkEnc bs fx
  | .movabs d v =>
    let r ← physReg d
    return mkEnc ([UInt8.ofNat (0x48 + r.num / 8), UInt8.ofNat (0xB8 + r.num % 8)] ++ leI 8 v) none
  | .movzx dw sw d src =>
    let op : List UInt8 := if sw == .w8 then [0x0F, 0xB6] else [0x0F, 0xB7]
    let srcByteRex := match src with
      | .reg (.phys r) => sw == .w8 && needsRexForByte r
      | _ => false
    let (bs, fx) ← assemble1 dw op (← regFieldOf d) src 0 (forceRex := srcByteRex)
    return mkEnc bs fx
  | .movsx dw sw d src =>
    let srcByteRex := match src with
      | .reg (.phys r) => sw == .w8 && needsRexForByte r
      | _ => false
    if sw == .w32 then
      let (bs, fx) ← assemble1 .w64 [0x63] (← regFieldOf d) src 0
      return mkEnc bs fx
    let op : List UInt8 := if sw == .w8 then [0x0F, 0xBE] else [0x0F, 0xBF]
    let (bs, fx) ← assemble1 dw op (← regFieldOf d) src 0 (forceRex := srcByteRex)
    return mkEnc bs fx
  | .lea w d m =>
    let (bs, fx) ← assemble1 w [0x8D] (← regFieldOf d) (.mem m) 0
    return mkEnc bs fx
  | .alu op w (.reg d) (.imm v) =>
    let n := aluNum op
    let r ← physReg d
    if w == .w8 then
      -- accumulator short form: 04+8n (AL,imm8) — only valid when the register IS AL
      if r.num == 0 then
        return mkEnc ([UInt8.ofNat (n * 8 + 0x04)] ++ leI 1 v) none
      let (bs, fx) ← assemble1 w [0x80] n (.reg d) 1
      return mkEnc (bs ++ leI 1 v) fx
    if fitsI8 v then
      let (bs, fx) ← assemble1 w [0x83] n (.reg d) 1
      return mkEnc (bs ++ leI 1 v) fx
    -- accumulator short form: 05+8n (eAX,imm32) — only valid when the register IS eAX
    if r.num == 0 && (w != .w64 || fitsI32 v) then
      let pfx : List UInt8 := match w with | .w16 => [0x66] | .w64 => [0x48] | _ => []
      return mkEnc (pfx ++ [UInt8.ofNat (n * 8 + 0x05)] ++ immBytes w v) none
    let (bs, fx) ← assemble1 w [0x81] n (.reg d) 4
    return mkEnc (bs ++ immBytes w v) fx
  | .alu op w dst (.imm v) =>
    let n := aluNum op
    if w != .w8 && fitsI8 v then
      let (bs, fx) ← assemble1 w [0x83] n dst 1
      return mkEnc (bs ++ leI 1 v) fx
    let (bs, fx) ← assemble1 w (wop w 0x80 0x81) n dst (immBytes w v).length
    return mkEnc (bs ++ immBytes w v) fx
  | .alu op w dst (.reg s) =>
    let base := UInt8.ofNat (aluNum op * 8)
    let (bs, fx) ← assemble1 w (wop w base (base + 1)) (← regFieldOf s) dst 0
      (forceRex := w == .w8 && needsRexForByte (← physReg s))
    return mkEnc bs fx
  | .alu op w (.reg d) src =>
    let base := UInt8.ofNat (aluNum op * 8)
    let (bs, fx) ← assemble1 w (wop w (base + 2) (base + 3)) (← regFieldOf d) src 0
      (forceRex := w == .w8 && needsRexForByte (← physReg d))
    return mkEnc bs fx
  | .test w a (.reg s) =>
    let (bs, fx) ← assemble1 w (wop w 0x84 0x85) (← regFieldOf s) a 0
      (forceRex := w == .w8 && needsRexForByte (← physReg s))
    return mkEnc bs fx
  | .test w (.reg d) (.imm v) =>
    let r ← physReg d
    -- accumulator short form: A8 (AL,imm8) / A9 (eAX,imm32) — only valid when the register IS eAX
    if r.num == 0 then
      let pfx : List UInt8 := match w with | .w16 => [0x66] | .w64 => [0x48] | _ => []
      return mkEnc (pfx ++ [if w == .w8 then 0xA8 else 0xA9] ++ immBytes w v) none
    let (bs, fx) ← assemble1 w (wop w 0xF6 0xF7) 0 (.reg d) (immBytes w v).length
    return mkEnc (bs ++ immBytes w v) fx
  | .test w a (.imm v) =>
    let (bs, fx) ← assemble1 w (wop w 0xF6 0xF7) 0 a (immBytes w v).length
    return mkEnc (bs ++ immBytes w v) fx
  | .imul2 w d src =>
    let (bs, fx) ← assemble1 w [0x0F, 0xAF] (← regFieldOf d) src 0
    return mkEnc bs fx
  | .imul3 w d src v =>
    if fitsI8 v then
      let (bs, fx) ← assemble1 w [0x6B] (← regFieldOf d) src 1
      return mkEnc (bs ++ leI 1 v) fx
    let (bs, fx) ← assemble1 w [0x69] (← regFieldOf d) src (immBytes w v).length
    return mkEnc (bs ++ immBytes w v) fx
  | .unary op w dst =>
    let opc := match op with
      | .inc | .dec => wop w 0xFE 0xFF
      | _ => wop w 0xF6 0xF7
    let (bs, fx) ← assemble1 w opc (unaryNum op) dst 0
    return mkEnc bs fx
  | .shift op w dst none =>
    let (bs, fx) ← assemble1 w (wop w 0xD2 0xD3) (shiftNum op) dst 0
    return mkEnc bs fx
  | .shift op w dst (some n) =>
    if n == 1 then
      let (bs, fx) ← assemble1 w (wop w 0xD0 0xD1) (shiftNum op) dst 0
      return mkEnc bs fx
    let (bs, fx) ← assemble1 w (wop w 0xC0 0xC1) (shiftNum op) dst 1
    return mkEnc (bs ++ leI 1 n) fx
  | .setcc c dst =>
    let forceRex := match dst with | .reg (.phys r) => needsRexForByte r | _ => false
    let (bs, fx) ← assemble1 .w8 [0x0F, UInt8.ofNat (0x90 + c.num)] 0 dst 0 (forceRex := forceRex)
    return mkEnc bs fx
  | .cmov c w d src =>
    let (bs, fx) ← assemble1 w [0x0F, UInt8.ofNat (0x40 + c.num)] (← regFieldOf d) src 0
    return mkEnc bs fx
  | .cdq w =>
    match w with
    | .w16 => return mkEnc [0x66, 0x99] none
    | .w32 => return mkEnc [0x99] none
    | .w64 => return mkEnc [0x48, 0x99] none
    | .w8 => fail "encoder: cdq width"
  | .cltq => return mkEnc [0x48, 0x98] none
  | .push (.reg g) =>
    let r ← physReg g
    return mkEnc ((if r.num ≥ 8 then [0x41] else []) ++ [UInt8.ofNat (0x50 + r.num % 8)]) none
  | .push (.imm v) =>
    if fitsI8 v then return mkEnc ([0x6A] ++ leI 1 v) none
    return mkEnc ([0x68] ++ leI 4 v) none
  | .push src =>
    let (bs, fx) ← assemble1 .w32 [0xFF] 6 src 0
    return mkEnc bs fx
  | .pop (.reg g) =>
    let r ← physReg g
    return mkEnc ((if r.num ≥ 8 then [0x41] else []) ++ [UInt8.ofNat (0x58 + r.num % 8)]) none
  | .pop dst =>
    let (bs, fx) ← assemble1 .w32 [0x8F] 0 dst 0
    return mkEnc bs fx
  | .jmp (.sym s) => return rel32 [0xE9] .pc32 s
  | .jmp (.ind o) =>
    let (bs, fx) ← assemble1 .w32 [0xFF] 4 o 0
    return mkEnc bs fx
  | .jcc c s => return rel32 [0x0F, UInt8.ofNat (0x80 + c.num)] .pc32 s
  | .call (.sym s) => return rel32 [0xE8] .plt32 s
  | .call (.ind o) =>
    let (bs, fx) ← assemble1 .w32 [0xFF] 2 o 0
    return mkEnc bs fx
  | .ret => return mkEnc [0xC3] none
  | .leave => return mkEnc [0xC9] none
  | .syscall => return mkEnc [0x0F, 0x05] none
  | .nop => return mkEnc [0x90] none
  | .ud2 => return mkEnc [0x0F, 0x0B] none
  | .repMovsb => return mkEnc [0xF3, 0xA4] none
  | .repStosb => return mkEnc [0xF3, 0xAA] none
  | .lock i => return withPfx 0xF0 (← encodeInt i)
  | .mfence => return mkEnc [0x0F, 0xAE, 0xF0] none
  | .lfence => return mkEnc [0x0F, 0xAE, 0xE8] none
  | .sfence => return mkEnc [0x0F, 0xAE, 0xF8] none
  | .pause => return mkEnc [0xF3, 0x90] none
  | .cpuid => return mkEnc [0x0F, 0xA2] none
  | .rdtsc => return mkEnc [0x0F, 0x31] none
  | .hlt => return mkEnc [0xF4] none
  | .int3 => return mkEnc [0xCC] none
  | .bswap w r =>
    let g ← physReg r
    if w != .w64 && w != .w32 && w != .w16 then fail "encoder: bswap has no 8-bit form"
    let rex : List UInt8 := if w == .w64 then [UInt8.ofNat (0x48 + g.num / 8)] else if g.num ≥ 8 then [0x41] else []
    -- 16-bit bswap has no 0x66 form (assembles as the 32-bit swap)
    return mkEnc (rex ++ [0x0F, UInt8.ofNat (0xC8 + g.num % 8)]) none
  | .xchg w dst src =>
    let g ← physReg src
    let long : CResult Enc := do
      let (bs, fx) ← assemble1 w (wop w 0x86 0x87) g.num dst 0 (forceRex := w == .w8 && needsRexForByte g)
      return mkEnc bs fx
    let short (other : Reg) : Enc :=
      let rex : List UInt8 := match w with
        | .w64 => [UInt8.ofNat (0x48 + other.num / 8)]
        | .w32 => if other.num ≥ 8 then [0x41] else []
        | .w16 => if other.num ≥ 8 then [0x66, 0x41] else [0x66]
        | .w8 => []
      mkEnc (rex ++ [UInt8.ofNat (0x90 + other.num % 8)]) none
    match dst with
    | .reg (.phys d) =>
      if w == .w8 then long
      else if d.num == 0 then .ok (short g)
      else if g.num == 0 then .ok (short d)
      else long
    | _ => long
  | .xadd w dst src =>
    let g ← physReg src
    let (bs, fx) ← assemble1 w ([0x0F] ++ wop w 0xC0 0xC1) g.num dst 0 (forceRex := w == .w8 && needsRexForByte g)
    return mkEnc bs fx
  | .cmpxchg w dst src =>
    let g ← physReg src
    let (bs, fx) ← assemble1 w ([0x0F] ++ wop w 0xB0 0xB1) g.num dst 0 (forceRex := w == .w8 && needsRexForByte g)
    return mkEnc bs fx
  | .bsf w d src =>
    let (bs, fx) ← assemble1 w [0x0F, 0xBC] (← regFieldOf d) src 0
    return mkEnc bs fx
  | .bsr w d src =>
    let (bs, fx) ← assemble1 w [0x0F, 0xBD] (← regFieldOf d) src 0
    return mkEnc bs fx
  | .popcnt w d src =>
    let (bs, fx) ← assemble1 w [0x0F, 0xB8] (← regFieldOf d) src 0
    return mkEnc (insertPfx 0xF3 bs) fx
  | .hi8 h => encHi8 h
  | _ => fail s!"encoder: unsupported instruction form {repr i}"

end C23.Asm
