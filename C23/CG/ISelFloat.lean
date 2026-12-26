/-
  C23.CG.ISelFloat — instruction selection for floating-point IR: f32/f64 arithmetic with SSE2
  scalar instructions, constants (via integer moves + `movq` into an XMM), loads/stores,
  comparisons with correct NaN behaviour (ucomis* + parity flag handling for `foeq`/`fune`),
  `fneg` (xor with sign mask), conversions int↔float incl. unsigned 64-bit (`uitofp`/`fptoui`
  sequences), f32↔f64; `f80` (long double) via x87 using 16-byte frame slots (`MState.f80Slots`).

  Register model:
  * f32/f64 values live in XMM (virtual) registers; f80 values live in 16-byte frame slots
    (one per f80 vreg, allocated lazily) and are moved through the x87 stack, which is kept
    empty between instructions (every f80 operation `fld`s its operands and `fstp`s its result).
  * f80 constants and the f80 unsigned-64 conversions go through the f64 bit pattern, matching
    the reference semantics of the interpreter, which approximates f80 by f64.

  Comparison with NaN (flags of `ucomis x, y` and of `fld y; fld x; fucomip` are identical):
  * `fogt` → `seta`, `foge` → `setae` (unordered sets CF, so NaN gives false);
  * `fole`/`folt` compare the swapped operands and use `setae`/`seta`;
  * `foeq` = `sete` AND `setnp`, `fune` = `setne` OR `setp` (parity handles NaN).
  `<`/`<=`/`>`/`>=` are *signalling* comparisons (IEC 60559 / C23 F.3): SSE uses `comis*`
  (raises FE_INVALID for any NaN operand) while `==`/`!=` stay quiet on `ucomis*`; the
  quiet x87 `fucomip` is followed by a parity-flag re-check that raises FE_INVALID
  through the SSE unit for the signalling operators.
-/
import C23.CG.Monad

namespace C23.CG
open C23.X86
open Width SseOp CvtOp X87Op

/-! ### f32/f64 values in XMM registers -/

/-- Scalar SSE instruction of `t` (f32 → the *ss form, f64 → the *sd form). -/
def ssePair (ss sd : SseOp) (t : IR.Ty) : SseOp := if t == .f32 then ss else sd

/-- Put a float value into a fresh XMM register (constants via an integer register). -/
def xmmReg (t : IR.Ty) (v : IR.Val) : MBuilder XReg := do
  match v with
  | .reg r => return xOf r
  | .fimm b =>
    let g ← freshG
    emitI (.movabs g (b : Int))
    let x ← freshX
    emitI (.sse .movqToX (.xmm x) (.reg g))
    return x
  | _ => cgFail "float operand of non-float value"

/-- XMM operand for an f32/f64 IR value (register or materialised constant). -/
def floatOpnd (t : IR.Ty) (v : IR.Val) : MBuilder Opnd := do
  match v with
  | .reg r => return .xmm (xOf r)
  | _ => return .xmm (← xmmReg t v)

/-- f32/f64 binary operation: `dst = a op b` (two-address SSE). -/
def floatBin (sop : SseOp) (t : IR.Ty) (d : IR.VReg) (a b : IR.Val) : MBuilder Unit := do
  -- Two-address SSE destroys its first operand: copy `a` into a fresh scratch register
  -- first (like the integer path) so the old value survives (e.g. postfix ++/--).
  let x ← xmmReg t a
  let dst ← freshX
  emitI (.sse (ssePair .movss .movsd t) (.xmm dst) (.xmm x))
  emitI (.sse sop (.xmm dst) (← floatOpnd t b))
  emitI (.sse (ssePair .movss .movsd t) (.xmm (xOf d)) (.xmm dst))

/-- f32/f64 negate: xor the sign bit (mask built in an integer register). -/
def floatNeg (t : IR.Ty) (d : IR.VReg) (a : IR.Val) : MBuilder Unit := do
  -- Two-address SSE destroys its first operand: copy `a` into a fresh scratch register
  -- first (like `floatBin`) so the operand's old value survives (it may still be live).
  let x ← freshX
  emitI (.sse (ssePair .movss .movsd t) (.xmm x) (← floatOpnd t a))
  let g ← freshG
  emitI (.movabs g (if t == .f32 then 0x80000000 else 0x8000000000000000))
  let m ← freshX
  emitI (.sse .movqToX (.xmm m) (.reg g))
  emitI (.sse (ssePair .xorps .xorpd t) (.xmm x) (.xmm m))
  emitI (.sse (ssePair .movss .movsd t) (.xmm (xOf d)) (.xmm x))

/-! ### f80 (long double) values in 16-byte frame slots -/

/-- Frame slot (16 bytes) holding the value of f80 vreg `r`, allocated on first use. -/
def f80Slot (r : IR.VReg) : MBuilder Nat := do
  let s ← get
  match s.f80Slots[r]? with
  | some n => return n
  | none =>
    let n ← newFrameSlot 16 16
    modify fun st => { st with f80Slots := st.f80Slots.insert r n }
    return n

/-- Scratch slot of `size` bytes (4/8/16) used to shuttle values between the x87 stack, the
    SSE unit and integer registers.  Keyed by `0x40000000 + size` in the slot map (vreg
    numbers never reach 2^30). -/
