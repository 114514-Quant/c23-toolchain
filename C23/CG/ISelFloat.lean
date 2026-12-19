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

/-- Compare two f32/f64 values and set `d` to 0/1. -/
def floatCmp (t : IR.Ty) (d : IR.VReg) (op : IR.CmpOp) (a b : IR.Val) : MBuilder Unit := do
  let u := ssePair ucomiss ucomisd t
  match op with
  | .folt | .fole => emitI (.sse u (← floatOpnd t b) (← floatOpnd t a))   -- swapped compare
  | _ => emitI (.sse u (← floatOpnd t a) (← floatOpnd t b))
  floatCmpResult d op

/-- Compare two f80 values (x87) and set `d` to 0/1. -/
def f80Cmp (d : IR.VReg) (op : IR.CmpOp) (a b : IR.Val) : MBuilder Unit := do
  match op with
  | .folt | .fole => f80Push a; f80Push b   -- swapped compare
  | _ => f80Push b; f80Push a
  emitI (.x87 (.fucomip 1))
  emitI (.x87 (.fstpSt 0))
  floatCmpResult d op

/-! ### Conversions -/

/-- Convert the unsigned 64-bit integer in `u` to a double in a fresh XMM (the value splits
    into the low 63 bits and the leading bit times 2^63). -/
def u64ToF64 (u : GPR) : MBuilder XReg := do
  let gM ← freshG
  emitI (.movabs gM 0x7FFFFFFFFFFFFFFF)
  let gL ← freshG
  emitI (.mov .w64 (.reg gL) (.reg u))
  emitI (.alu .and .w64 (.reg gL) (.reg gM))
  let gH ← freshG
  emitI (.mov .w64 (.reg gH) (.reg u))
  emitI (.shift .shr .w64 (.reg gH) (some 63))
  let xL ← freshX
  emitI (.cvt .cvtsi2sd .w64 (.xmm xL) (.reg gL))
  let xH ← freshX
  emitI (.cvt .cvtsi2sd .w64 (.xmm xH) (.reg gH))
  let c ← freshX
  let gC ← freshG
  emitI (.movabs gC 0x43E0000000000000)
  emitI (.sse .movqToX (.xmm c) (.reg gC))
  emitI (.sse .mulsd (.xmm xH) (.xmm c))
  emitI (.sse .addsd (.xmm xL) (.xmm xH))
  return xL

/-- Unsigned truncating conversion of the float value in `x` (f32 if `isF32`) to a 64-bit
    integer: values ≥ 2^63 are converted as `(x − 2^63) + 2^63`. -/
def floatToU64 (isF32 : Bool) (x : XReg) : MBuilder GPR := do
  let cvt : CvtOp := if isF32 then .cvttss2si else .cvttsd2si
  let gA ← freshG
  emitI (.cvt cvt .w64 (.reg gA) (.xmm x))
  let cX ← freshX
  let gC ← freshG
  emitI (.movabs gC (if isF32 then 0x5F000000 else 0x43E0000000000000))
  emitI (.sse .movqToX (.xmm cX) (.reg gC))
  let xT ← freshX
  emitI (.sse (if isF32 then .movaps else .movapd) (.xmm xT) (.xmm x))
  emitI (.sse (if isF32 then .subss else .subsd) (.xmm xT) (.xmm cX))
  let gB ← freshG
  emitI (.cvt cvt .w64 (.reg gB) (.xmm xT))
  let gH ← freshG
  emitI (.movabs gH 0x8000000000000000)
  emitI (.alu .add .w64 (.reg gB) (.reg gH))
  emitI (.sse (if isF32 then .ucomiss else .ucomisd) (.xmm x) (.xmm cX))
  emitI (.cmov .ae .w64 gA (.reg gB))
  return gA

/-- Signed truncating conversion of the float value `a` (type `ft`) to the integer type `t`. -/
def floatToIntS (d : IR.VReg) (t : IR.Ty) (ft : IR.Ty) (a : IR.Val) : MBuilder Unit := do
  let x ← xmmReg ft a
  let cvt : CvtOp := if ft == .f32 then .cvttss2si else .cvttsd2si
  if t == .i64 then
    emitI (.cvt cvt .w64 (.reg (gOf d)) (.xmm x))
  else if t == .i32 then
    let g ← freshG
    emitI (.cvt cvt .w32 (.reg g) (.xmm x))
    emitI (.mov .w32 (.reg (gOf d)) (.reg g))
  else
    let g ← freshG
    emitI (.cvt cvt .w32 (.reg g) (.xmm x))
    emitI (.movzx .w32 (Width.ofTy t) (gOf d) (.reg g))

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
  | .fptosi, .f80, t =>
    -- `fisttp` truncates toward zero
    let sc ← scratchSlot 8
    f80Push a
    emitI (.x87 (.fisttpMem 8 (slotMem sc 0)))
    let g ← loadIntG t (slotMem sc 0)
    emitI (.mov (Width.ofTy t) (.reg (gOf d)) (.reg g))
  | .fptoui, .f80, .i64 =>
    -- Exact for the full u64 range (f80 has a 64-bit mantissa), via the 2^63
    -- split like the f64 path: fisttp of v (wraps for v ≥ 2^63) and fisttp of
    -- v − 2^63 plus 2^63, selected by cmovae on the v vs 2^63 compare.
    let sc ← scratchSlot 8
    f80Push a
    f80Push (IR.Val.fimm 0x403E8000000000000000)   -- 2^63
    -- st(1) = st(1) − st(0): the x87 DE pop form at /5 (`.fsubrp` in this codebase)
    emitI (.x87 .fsubrp)
    emitI (.x87 (.fisttpMem 8 (slotMem sc 0)))
    let gB ← loadIntG .i64 (slotMem sc 0)
    let h ← freshG
    emitI (.mov .w64 (.reg h) (.imm 0x8000000000000000))
    emitI (.alu .add .w64 (.reg gB) (.reg h))      -- gB = v for v ≥ 2^63
    f80Push a
    emitI (.x87 (.fisttpMem 8 (slotMem sc 0)))
    let gA ← loadIntG .i64 (slotMem sc 0)          -- (i64)v, wraps for v ≥ 2^63
    f80Push (IR.Val.fimm 0x403E8000000000000000)
    f80Push a
    emitI (.x87 (.fucomip 1))                      -- flags for v ? 2^63
    emitI (.x87 (.fstpSt 0))
    emitI (.cmov .ae .w64 gA (.reg gB))
    emitI (.mov .w64 (.reg (gOf d)) (.reg gA))
  | .fptoui, .f80, t =>
    -- narrow widths: the value fits the signed i64 form, so fisttp 8 and narrow
    let sc ← scratchSlot 8
    f80Push a
    emitI (.x87 (.fisttpMem 8 (slotMem sc 0)))
    let g ← loadIntG t (slotMem sc 0)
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
    -- values < 2^32 convert exactly through the signed 64-bit form
    let cvt : CvtOp := if ft == .f32 then .cvttss2si else .cvttsd2si
    let g ← freshG
    emitI (.cvt cvt .w64 (.reg g) (.xmm x))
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
    let x ← u64ToF64 (← intReg a)
    emitI (.sse (ssePair .movss .movsd ft) (.xmm (xOf d)) (.xmm x))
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