def scratchSlot (size : Nat) : MBuilder Nat := do
  let key := 0x40000000 + size
  let s ← get
  match s.f80Slots[key]? with
  | some n => return n
  | none =>
    let n ← newFrameSlot size size
    modify fun st => { st with f80Slots := st.f80Slots.insert key n }
    return n

/-- The 16-byte scratch slot (holds an f80 temporary). -/
def f80Scratch16 : MBuilder Nat := scratchSlot 16

/-- Store the f64 bit pattern `bits` into the 8-byte scratch slot and return its index. -/
def bitsToSlot8 (bits : Nat) : MBuilder Nat := do
  let g ← freshG
  emitI (.movabs g (bits : Int))
  let n ← scratchSlot 8
  emitI (.mov .w64 (.mem (slotMem n 0)) (.reg g))
  return n

/-- Push the f80 value of IR value `v` onto the x87 stack; f80 constants are materialised
    from their full 80-bit x87 pattern (64-bit mantissa + 16-bit sign/exponent) in a
    16-byte scratch slot and loaded with `fldt`. -/
def f80Push (v : IR.Val) : MBuilder Unit := do
  match v with
  | .reg r => emitI (.x87 (.fldMem 10 (slotMem (← f80Slot r) 0)))
  | _ => do
    let bits := match v with | .fimm b => b % 1208925819614629174706176 | _ => 0
    let n ← f80Scratch16
    let g ← freshG
    emitI (.movabs g ((bits % 18446744073709551616 : Nat) : Int))
    emitI (.mov .w64 (.mem (slotMem n 0)) (.reg g))
    -- high 16 bits: sign + 15-bit exponent (x87 extended format)
    emitI (.mov .w16 (.mem (slotMem n 8)) (.imm ((bits / 18446744073709551616 : Nat) : Int)))
    -- `fldt` loads the 10-byte x87 pattern exactly
    emitI (.x87 (.fldMem 10 (slotMem n 0)))

/-- Store st(0) into the slot of f80 vreg `r` (popping the x87 stack). -/
def f80Pop (r : IR.VReg) : MBuilder Unit := do
  emitI (.x87 (.fstpMem 10 (slotMem (← f80Slot r) 0)))

/-- f80 binary op `dst = a op b` (`fld a; fld b; op; fstp dst`). -/
def f80Bin (op : X87Op) (d : IR.VReg) (a b : IR.Val) : MBuilder Unit := do
  f80Push a
  f80Push b
  emitI (.x87 op)
  f80Pop d

/-- `dst = -a` (x87 `fchs`). -/
def f80Neg (d : IR.VReg) (a : IR.Val) : MBuilder Unit := do
  f80Push a
  emitI (.x87 .fchs)
  f80Pop d

/-- f80 copy: `fld src; fstp dst`. -/
def f80Copy (d : IR.VReg) (a : IR.Val) : MBuilder Unit := do
  f80Push a
  f80Pop d

/-! ### Float comparisons -/

/-- Write the comparison result (0/1) into vreg `d`, given EFLAGS from comparing `x` with `y`
    (ucomis/fucomip convention: unordered sets ZF=CF=PF=1).  Ordered `<`/`<=` are evaluated on
    the swapped comparison (the caller arranges the operand order), so unordered operands fall
    out false without a parity test; `foeq`/`fune` use the parity flag. -/
def floatCmpResult (d : IR.VReg) (op : IR.CmpOp) : MBuilder Unit := do
  let set1 (c : Cond) : MBuilder Unit := do
    let t ← freshG
    emitI (.setcc c (.reg t))
    emitI (.movzx w32 w8 (gOf d) (.reg t))
  let set2 (c1 c2 : Cond) (comb : AluOp) : MBuilder Unit := do
    let t1 ← freshG
    emitI (.setcc c1 (.reg t1))
    let g1 ← freshG
    emitI (.movzx w32 w8 g1 (.reg t1))
    let t2 ← freshG
    emitI (.setcc c2 (.reg t2))
    let g2 ← freshG
    emitI (.movzx w32 w8 g2 (.reg t2))
    emitI (.alu comb w32 (.reg g1) (.reg g2))
    emitI (.mov w32 (.reg (gOf d)) (.reg g1))
  match op with
  | .fogt => set1 .a
  | .foge => set1 .ae
  | .folt => set1 .a
  | .fole => set1 .ae
  | .foeq => set2 .e .np .and
  | .fune => set2 .ne .p .or
  | _ => cgFail "float comparison"

/-- Compare two f32/f64 values and set `d` to 0/1.  `<`, `<=`, `>`, `>=` are *signalling*
    comparisons (IEC 60559 / C23 F.3: they raise FE_INVALID for any NaN operand), so they
    use `comis*`; `==`, `!=` and the quiet `__builtin_isless` family use `ucomis*` (raising
    only for sNaN).  The flag semantics of the two forms are identical, so the result
    selection is shared. -/
def floatCmp (t : IR.Ty) (d : IR.VReg) (op : IR.CmpOp) (a b : IR.Val) : MBuilder Unit := do
  let sig := match op with | .folt | .fole | .fogt | .foge => true | _ => false
  let u := ssePair (if sig then comiss else ucomiss) (if sig then comisd else ucomisd) t
  match op with
  | .folt | .fole => emitI (.sse u (← floatOpnd t b) (← floatOpnd t a))   -- swapped compare
  | _ => emitI (.sse u (← floatOpnd t a) (← floatOpnd t b))
  floatCmpResult d op

/-- Fresh assembler label for a branch emitted inside a float operation sequence
    (unique per function via the virtual-GPR counter, like the ABI labels). -/
private def freshFltLabel (pfx : String) : MBuilder String := do
  let n := (← get).nextG
  modify fun s => { s with nextG := s.nextG + 1 }
  return s!".L{(← get).fn.name}.{pfx}{n}"

/-- Raise FE_INVALID through the SSE unit: `comisd` with a NaN operand signals the
    invalid-operation exception into MXCSR, the half of the floating-point environment
    that <fenv.h>'s `fetestexcept` observes (this libc's environment image does not
    include the x87 status word).  Used after a quiet x87 comparison to give the
    signalling semantics of `<`/`<=`/`>`/`>=` (IEC 60559 / C23 F.3). -/
private def raiseFenvInvalid : MBuilder Unit := do
  let n ← bitsToSlot8 0x7FF8000000000000   -- quiet NaN, binary64
  let r ← freshX
  emitI (.sse .movsd (.xmm r) (.mem (slotMem n 0)))
  emitI (.sse .comisd (.xmm r) (.mem (slotMem n 0)))

/-- Clear FE_INEXACT after an out-of-range conversion's value computation.  The
    gcc-compatible wrap-around value is produced by the same truncating conversion
    the in-range path uses, which records inexact for a fractional operand; per
    IEC 60559 / C23 F.4 an out-of-range conversion raises FE_INVALID *alone*
    (invalid and inexact never occur together), so the spurious flag is cleared
    through <fenv.h>'s `feclearexcept` — which clears the bit in both halves of
    the environment image (MXCSR and the x87 status word) — while the raised
    FE_INVALID survives: `feclearexcept(FE_INEXACT)` touches only the inexact
    bit. -/
private def clearFenvInexact : MBuilder Unit := do
  modify fun s => { s with hasCalls := true }
  emitI (.mov .w32 (.reg (.phys .rdi)) (.imm 0x20))   -- FE_INEXACT (<fenv.h>)
  emitI (.call (.sym "feclearexcept"))

/-- Compare two f80 values (x87) and set `d` to 0/1.  `fucomip` is a *quiet* compare,
    so for the signalling relational operators the parity flag (still valid after the
    `setcc`/`movzx` of the value selection) re-checks "unordered" and raises
    FE_INVALID via the SSE unit. -/
def f80Cmp (d : IR.VReg) (op : IR.CmpOp) (a b : IR.Val) : MBuilder Unit := do
  match op with
  | .folt | .fole => f80Push a; f80Push b   -- swapped compare
  | _ => f80Push b; f80Push a
  emitI (.x87 (.fucomip 1))
  emitI (.x87 (.fstpSt 0))
  floatCmpResult d op
  let sig := match op with | .folt | .fole | .fogt | .foge => true | _ => false
  if sig then
    let lok ← freshFltLabel "fo"
    emitI (.jcc .np lok)                    -- ordered operands: no exception
    raiseFenvInvalid                        -- unordered: FE_INVALID (MXCSR.IE)
    emitLabel lok

/-! ### Conversions -/

/-- Convert the unsigned 64-bit integer in `u` into the float register of `d`
    (`ft` is `.f32` or `.f64`), exactly.  Branch-free round-to-odd: `t = (u >> 1) | (u & 1)`
    rounds `u` to even with a single rounding of the significand, `hi = u >> 63` selects
    between converting `u` directly (hi = 0) and converting `t` then scaling by the exact
    power of two `1 + hi` (1.0 or 2.0). -/
def cvtU64ToF (d : IR.VReg) (ft : IR.Ty) (u : GPR) : MBuilder Unit := do
  let gT ← freshG
  emitI (.mov .w64 (.reg gT) (.reg u))
  emitI (.shift .shr .w64 (.reg gT) (some 1))
  let gO ← freshG
  emitI (.mov .w64 (.reg gO) (.imm 1))
  emitI (.alu .and .w64 (.reg gO) (.reg u))
  emitI (.alu .or .w64 (.reg gT) (.reg gO))
  let gH ← freshG
  emitI (.mov .w64 (.reg gH) (.reg u))
  emitI (.shift .shr .w64 (.reg gH) (some 63))
  emitI (.test .w64 (.reg gH) (.reg gH))
  emitI (.cmov .e .w64 gT (.reg u))
  let x ← freshX
  emitI (.cvt (if ft == .f32 then .cvtsi2ss else .cvtsi2sd) .w64 (.xmm x) (.reg gT))
  let gM ← freshG
  emitI (.mov .w64 (.reg gM) (.imm 1))
  emitI (.alu .add .w64 (.reg gM) (.reg gH))
  let xM ← freshX
  emitI (.cvt (if ft == .f32 then .cvtsi2ss else .cvtsi2sd) .w64 (.xmm xM) (.reg gM))
  emitI (.sse (ssePair .mulss .mulsd ft) (.xmm x) (.xmm xM))
  emitI (.sse (ssePair .movss .movsd ft) (.xmm (xOf d)) (.xmm x))
  return ()

/-- Unsigned truncating conversion of the float value in `x` (f32 if `isF32`) to a 64-bit
    integer: values ≥ 2^63 are converted as `(x − 2^63) + 2^63`.  Per C23 F.4 an
    out-of-range value (x ≤ −1, x ≥ 2^64, NaN) raises FE_INVALID through the SSE unit;
    the produced value keeps the gcc-compatible wrap-around of the plain `cvtt`. -/
def floatToU64 (isF32 : Bool) (x : XReg) : MBuilder GPR := do
  let cvt : CvtOp := if isF32 then .cvttss2si else .cvttsd2si
  let cX ← freshX
  let gC ← freshG
  let g ← freshG
  let l1 ← freshFltLabel "fu"
  let l2 ← freshFltLabel "fu"
  let l3 ← freshFltLabel "fu"
  let l4 ← freshFltLabel "fu"
  -- x ≥ 2^63 (ordered) falls through to the high half; x < 2^63 or NaN takes the low path
  emitI (.movabs gC (if isF32 then 0x5F000000 else 0x43E0000000000000))
  emitI (.sse .movqToX (.xmm cX) (.reg gC))
  emitI (.sse (if isF32 then .ucomiss else .ucomisd) (.xmm x) (.xmm cX))
  emitI (.jcc .b l1)
  -- high half: x < 2^64 (ordered) is in range; x ≥ 2^64 raises FE_INVALID
  emitI (.movabs gC (if isF32 then 0x5F800000 else 0x43F0000000000000))
  emitI (.sse .movqToX (.xmm cX) (.reg gC))
  emitI (.sse (if isF32 then .ucomiss else .ucomisd) (.xmm x) (.xmm cX))
  emitI (.jcc .b l2)
  emitI (.movabs gC (if isF32 then 0x5F000000 else 0x43E0000000000000))
  emitI (.sse .movqToX (.xmm cX) (.reg gC))
  let xT ← freshX
  emitI (.sse (if isF32 then .movaps else .movapd) (.xmm xT) (.xmm x))
  emitI (.sse (if isF32 then .subss else .subsd) (.xmm xT) (.xmm cX))
  emitI (.cvt cvt .w64 (.reg g) (.xmm xT))
  let gH ← freshG
  emitI (.movabs gH 0x8000000000000000)
  emitI (.alu .add .w64 (.reg g) (.reg gH))
  clearFenvInexact
  emitI (.jmp (.sym l3))
  emitLabel l2
  -- g = cvtt(x − 2^63) + 2^63; the subtraction is exact for in-range x (no PE)
  emitI (.movabs gC (if isF32 then 0x5F000000 else 0x43E0000000000000))
  emitI (.sse .movqToX (.xmm cX) (.reg gC))
  let xT ← freshX
  emitI (.sse (if isF32 then .movaps else .movapd) (.xmm xT) (.xmm x))
  emitI (.sse (if isF32 then .subss else .subsd) (.xmm xT) (.xmm cX))
  emitI (.cvt cvt .w64 (.reg g) (.xmm xT))
  let gH ← freshG
  emitI (.movabs gH 0x8000000000000000)
  emitI (.alu .add .w64 (.reg g) (.reg gH))
  emitI (.jmp (.sym l3))
  emitLabel l1
  -- low half: x ≤ −1 (or NaN) is out of range
  emitI (.movabs gC (if isF32 then 0xBF800000 else 0xBFF0000000000000))
  emitI (.sse .movqToX (.xmm cX) (.reg gC))
  emitI (.sse (if isF32 then .ucomiss else .ucomisd) (.xmm x) (.xmm cX))
  emitI (.jcc .a l4)
  raiseFenvInvalid
  emitI (.cvt cvt .w64 (.reg g) (.xmm x))
  clearFenvInexact
  emitI (.jmp (.sym l3))
  emitLabel l4
  emitI (.cvt cvt .w64 (.reg g) (.xmm x))
  emitLabel l3
  return g
/-- Signed truncating conversion of the float value `a` (type `ft`) to the integer type `t`. -/
def floatToIntS (d : IR.VReg) (t : IR.Ty) (ft : IR.Ty) (a : IR.Val) : MBuilder Unit := do
  let x ← xmmReg ft a
  let cvt : CvtOp := if ft == .f32 then .cvttss2si else .cvttsd2si
  if t == .i64 then
    -- C23 F.3: range-check FIRST (x >= 2^63 or x < -2^63; NaN is
    -- unordered and raises too) so only in-range operands reach the
    -- cvtt; the out-of-range path raises FE_INVALID alone (the
    -- cvtt's spurious FE_INEXACT is cleared).
    let cX ← freshX
    let gC ← freshG
    let lBad ← freshFltLabel "fs"
    let lOk ← freshFltLabel "fs"
    let lDone ← freshFltLabel "fs"
    emitI (.movabs gC (if ft == .f32 then 0x5F000000 else 0x43E0000000000000))
    emitI (.sse .movqToX (.xmm cX) (.reg gC))
    emitI (.sse (if ft == .f32 then .ucomiss else .ucomisd) (.xmm x) (.xmm cX))
    emitI (.jcc .ae lBad)
    emitI (.movabs gC (if ft == .f32 then 0xDF000000 else 0xC3E0000000000000))
    emitI (.sse .movqToX (.xmm cX) (.reg gC))
    emitI (.sse (if ft == .f32 then .ucomiss else .ucomisd) (.xmm x) (.xmm cX))
    emitI (.jcc .ae lOk)
    emitLabel lBad
    raiseFenvInvalid
    emitI (.cvt cvt .w64 (.reg (gOf d)) (.xmm x))
    clearFenvInexact
    emitI (.jmp (.sym lDone))
    emitLabel lOk
    emitI (.cvt cvt .w64 (.reg (gOf d)) (.xmm x))
    emitLabel lDone
  else
    -- narrow/i32: cvtt to 64-bit, then integer-check the result
    -- against the target's signed bounds (as unsigned bit patterns);
    -- out-of-range operands produce the i64 indefinite, which the
    -- check rejects, so FE_INVALID is raised alone (the
    -- cvtt's spurious FE_INEXACT is cleared).
    let g ← freshG
    emitI (.cvt cvt .w64 (.reg g) (.xmm x))
    let g2 ← freshG
    let lOk ← freshFltLabel "fs"
    let lDone ← freshFltLabel "fs"
    let boundHi : Int :=
      if Width.ofTy t == .w8 then 0x80
      else if Width.ofTy t == .w16 then 0x8000
      else 0x80000000
    let boundLo : Int :=
      if Width.ofTy t == .w8 then 0xFFFFFFFFFFFFFF80
      else if Width.ofTy t == .w16 then 0xFFFFFFFFFFFF8000
      else 0xFFFFFFFF80000000
    emitI (.movabs g2 boundHi)
    emitI (.alu .cmp .w64 (.reg g) (.reg g2))
    emitI (.jcc .b lOk)
    emitI (.movabs g2 boundLo)
    emitI (.alu .cmp .w64 (.reg g) (.reg g2))
    emitI (.jcc .ae lOk)
    raiseFenvInvalid
    emitI (.cvt cvt .w32 (.reg (gOf d)) (.xmm x))
    clearFenvInexact
    emitI (.jmp (.sym lDone))
    emitLabel lOk
    emitI (.mov (Width.ofTy t) (.reg (gOf d)) (.reg g))
    emitLabel lDone

/-- Store the f64 value in `xd` into the (16-byte) slot of f80 vreg `d`. -/
def f64ToSlot80 (xd : XReg) (d : IR.VReg) : MBuilder Unit := do
  let s8 ← scratchSlot 8
  emitI (.sse .movsd (.mem (slotMem s8 0)) (Opnd.xmm xd))
  let n ← f80Slot d
  emitI (.x87 (.fldMem 8 (slotMem s8 0)))
  emitI (.x87 (.fstpMem 10 (slotMem n 0)))


/-- Load an integer of IR type `t` from `m` into a fresh GPR (narrow widths zero-extended into
    32 bits; the caller writes only the low bits of the destination vreg). -/
def loadIntG (t : IR.Ty) (m : Mem) : MBuilder GPR := do
  let g ← freshG
  match Width.ofTy t with
  | .w8 => emitI (.movzx .w32 .w8 g (.mem m))
  | .w16 => emitI (.movzx .w32 .w16 g (.mem m))
  | w => emitI (.mov w (.reg g) (.mem m))
  return g

/-- Move the f80 value `a` into a fresh XMM as an f64 (through the 8-byte scratch slot). -/
def f80ToF64 (a : IR.Val) : MBuilder XReg := do
  let s8 ← scratchSlot 8
  f80Push a
  emitI (.x87 (.fstpMem 8 (slotMem s8 0)))
  let x ← freshX
  emitI (.sse .movsd (.xmm x) (.mem (slotMem s8 0)))
  return x

/-- f80 conversions (long double lives in memory; the x87 stack shuttles values). -/
def f80Conv (d : IR.VReg) (op : IR.ConvOp) (ft t : IR.Ty) (a : IR.Val) : MBuilder Unit := do
  match op, ft, t with
  | .fpext, .f32, .f80 =>
    let r ← xmmReg .f32 a
    let s4 ← scratchSlot 4
    emitI (.sse .movss (.mem (slotMem s4 0)) (.xmm r))
    emitI (.x87 (.fldMem 4 (slotMem s4 0)))
    f80Pop d
  | _, .f80, .f32 =>
    f80Push a
    let s4 ← scratchSlot 4
    emitI (.x87 (.fstpMem 4 (slotMem s4 0)))
    emitI (.sse .movss (.xmm (xOf d)) (.mem (slotMem s4 0)))
  | _, .f80, .f64 =>
    let x ← f80ToF64 a
    emitI (.sse .movsd (.xmm (xOf d)) (.xmm x))
  | .fpext, .f64, .f80 =>
    let r ← xmmReg .f64 a
    f64ToSlot80 r d
  | .fptosi, .f80, .i64 =>
    -- C23 F.3: range-check FIRST (x >= 2^63 or x < -2^63; NaN is
    -- unordered and raises too) so only in-range operands reach the
    -- fisttp; the out-of-range path raises FE_INVALID alone (the
    -- fisttp's spurious FE_INEXACT is cleared after the truncation).
    let sc ← scratchSlot 8
    let lHi ← freshFltLabel "fs"
    let lDone ← freshFltLabel "fs"
    f80Push (IR.Val.fimm 0x403E8000000000000000)
    f80Push a
    emitI (.x87 (.fucomip 1))
    emitI (.x87 (.fstpSt 0))
    emitI (.jcc .ae lHi)
    f80Push (IR.Val.fimm 0xC03E8000000000000000)
    f80Push a
    emitI (.x87 (.fucomip 1))
    emitI (.x87 (.fstpSt 0))
    emitI (.jcc .b lHi)
    f80Push a
    emitI (.x87 (.fisttpMem 8 (slotMem sc 0)))
    let g ← loadIntG .i64 (slotMem sc 0)
    emitI (.mov .w64 (.reg (gOf d)) (.reg g))
    emitI (.jmp (.sym lDone))
    emitLabel lHi
    raiseFenvInvalid
    f80Push a
    emitI (.x87 (.fisttpMem 8 (slotMem sc 0)))
    let g2 ← loadIntG .i64 (slotMem sc 0)
    emitI (.mov .w64 (.reg (gOf d)) (.reg g2))
    clearFenvInexact
    emitLabel lDone
  | .fptosi, .f80, t =>
    let sc ← scratchSlot 8
    let lOk ← freshFltLabel "fs"
    f80Push a
    emitI (.x87 (.fisttpMem 8 (slotMem sc 0)))
    let g ← loadIntG .i64 (slotMem sc 0)
    let g2 ← freshG
    let boundHi : Int :=
      if Width.ofTy t == .w8 then 0x80
      else if Width.ofTy t == .w16 then 0x8000
      else 0x80000000
    let boundLo : Int :=
      if Width.ofTy t == .w8 then 0xFFFFFFFFFFFFFF80
      else if Width.ofTy t == .w16 then 0xFFFFFFFFFFFF8000
      else 0xFFFFFFFF80000000
    emitI (.movabs g2 boundHi)
    emitI (.alu .cmp .w64 (.reg g) (.reg g2))
    emitI (.jcc .b lOk)
    emitI (.movabs g2 boundLo)
    emitI (.alu .cmp .w64 (.reg g) (.reg g2))
    emitI (.jcc .ae lOk)
    raiseFenvInvalid
    clearFenvInexact
    emitLabel lOk
    emitI (.mov (Width.ofTy t) (.reg (gOf d)) (.reg g))
  | .fptoui, .f80, .i64 =>
    -- Exact for the full u64 range (f80 has a 64-bit mantissa), via the 2^63
    -- split like the v vs 2^63 compare.  Per C23 F.4 the range check runs
    -- FIRST (x <= -1, x >= 2^64, NaN raise FE_INVALID); only then is the
    -- value computed on the selected path, so no out-of-range fisttp
    -- executes for in-range operands (no spurious x87 flags).  The fisttp
    -- wrap stays gcc-compatible: NaN takes the low path (i64 indefinite).
    let sc ← scratchSlot 8
    let lLow ← freshFltLabel "fu"
    let lHigh ← freshFltLabel "fu"
    let lCk2 ← freshFltLabel "fu"
    let lDone ← freshFltLabel "fu"
    f80Push (IR.Val.fimm 0xBFFF8000000000000000)
    f80Push a
    emitI (.x87 (.fucomip 1))
    emitI (.x87 (.fstpSt 0))
    emitI (.jcc .a lCk2)
    raiseFenvInvalid
    f80Push a
    emitI (.x87 (.fisttpMem 8 (slotMem sc 0)))
    let gLo ← loadIntG .i64 (slotMem sc 0)
    emitI (.mov .w64 (.reg (gOf d)) (.reg gLo))
    clearFenvInexact
    emitI (.jmp (.sym lDone))
    emitLabel lCk2
    f80Push (IR.Val.fimm 0x403E8000000000000000)
    f80Push a
    emitI (.x87 (.fucomip 1))
    emitI (.x87 (.fstpSt 0))
    emitI (.jcc .b lLow)
    f80Push (IR.Val.fimm 0x403F8000000000000000)
    f80Push a
    emitI (.x87 (.fucomip 1))
    emitI (.x87 (.fstpSt 0))
    emitI (.jcc .b lHigh)
    raiseFenvInvalid
    f80Push a
    f80Push (IR.Val.fimm 0x403E8000000000000000)
    emitI (.x87 .fsubrp)
    emitI (.x87 (.fisttpMem 8 (slotMem sc 0)))
    let gHi ← loadIntG .i64 (slotMem sc 0)
    let h2 ← freshG
    emitI (.mov .w64 (.reg h2) (.imm 0x8000000000000000))
    emitI (.alu .add .w64 (.reg gHi) (.reg h2))
    emitI (.mov .w64 (.reg (gOf d)) (.reg gHi))
    clearFenvInexact
    emitI (.jmp (.sym lDone))
    emitLabel lHigh
    f80Push a
    f80Push (IR.Val.fimm 0x403E8000000000000000)   -- 2^63
    emitI (.x87 .fsubrp)
    emitI (.x87 (.fisttpMem 8 (slotMem sc 0)))
    let gB ← loadIntG .i64 (slotMem sc 0)
    let h ← freshG
    emitI (.mov .w64 (.reg h) (.imm 0x8000000000000000))
    emitI (.alu .add .w64 (.reg gB) (.reg h))      -- gB = v for v ≥ 2^63
    emitI (.mov .w64 (.reg (gOf d)) (.reg gB))
    emitI (.jmp (.sym lDone))
    emitLabel lLow
    f80Push a
    emitI (.x87 (.fisttpMem 8 (slotMem sc 0)))
    let gA ← loadIntG .i64 (slotMem sc 0)          -- (i64)v, wraps for v ≥ 2^63
    emitI (.mov .w64 (.reg (gOf d)) (.reg gA))
    emitLabel lDone
  | .fptoui, .f80, t =>
    let sc ← scratchSlot 8
    let lOk ← freshFltLabel "fo"
    f80Push a
    emitI (.x87 (.fisttpMem 8 (slotMem sc 0)))
    let g ← loadIntG .i64 (slotMem sc 0)
    let g2 ← freshG
    let bound : Int :=
      if Width.ofTy t == .w8 then 256
      else if Width.ofTy t == .w16 then 65536
      else 0x100000000
    emitI (.movabs g2 bound)
    emitI (.alu .cmp .w64 (.reg g) (.reg g2))
    emitI (.jcc .b lOk)
    raiseFenvInvalid
    clearFenvInexact
    emitLabel lOk
    emitI (.mov (Width.ofTy t) (.reg (gOf d)) (.reg g))
  | .sitofp, t, .f80 =>
    let s8 ← scratchSlot 8
    let g ← intReg a
    let g2 ←
      if Width.ofTy t == .w64 then pure g
      else do
        let g2 ← freshG
        emitI (.movsx .w64 (Width.ofTy t) g2 (.reg g))
        pure g2
    emitI (.mov .w64 (.mem (slotMem s8 0)) (.reg g2))
    emitI (.x87 (.fildMem 8 (slotMem s8 0)))
    f80Pop d
  | .uitofp, .i64, .f80 =>
    -- Exact for the full u64 range: fild gives (i64)v = v − 2^64·hi; add hi·2^64 back
    -- (hi = v >> 63). Every step is exact.
    let s8 ← newFrameSlot 8 8
    let s2 ← newFrameSlot 8 8
    let g ← intReg a
    let h ← freshG
    emitI (.mov .w64 (.mem (slotMem s8 0)) (.reg g))
    emitI (.mov .w64 (.reg h) (.reg g))
    emitI (.shift .shr .w64 (.reg h) (some 63))
    emitI (.mov .w64 (.mem (slotMem s2 0)) (.reg h))
    emitI (.x87 (.fildMem 8 (slotMem s8 0)))
    emitI (.x87 (.fildMem 8 (slotMem s2 0)))
    f80Push (IR.Val.fimm 0x403F8000000000000000)
    emitI (.x87 .fmulp)
    emitI (.x87 .faddp)
    f80Pop d
  | .uitofp, t, .f80 =>
    let s8 ← scratchSlot 8
    let g ← intReg a
    let g2 ←
      match Width.ofTy t with
      | .w32 => do emitI (.mov .w32 (.reg g) (.reg g)); pure g
      | w => do emitI (.movzx .w64 w g (.reg g)); pure g
    emitI (.mov .w64 (.mem (slotMem s8 0)) (.reg g2))
    emitI (.x87 (.fildMem 8 (slotMem s8 0)))
    f80Pop d
  | _, _, _ => cgFail "unsupported f80 conversion"

/-- Unsigned truncating conversion of the f32/f64 value `a` to the integer type `t`. -/
def floatToIntU (d : IR.VReg) (t : IR.Ty) (ft : IR.Ty) (a : IR.Val) : MBuilder Unit := do
  let x ← xmmReg ft a
  if t == .i64 then
    let g ← floatToU64 (ft == .f32) x
    emitI (.mov .w64 (.reg (gOf d)) (.reg g))
  else
    -- C23 F.4: the truncated result is range-checked against 2^N
    -- (x <= -1, x >= 2^N, NaN produce the i64 indefinite, which the
    -- check rejects), so FE_INVALID is raised alone (the cvtt
    -- spurious FE_INEXACT is cleared).
    let cvt : CvtOp := if ft == .f32 then .cvttss2si else .cvttsd2si
    let g ← freshG
    emitI (.cvt cvt .w64 (.reg g) (.xmm x))
    let g2 ← freshG
    let lOk ← freshFltLabel "fu"
    let bound : Int :=
      if Width.ofTy t == .w8 then 256
      else if Width.ofTy t == .w16 then 65536
      else 0x100000000
    emitI (.movabs g2 bound)
    emitI (.alu .cmp .w64 (.reg g) (.reg g2))
    emitI (.jcc .b lOk)
    raiseFenvInvalid
    clearFenvInexact
    emitLabel lOk
    match Width.ofTy t with
    | .w8 => emitI (.movzx .w32 .w8 (gOf d) (.reg g))
    | .w16 => emitI (.movzx .w32 .w16 (gOf d) (.reg g))
    | _ => emitI (.mov .w32 (.reg (gOf d)) (.reg g))

/-- Signed int → f32/f64 (`sitofp`). -/
def intToFloatS (d : IR.VReg) (ft : IR.Ty) (t : IR.Ty) (a : IR.Val) : MBuilder Unit := do
  let cvt : CvtOp := if ft == .f32 then .cvtsi2ss else .cvtsi2sd
  match Width.ofTy t with
  | .w64 =>
    let g ← intReg a
    emitI (.cvt cvt .w64 (.xmm (xOf d)) (.reg g))
  | .w32 =>
    let g ← intReg a
    emitI (.cvt cvt .w32 (.xmm (xOf d)) (.reg g))
  | w =>
    let g ← intReg a
    let g2 ← freshG
    emitI (.movsx .w32 w g2 (.reg g))
    emitI (.cvt cvt .w32 (.xmm (xOf d)) (.reg g2))

/-- Unsigned int → f32/f64 (`uitofp`). -/
def intToFloatU (d : IR.VReg) (ft : IR.Ty) (t : IR.Ty) (a : IR.Val) : MBuilder Unit := do
  let cvt : CvtOp := if ft == .f32 then .cvtsi2ss else .cvtsi2sd
  match Width.ofTy t with
  | .w64 =>
    let g ← intReg a
    cvtU64ToF d ft g
  | .w32 =>
    let g ← intReg a
    emitI (.mov .w32 (.reg g) (.reg g))   -- movl zero-extends into 64 bits
    emitI (.cvt cvt .w64 (.xmm (xOf d)) (.reg g))
  | w =>
    let g ← intReg a
    let g2 ← freshG
    emitI (.movzx .w32 w g2 (.reg g))
    emitI (.cvt cvt .w32 (.xmm (xOf d)) (.reg g2))

/-- Conversions between f32 and f64 and between float and int (no f80 endpoint). -/
def floatConv (d : IR.VReg) (op : IR.ConvOp) (ft t : IR.Ty) (a : IR.Val) : MBuilder Unit := do
  match op, ft, t with
  | .fpext, .f32, .f64 =>
    let x ← xmmReg .f32 a
    emitI (.sse .cvtss2sd (.xmm (xOf d)) (.xmm x))
  | .fptrunc, .f64, .f32 =>
    let x ← xmmReg .f64 a
    emitI (.sse .cvtsd2ss (.xmm (xOf d)) (.xmm x))
  | .fptosi, _, _ => floatToIntS d t ft a
  | .fptoui, _, _ => floatToIntU d t ft a
  | .sitofp, _, _ => intToFloatS d t ft a
  | .uitofp, _, _ => intToFloatU d t ft a
  | _, _, _ => cgFail "unsupported float conversion"

/-- Instruction selection for float-typed IR instructions (dispatched from `CG.selectInst`). -/
def selectFloatInst (i : IR.Inst) : MBuilder Unit := do
  match i with
  | .bin d op t a b =>
    match op with
    | .fadd =>
      if t == .f80 then f80Bin .faddp d a b
      else floatBin (ssePair .addss .addsd t) t d a b
    | .fsub =>
      -- x87 DE pop forms are reversed vs. the D8/DC table: DE E8+i (this codebase's
      -- `.fsubrp`, encoded 0xDE /5) computes st(1) = st(1) - st(0), while DE E0+i
      -- (`.fsubp` here) computes st(1) = st(0) - st(1).
      if t == .f80 then f80Bin .fsubrp d a b
      else floatBin (ssePair .subss .subsd t) t d a b
    | .fmul =>
      if t == .f80 then f80Bin .fmulp d a b
      else floatBin (ssePair .mulss .mulsd t) t d a b
    | .fdiv =>
      -- x87 DE pop forms are reversed vs. the D8/DC table: DE F8+i (`.fdivrp` here)
      -- computes st(1) = st(1) / st(0), while DE F0+i (`.fdivp` here) computes
      -- st(1) = st(0) / st(1).
      if t == .f80 then f80Bin .fdivrp d a b
      else floatBin (ssePair .divss .divsd t) t d a b
    | _ => cgFail "integer binary op on float type"
  | .un d .fneg t a =>
    if t == .f80 then f80Neg d a else floatNeg t d a
  | .cmp d op t a b =>
    if t == .f80 then f80Cmp d op a b else floatCmp t d op a b
  | .copy d t a =>
    if t == .f80 then f80Copy d a
    else do
      let x ← xmmReg t a
      emitI (.sse (ssePair .movss .movsd t) (.xmm (xOf d)) (.xmm x))
  | .load d t addr =>
    let m ← addrMem addr
    if t == .f80 then
      emitI (.x87 (.fldMem 10 m))
      f80Pop d
    else
      emitI (.sse (ssePair .movss .movsd t) (.xmm (xOf d)) (.mem m))
  | .store t addr v =>
    let m ← addrMem addr
    if t == .f80 then
      f80Push v
      emitI (.x87 (.fstpMem 10 m))
    else
      emitI (.sse (ssePair .movss .movsd t) (.mem m) (← floatOpnd t v))
  | .conv d op ft t a =>
    if ft == .f80 || t == .f80 then f80Conv d op ft t a
    else floatConv d op ft t a
  | _ => cgFail "unsupported float instruction"

end C23.CG
