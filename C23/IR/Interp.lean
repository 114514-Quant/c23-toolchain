/-
  C23.IR.Interp — executable reference semantics of the IR (see the header of C23/Core/IR.lean).
  Byte-addressed memory with separate regions (globals, stack slots, allocas, heap via a `brk`/`mmap`
  emulation), integer ops via `BitVec`, binary32 via double arithmetic + rounding, a small system-call
  shim for calls to the libc syscall stubs `__syscall0` … `__syscall6` (write/read/exit/exit_group/
  brk/mmap/munmap), and a step budget. Used for differential testing (IR interpreter vs. native).

  OWNER: task W2-INTERP.

  Memory model: a sparse byte map (address → byte), so no region needs preallocation.
  Region layout (addresses are only meaningful relative to each other):
    globals at 0x00100000, argv scratch at 0x00180000, frames at 0x10000000 (128 KiB each,
    up to 2048 deep), `brk` heap at 0x40000000, `mmap` arena at 0x50000000,
    function addresses at 0x60000000.

  Frame layout: slots are laid out from the frame base (each aligned to its slot alignment),
  allocas bump upwards from the end of the slot area; the top of the frame holds the varargs
  register save area (offset 0x1FF00, 176 bytes) and the varargs overflow area starts at
  offset 0x1F000.

  Varargs follow the System V AMD64 scheme: `vaStart` writes a `__va_list_tag`
  {gp_offset, fp_offset, overflow_arg_area, reg_save_area}; `vaArg` consumes GP slots
  (8 bytes each, at most 6), FP slots (16 bytes each, at most 8) or the overflow area.
  Aggregates and `f80` are always passed in the overflow area; the interpreter is both the
  producer and the consumer of that convention, so it is self-consistent.

  `f80` is approximated as `f64` (per the task description): values carry f64 bit patterns,
  memory slots are 16 bytes wide with the pattern in the low 8 bytes.
-/
import C23.Core.IR
import C23.Spec.IRSem
import Std.Data.HashMap

namespace C23.IR

set_option maxHeartbeats 4000000

/-! ## Public results (exported signatures are fixed) -/

structure InterpResult where
  exitCode : Int
  stdout : String
  steps : Nat
  deriving Repr, Inhabited

/-- Evaluate a single integer binary op of type `ty` on two's-complement operands (reference
    semantics used by the optimizer proofs). `none` = undefined behaviour.
    Integer ops delegate to the LOCKED `Spec.evalIntBin`, so the two can never disagree;
    float types give `none` (float arithmetic is not an integer op). -/
def evalIntBin (op : BinOp) (ty : Ty) (a b : Int) : Option Int :=
  if ty.isFloat then none
  else (C23.Spec.evalIntBin op ty.bits (BitVec.ofInt ty.bits a) (BitVec.ofInt ty.bits b)).map (·.toInt)

/-! ## Runtime values -/

/-- A runtime value: raw bits plus the IR type that interprets them.  Integer values are
    two's-complement patterns below `2^ty.bits`; float values are IEEE bit patterns
    (`f80` approximated as `f64`). -/
structure RVal where
  ty : Ty
  bits : Nat

def two64 : Nat := 18446744073709551616

def i64ToNat (i : Int) : Nat := (i % two64).toNat

/-- Signed interpretation of a raw bit pattern of width `w`. -/
def bitsToInt (w : Nat) (b : Nat) : Int := (BitVec.ofNat w b).toInt

def RVal.ofIntTy (ty : Ty) (v : Int) : RVal := { ty := ty, bits := (BitVec.ofInt ty.bits v).toNat }

def RVal.asInt (v : RVal) : Int := bitsToInt v.ty.bits v.bits

/-! ## Float helpers (binary32 via double arithmetic + rounding) -/

def f64nan : Float := Float.ofBits 0x7FF8000000000000

/-- `2^e` as a Float (exact for `-1022 ≤ e ≤ 1023`). -/
def pow2f (e : Int) : Float :=
  Float.ofBits (UInt64.ofNat ((e + 1023).toNat * 2 ^ 52))

/-- Exact `Float` (double) value of an IEEE binary32 bit pattern. -/
def f32BitsToFloat (bits0 : Nat) : Float :=
  let bits := bits0 % 4294967296
  let s := bits / 2147483648
  let e := bits / 8388608 % 256
  let m := bits % 8388608
  let v :=
    if e == 255 then
      if m == 0 then 1.0 / 0.0 else f64nan
    else if e == 0 then
      Float.ofNat m * pow2f (-149)
    else
      Float.ofNat (8388608 + m) * pow2f ((e : Int) - 150)
  if s == 1 then -v else v

/-- Round a `Float` (double) to the nearest IEEE binary32, ties to even; result as a bit pattern.
    The double result of a binary32 +, -, *, / is exact or correctly rounded in the double format
    (≥ 2·24+2 significand bits), so rounding once more to binary32 never double-rounds. -/
def floatToF32Bits (x : Float) : Nat :=
  let b := x.toBits.toNat
  let s := b / 9223372036854775808
  let e64 := b / 4503599627370496 % 2048
  let m64 := b % 4503599627370496
  if e64 == 2047 then
    if m64 == 0 then s * 2147483648 + 2139095040          -- inf
    else s * 2147483648 + 2147487744                      -- nan
  else if e64 == 0 && m64 == 0 then s * 2147483648        -- zero
  else
    let e : Int := (e64 : Int) - 1023
    let full : Nat := if e64 == 0 then m64 else 4503599627370496 + m64
    if e + 127 >= 1 then
      let e32 := (e + 127).toNat
      if e32 >= 255 then s * 2147483648 + 2139095040      -- overflow → inf
      else
        let q := full / 536870912
        let r := full % 536870912
        let m := if r > 268435456 || (r == 268435456 && q % 2 == 1) then q + 1 else q
        if m == 16777216 then                              -- carry into the exponent
          if e32 + 1 >= 255 then s * 2147483648 + 2139095040
          else s * 2147483648 + (e32 + 1) * 8388608
        else s * 2147483648 + e32 * 8388608 + (m - 8388608)
    else
      let shift := (- e - 97).toNat
      let q := full / 2 ^ shift
      let r := full % 2 ^ shift
      let m := if r > 2 ^ (shift - 1) || (r == 2 ^ (shift - 1) && q % 2 == 1) then q + 1 else q
      if m >= 8388608 then s * 2147483648 + 8388608        -- rounded up to the smallest normal
      else s * 2147483648 + m

/-- The `Float` value carried by an IEEE bit pattern of type `ty`. -/
def floatOfBitsTy (ty : Ty) (b : Nat) : Float :=
  match ty with
  | .f32 => f32BitsToFloat b
  | _ => Float.ofBits (UInt64.ofNat b)

def RVal.ofFloat (ty : Ty) (x : Float) : RVal :=
  match ty with
  | .f32 => { ty := ty, bits := floatToF32Bits x }
  | _ => { ty := ty, bits := x.toBits.toNat }

/-- Truncate toward zero. -/
def floatTrunc (x : Float) : Float := if x < 0.0 then Float.ceil x else Float.floor x

/-- `fptosi` of width `w`: truncate toward zero; `none` on NaN/Inf/out of range. -/
def floatToInt (x : Float) (w : Nat) : Option Int :=
  if x.isNaN || x.isInf then none
  else if x < -(pow2f ((w : Int) - 1)) || x >= pow2f ((w : Int) - 1) then none
  else
    let t := floatTrunc x
    if t < 0.0 then some (-(Int.ofNat (-t).toUInt64.toNat))
    else some (Int.ofNat t.toUInt64.toNat)

/-- `fptoui` of width `w`. -/
def floatToUint (x : Float) (w : Nat) : Option Int :=
  if x.isNaN || x.isInf then none
  else if x < 0.0 || x >= pow2f w then none
  else some (Int.ofNat (floatTrunc x).toUInt64.toNat)

/-! ## Machine state -/

structure Machine where
  mem : Std.HashMap Nat UInt8
  out : String
  stdin : String
  inPos : Nat
  brk : Nat
  mmapTop : Nat
  steps : Nat
  fuel : Nat
  halt : Option Int
  gmap : Std.HashMap String Nat
  fmap : Std.HashMap String Nat
  symMap : Std.HashMap String Nat

/-- Region layout (see the file header). -/
def globalBase : Nat := 0x00100000
def auxBase : Nat := 0x00180000
def stackBase : Nat := 0x10000000
def frameSize : Nat := 0x00020000
def vaOverflowOff : Nat := 0x0001F000
def vaSaveOff : Nat := 0x0001FF00
def maxFrames : Nat := 2048
def heapBase : Nat := 0x40000000
def mmapBase : Nat := 0x50000000
def fnAddrBase : Nat := 0x60000000

def alignUp (a : Nat) (al : Nat) : Nat :=
  if al ≤ 1 then a else (a + al - 1) / al * al

def memGet (mach : Machine) (a : Nat) : UInt8 := mach.mem.getD a 0

/-- Read `n` little-endian bytes at `a`. -/
def memReadN (mach : Machine) (a : Nat) : Nat → Nat
  | 0 => 0
  | n+1 => memReadN mach a n + (mach.mem.getD (a + n) 0).toNat * 2 ^ (8 * n)

/-- Write the low `n` bytes of `v` little-endian at `a`. -/
def memWriteN (mach : Machine) (a : Nat) (n : Nat) (v : Nat) : Machine := Id.run do
  let mut m := mach
  for i in [0:n] do
    m := { m with mem := m.mem.insert (a + i) (UInt8.ofNat (v / 2 ^ (8 * i) % 256)) }
  return m

def memSet (mach : Machine) (a : Nat) (b : UInt8) : Machine :=
  { mach with mem := mach.mem.insert a b }

/-- Copy `n` bytes (regions do not overlap, per the IR contract). -/
def copyBytes (mach : Machine) (src dst : Nat) (n : Nat) : Machine := Id.run do
  let mut m := mach
  for i in [0:n] do
    m := { m with mem := m.mem.insert (dst + i) (m.mem.getD (src + i) 0) }
  return m

def zeroBytes (mach : Machine) (dst : Nat) (n : Nat) : Machine := Id.run do
  let mut m := mach
  for i in [0:n] do
    m := { m with mem := m.mem.insert (dst + i) 0 }
  return m

/-- Read `n` bytes as a String (one char per byte). -/
def memReadStr (mach : Machine) (a : Nat) (n : Nat) : String := Id.run do
  let mut s := ""
  for i in [0:n] do
    s := s.push (Char.ofNat (mach.mem.getD (a + i) 0).toNat)
  return s

/-! ## Frames and operand evaluation -/

structure Frame where
  regs : Array (Option RVal)
  slotAddr : Array Nat
  frameBase : Nat
  allocaTop : Nat
  vaSave : Nat
  vaOverflow : Nat

def regSetE (fr : Frame) (r : Nat) (v : RVal) : Except String Frame :=
  if h : r < fr.regs.size then return { fr with regs := fr.regs.set r (some v) h }
  else throw s!"interp: vreg {r} out of range ({fr.regs.size} vregs)"

/-- Raw bits of an operand.  Immediates are taken modulo 2^64; the using instruction masks
    to its own width. -/
def evalBits (mach : Machine) (fr : Frame) (v : Val) : Except String Nat :=
  match v with
  | .reg r =>
      match fr.regs.get? r with
      | some (some rv) => return rv.bits
      | _ => throw s!"interp: read of undefined vreg {r}"
  | .imm i => return (i % two64).toNat
  | .fimm b => return b % two64
  | .global sym addend =>
      match mach.symMap.get? sym with
      | some a => return i64ToNat (Int.ofNat a + addend)
      | none => throw s!"interp: undefined symbol '{sym}'"
  | .slot s addend =>
      match fr.slotAddr.get? s with
      | some a => return i64ToNat (Int.ofNat a + addend)
      | none => throw s!"interp: undefined slot {s}"

def evalInt (mach : Machine) (fr : Frame) (ty : Ty) (v : Val) : Except String Int :=
  return bitsToInt ty.bits (← evalBits mach fr v)

def evalUint (mach : Machine) (fr : Frame) (ty : Ty) (v : Val) : Except String Nat :=
  return (← evalBits mach fr v) % 2 ^ ty.bits

def evalFloat (mach : Machine) (fr : Frame) (ty : Ty) (v : Val) : Except String Float :=
  return floatOfBitsTy ty (← evalBits mach fr v)

/-- A call argument after evaluation in the caller's frame. -/
inductive CallArg where
  | sval (ty : Ty) (bits : Nat)
  | aval (addr : Nat) (info : AggInfo)

/-! ## System-call shim -/

def isSyscallStub (s : String) : Bool :=
  s == "__syscall0" || s == "__syscall1" || s == "__syscall2" || s == "__syscall3"
  || s == "__syscall4" || s == "__syscall5" || s == "__syscall6"

/-- The `i`-th syscall argument (index 0 is the syscall number). -/
def syscallArg (vals : List Int) (i : Nat) : Int :=
  match vals.drop i with
  | h :: _ => h
  | [] => 0

/-- Emulate a call to a libc syscall stub.  `vals` are the i64 arguments (syscall number first).
    write(1,…) appends to stdout; write(2,…) is counted but not recorded; read(0,…) consumes the
    interpreter's stdin; exit/exit_group halt the machine; brk/mmap manage the heap regions;
    anything else gives -ENOSYS. -/
def doSyscall (mach : Machine) (vals : List Int) : Except String (Machine × Int) := do
  let n := syscallArg vals 0
  match n with
  | 0 => -- read(fd, buf, count)
      let fd := syscallArg vals 1
      if fd != 0 then return (mach, -9)  -- EBADF
      let cnt := syscallArg vals 3
      let avail := mach.stdin.length - mach.inPos
      let take := if cnt < 0 then 0 else if cnt > avail then Int.ofNat avail else cnt
      let takeN := take.toNat
      let mut m := mach
      let mut a := i64ToNat (syscallArg vals 2)
      for c in (mach.stdin.data.drop mach.inPos |>.take takeN) do
        m := memSet m a (UInt8.ofNat (c.toNat % 256))
        a := a + 1
      return ({ m with inPos := mach.inPos + takeN }, take)
  | 1 => -- write(fd, buf, count)
      let fd := syscallArg vals 1
      let cnt := syscallArg vals 3
      if cnt < 0 then return (mach, -22)
      let cntN := cnt.toNat
      if fd == 1 then
        let s := memReadStr mach (i64ToNat (syscallArg vals 2)) cntN
        return ({ mach with out := mach.out ++ s }, cnt)
      else if fd == 2 then return (mach, cnt)
      else return (mach, -9)
  | 9 => -- mmap(addr, len, prot, flags, fd, off): anonymous, zero-filled
      let len := syscallArg vals 2
      if len <= 0 then return (mach, -22)  -- EINVAL
      let sz := alignUp len.toNat 4096
      let addr := mach.mmapTop
      return ({ mach with mmapTop := addr + sz }, Int.ofNat addr)
  | 11 => return (mach, 0)  -- munmap
  | 12 => -- brk
      let a := syscallArg vals 1
      if a == 0 then return (mach, Int.ofNat mach.brk)
      else if a > 0 then
        if a < (mmapBase : Int) then
          return ({ mach with brk := a.toNat }, a)
        else return (mach, Int.ofNat mach.brk)
      else return (mach, Int.ofNat mach.brk)
  | 60 | 231 => -- exit / exit_group
      return ({ mach with halt := some (syscallArg vals 1) }, 0)
  | _ => return (mach, -38)  -- ENOSYS

/-! ## Execution -/

/-- Bind named parameters of a callee to already-evaluated arguments. -/
partial def bindNamed (mach : Machine) (regs : Array (Option RVal)) (slotAddr : Array Nat)
    (fname : String) : List Param → List CallArg → Except String (Machine × Array (Option RVal))
  | [], _ => return (mach, regs)
  | _, [] => throw s!"interp: call to '{fname}' with missing arguments"
  | .scalar r ty :: ps', .sval _ bits :: as' =>
      if h : r < regs.size then
        bindNamed mach (regs.set r (some { ty := ty, bits := bits }) h) slotAddr fname ps' as'
      else throw s!"interp: vreg {r} out of range in '{fname}'"
  | .agg slot info :: ps', .aval addr _ :: as' =>
      match slotAddr.get? slot with
      | some sa => bindNamed (copyBytes mach addr sa info.size) regs slotAddr fname ps' as'
      | none => throw s!"interp: parameter slot {slot} out of range in '{fname}'"
  | _, _ => throw s!"interp: argument/parameter mismatch in call to '{fname}'"

mutual

/-- Execute one instruction of function `f` in frame `fr`.  `depth` is the current call depth. -/
partial def execInst (m : Module) (mach : Machine) (f : Func) (fr : Frame) (inst : Inst)
    (depth : Nat) : Except String (Machine × Frame) := do
  match inst with
  | .bin dst op ty a b =>
    if ty.isFloat then
      match op with
      | .fadd | .fsub | .fmul | .fdiv =>
        let x ← evalFloat mach fr ty a
        let y ← evalFloat mach fr ty b
        let z :=
          match op with
          | .fadd => x + y
          | .fsub => x - y
          | .fmul => x * y
          | _ => x / y
        return (mach, ← regSetE fr dst (RVal.ofFloat ty z))
      | _ => throw s!"interp: integer bin op {repr op} on float type {repr ty}"
    else
      let x ← evalInt mach fr ty a
      let y ← evalInt mach fr ty b
      match evalIntBin op ty x y with
      | some r => return (mach, ← regSetE fr dst (RVal.ofIntTy ty r))
      | none => throw s!"interp: undefined behaviour: {repr op} at {repr ty} of {x} and {y}"
  | .un dst op ty a =>
    if ty.isFloat then
      match op with
      | .fneg =>
        let b ← evalBits mach fr a
        let w := ty.bits
        return (mach, ← regSetE fr dst { ty := ty, bits := (b % 2 ^ w) ^^^ 2 ^ (w - 1) })
      | _ => throw s!"interp: integer un op {repr op} on float type {repr ty}"
    else
      match op with
      | .neg =>
        let x ← evalInt mach fr ty a
        return (mach, ← regSetE fr dst (RVal.ofIntTy ty (0 - x)))
      | .not =>
        let b ← evalBits mach fr a
        return (mach, ← regSetE fr dst { ty := ty, bits := 2 ^ ty.bits - 1 - b % 2 ^ ty.bits })
      | _ => throw s!"interp: float un op {repr op} on integer type {repr ty}"
  | .cmp dst op ty a b =>
    if ty.isFloat then
      let x ← evalFloat mach fr ty a
      let y ← evalFloat mach fr ty b
      let r? : Option Bool :=
        match op with
        | .foeq => some (x == y)
        | .fune => some (!(x == y))
        | .folt => some (x < y)
        | .fole => some (x <= y)
        | .fogt => some (y < x)
        | .foge => some (y <= x)
        | _ => none
      match r? with
      | some r => return (mach, ← regSetE fr dst (RVal.ofIntTy .i32 (if r then 1 else 0)))
      | none => throw s!"interp: integer cmp op {repr op} on float type {repr ty}"
    else
      let x ← evalInt mach fr ty a
      let y ← evalInt mach fr ty b
      let xu ← evalUint mach fr ty a
      let yu ← evalUint mach fr ty b
      let r? : Option Bool :=
        match op with
        | .eq => some (x == y)
        | .ne => some (x != y)
        | .slt => some (x < y)
        | .sle => some (x <= y)
        | .sgt => some (x > y)
        | .sge => some (x >= y)
        | .ult => some (xu < yu)
        | .ule => some (xu <= yu)
        | .ugt => some (xu > yu)
        | .uge => some (xu >= yu)
        | _ => none
      match r? with
      | some r => return (mach, ← regSetE fr dst (RVal.ofIntTy .i32 (if r then 1 else 0)))
      | none => throw s!"interp: float cmp op {repr op} on integer type {repr ty}"
  | .conv dst op fromTy toTy a =>
    let b ← evalBits mach fr a
    let fw := fromTy.bits
    let tw := toTy.bits
    match op with
    | .sext => return (mach, ← regSetE fr dst (RVal.ofIntTy toTy (bitsToInt fw b)))
    | .zext => return (mach, ← regSetE fr dst { ty := toTy, bits := b % 2 ^ fw })
    | .trunc => return (mach, ← regSetE fr dst { ty := toTy, bits := b % 2 ^ tw })
    | .bitcast => return (mach, ← regSetE fr dst { ty := toTy, bits := b % 2 ^ tw })
    | .fpext | .fptrunc =>
      return (mach, ← regSetE fr dst (RVal.ofFloat toTy (floatOfBitsTy fromTy b)))
    | .fptosi =>
      match floatToInt (floatOfBitsTy fromTy b) tw with
      | some i => return (mach, ← regSetE fr dst (RVal.ofIntTy toTy i))
      | none => throw "interp: fptosi out of range"
    | .fptoui =>
      match floatToUint (floatOfBitsTy fromTy b) tw with
      | some i => return (mach, ← regSetE fr dst (RVal.ofIntTy toTy i))
      | none => throw "interp: fptoui out of range"
    | .sitofp =>
      return (mach, ← regSetE fr dst (RVal.ofFloat toTy (Float.ofInt (bitsToInt fw b))))
    | .uitofp =>
      return (mach, ← regSetE fr dst (RVal.ofFloat toTy (Float.ofNat (b % 2 ^ fw))))
  | .copy dst ty a =>
    let b ← evalBits mach fr a
    return (mach, ← regSetE fr dst { ty := ty, bits := b })
  | .load dst ty addr =>
    let a ← evalBits mach fr addr
    return (mach, ← regSetE fr dst { ty := ty, bits := memReadN mach a ty.size })
  | .store ty addr v =>
    let a ← evalBits mach fr addr
    let b ← evalBits mach fr v
    return (memWriteN mach a ty.size b, fr)
  | .memcpy dst src size =>
    let d ← evalBits mach fr dst
    let s ← evalBits mach fr src
    return (copyBytes mach s d size, fr)
  | .memzero dst size =>
    let d ← evalBits mach fr dst
    return (zeroBytes mach d size, fr)
  | .alloca dst size align =>
    let sz ← evalBits mach fr size
    let a := alignUp fr.allocaTop (max 1 align)
    if a + sz > fr.frameBase + vaOverflowOff then
      throw "interp: alloca overflowed the frame"
    return (mach, ← regSetE { fr with allocaTop := a + sz } dst { ty := .i64, bits := a })
  | .vaStart ap =>
    if !f.variadic then throw "interp: vaStart in non-variadic function"
    let a ← evalBits mach fr ap
    let namedGP := f.params.foldl (fun n p =>
      match p with
      | .scalar _ ty => if ty.isInt then n + 1 else n
      | _ => n) 0
    let namedFP := f.params.foldl (fun n p =>
      match p with
      | .scalar _ ty => if ty == .f32 || ty == .f64 then n + 1 else n
      | _ => n) 0
    let m1 := memWriteN mach a 4 (8 * namedGP)
    let m2 := memWriteN m1 (a + 4) 4 (48 + 16 * namedFP)
    let m3 := memWriteN m2 (a + 8) 8 fr.vaOverflow
    let m4 := memWriteN m3 (a + 16) 8 fr.vaSave
    return (m4, fr)
  | .vaArg dst ty ap =>
    let a ← evalBits mach fr ap
    let gp := memReadN mach a 4
    let fp := memReadN mach (a + 4) 4
    let ov := memReadN mach (a + 8) 8
    let rs := memReadN mach (a + 16) 8
    if ty.isInt then
      if gp < 48 then
        let m1 := memWriteN mach a 4 (gp + 8)
        return (m1, ← regSetE fr dst { ty := ty, bits := memReadN m1 (rs + gp) ty.size })
      else
        let addr := alignUp ov 8
        let m1 := memWriteN mach (a + 8) 8 (addr + 8)
        return (m1, ← regSetE fr dst { ty := ty, bits := memReadN m1 addr ty.size })
    else match ty with
      | .f80 =>
        let addr := alignUp ov 16
        let m1 := memWriteN mach (a + 8) 8 (addr + 16)
        return (m1, ← regSetE fr dst { ty := ty, bits := memReadN m1 addr 8 })
      | .f32 | .f64 =>
        if fp < 176 then
          let m1 := memWriteN mach (a + 4) 4 (fp + 16)
          return (m1, ← regSetE fr dst { ty := ty, bits := memReadN m1 (rs + fp) ty.size })
        else
          let addr := alignUp ov 8
          let m1 := memWriteN mach (a + 8) 8 (addr + 16)
          return (m1, ← regSetE fr dst { ty := ty, bits := memReadN m1 addr ty.size })
      | _ => throw s!"interp: vaArg of {repr ty}"
  | .vaArgAgg dst info ap =>
    let a ← evalBits mach fr ap
    let ov := memReadN mach (a + 8) 8
    let addr := alignUp ov (max 8 info.align)
    let m1 := memWriteN mach (a + 8) 8 (addr + alignUp info.size 8)
    let d ← evalBits mach fr dst
    return (copyBytes m1 addr d info.size, fr)
  | .vaCopy dst src =>
    let d ← evalBits mach fr dst
    let s ← evalBits mach fr src
    return (copyBytes mach s d 24, fr)
  | .trap => throw "interp: trap executed"
  -- phase 2: the interpreter is single-threaded, so atomics are ordinary memory operations
  | .atomicLoad dst ty addr =>
    let a ← evalBits mach fr addr
    return (mach, ← regSetE fr dst { ty := ty, bits := memReadN mach a ty.size })
  | .atomicStore ty addr v =>
    let a ← evalBits mach fr addr
    let b ← evalBits mach fr v
    return (memWriteN mach a ty.size b, fr)
  | .atomicRMW dst op ty addr v =>
    let a ← evalBits mach fr addr
    let old := memReadN mach a ty.size
    let x := bitsToInt ty.bits old
    let y ← evalInt mach fr ty v
    let mask : Int := 2 ^ ty.bits - 1
    let xu := x % (2 ^ ty.bits)
    let yu := y % (2 ^ ty.bits)
    let r : Int := match op with
      | .xchg => y | .add => x + y | .sub => x - y
      | .and => Int.ofNat (xu.toNat &&& yu.toNat) | .or => Int.ofNat (xu.toNat ||| yu.toNat)
      | .xor => Int.ofNat (xu.toNat ^^^ yu.toNat)
      | .nand => mask - Int.ofNat (xu.toNat &&& yu.toNat)
    let mach := memWriteN mach a ty.size (RVal.ofIntTy ty r).bits
    return (mach, ← regSetE fr dst { ty := ty, bits := old })
  | .cmpxchg dst ty addr e d =>
    let a ← evalBits mach fr addr
    let old := memReadN mach a ty.size
    let eb := (← evalBits mach fr e) % 2 ^ ty.bits
    let db := (← evalBits mach fr d) % 2 ^ ty.bits
    let mach := if old % 2 ^ ty.bits == eb then memWriteN mach a ty.size db else mach
    return (mach, ← regSetE fr dst { ty := ty, bits := old })
  | .fence _ => return (mach, fr)
  | .dbgLoc _ => return (mach, fr)
  | .tlsAddr dst sym addend =>
    -- single thread: a thread-local object is an ordinary global
    let b ← evalBits mach fr (.global sym addend)
    return (mach, ← regSetE fr dst { ty := .i64, bits := b })
  | .asm _ => throw "interp: inline asm is not supported by the interpreter"
  | .frameAddr _ _ | .retAddr _ _ => throw "interp: __builtin_frame_address/__builtin_return_address are not supported by the interpreter"
  | .call ret callee args variadic fixedArgs =>
    let some sym := (match callee with
      | .global sym _ => some sym
      | _ => none) | throw "interp: only direct calls are supported"
    if isSyscallStub sym then
      let mut vals : List Int := []
      for a in args do
        match a with
        | .scalar _ v => vals := vals ++ [bitsToInt 64 (← evalBits mach fr v)]
        | .agg _ _ => throw "interp: aggregate argument to syscall stub"
      let (m1, r) ← doSyscall mach vals
      match ret with
      | .none => return (m1, fr)
      | .scalar dst ty => return (m1, ← regSetE fr dst { ty := ty, bits := (BitVec.ofInt 64 r).toNat })
      | .agg _ _ => throw "interp: aggregate return from syscall stub"
    else
      let some fidx := mach.fmap.get? sym
        | throw s!"interp: call to undefined function '{sym}'"
      let some calleeFn := m.funcs.get? fidx | throw "interp: internal: bad function index"
      let mut cargs : List CallArg := []
      for a in args do
        match a with
        | .scalar ty v => cargs := cargs ++ [.sval ty (← evalBits mach fr v)]
        | .agg addr info => cargs := cargs ++ [.aval (← evalBits mach fr addr) info]
      let d := depth + 1
      if d >= maxFrames then throw "interp: call stack overflow"
      let fb := stackBase + d * frameSize
      let (m1, rv) ← runFunc m mach calleeFn fb cargs variadic fixedArgs d
      match ret with
      | .none => return (m1, fr)
      | .scalar dst ty =>
        let some v := rv | throw "interp: callee returned no value"
        return (m1, ← regSetE fr dst { ty := ty, bits := v.bits })
      | .agg dst info =>
        let some v := rv | throw "interp: callee returned no value"
        let daddr ← evalBits mach fr dst
        return (copyBytes m1 v.bits daddr info.size, fr)

/-- Run one function activation: bind parameters, set up varargs areas, walk the blocks.
    `depth` is this activation's depth (main = 0).  Returns the return value, if any. -/
partial def runFunc (m : Module) (mach : Machine) (f : Func) (frameBase : Nat)
    (args : List CallArg) (variadic : Bool) (fixedArgs : Nat) (depth : Nat)
    : Except String (Machine × Option RVal) := do
  let some entryB := f.blocks.get? 0 | throw s!"interp: function '{f.name}' has no entry block"
  -- slot layout
  let mut off := frameBase
  let mut slotAddr : Array Nat := #[]
  for s in f.slots do
    off := alignUp off (max 1 s.align)
    slotAddr := slotAddr.push off
    off := off + s.size
  let mut allocaTop := alignUp off 16
  let mut regs : Array (Option RVal) := Array.mkArray f.numVRegs none
  let mut mach := mach
  -- bind named parameters
  let (m0, r0) ← bindNamed mach regs slotAddr f.name f.params args
  mach := m0
  regs := r0
  -- varargs areas (System V scheme; see the file header)
  let mut vaSave := 0
  let mut vaOverflow := 0
  if variadic then
    vaSave := frameBase + vaSaveOff
    vaOverflow := frameBase + vaOverflowOff
    let mut gp := 0
    let mut fp := 0
    let mut cur := frameBase + vaOverflowOff
    let mut idx := 0
    for a in args do
      match a with
      | .sval ty bits =>
        if ty.isInt then
          if gp < 6 then
            mach := memWriteN mach (vaSave + 8 * gp) 8 bits
            gp := gp + 1
          else
            mach := memWriteN mach cur 8 bits
            cur := cur + 8
        else match ty with
          | .f32 | .f64 =>
            if fp < 8 then
              mach := memWriteN mach (vaSave + 48 + 16 * fp) ty.size bits
              fp := fp + 1
            else
              mach := memWriteN mach cur ty.size bits
              cur := cur + 16
          | .f80 =>
            cur := alignUp cur 16
            mach := memWriteN mach cur 16 bits
            cur := cur + 16
          | _ => throw s!"interp: bad varargs argument type {repr ty}"
      | .aval addr info =>
        cur := alignUp cur (max 8 info.align)
        mach := copyBytes mach addr cur info.size
        cur := cur + alignUp info.size 8
      idx := idx + 1
      if idx == fixedArgs then
        vaOverflow := cur
  let mut fr : Frame := { regs := regs, slotAddr := slotAddr, frameBase := frameBase, allocaTop := allocaTop, vaSave := vaSave, vaOverflow := vaOverflow }
  -- block loop
  let mut lbl := entryB.label
  let mut fin : Option (Option RVal) := none
  while fin.isNone do
    let some b := f.blocks.find? (fun x => x.label == lbl)
      | throw s!"interp: jump to undefined block {lbl} in '{f.name}'"
    for inst in b.insts do
      if mach.steps >= mach.fuel then throw "interp: step budget exceeded"
      mach := { mach with steps := mach.steps + 1 }
      let (m1, fr1) ← execInst m mach f fr inst depth
      mach := m1
      fr := fr1
      if mach.halt.isSome then break
    if mach.halt.isSome then
      fin := some none
    else
      if mach.steps >= mach.fuel then throw "interp: step budget exceeded"
      mach := { mach with steps := mach.steps + 1 }
      match b.term with
      | .ret v =>
        match f.ret with
        | .void => fin := some none
        | .scalar ty =>
          let some v' := v | throw s!"interp: '{f.name}' returned without a value"
          let bits ← evalBits mach fr v'
          fin := some (some { ty := ty, bits := bits })
        | .agg _ =>
          let some v' := v | throw s!"interp: '{f.name}' returned without a value"
          let bits ← evalBits mach fr v'
          fin := some (some { ty := .i64, bits := bits })
      | .jmp l => lbl := l
      | .br c t e =>
        let cv ← evalInt mach fr .i32 c
        lbl := if cv != 0 then t else e
      | .switch v ty cases dflt =>
        let pat := (← evalBits mach fr v) % 2 ^ ty.bits
        lbl := match cases.find? (fun (cv, _) => (BitVec.ofInt ty.bits cv).toNat == pat) with
          | some (_, l) => l
          | none => dflt
      | .unreachable => throw "interp: unreachable executed"
  match fin with
  | some rv => return (mach, rv)
  | none => return (mach, none)

end

/-! ## Entry point -/

/-- Run `main` (argc = 1, argv = ["a.out"]) of a whole-program module with a step budget. -/
def interpMain (m : Module) (fuel : Nat) (stdin : String := "") : Except String InterpResult := do
  -- symbol tables: data globals, functions, externs
  let mut gmap : Std.HashMap String Nat := Std.HashMap.empty
  let mut cursor := globalBase
  for g in m.globals do
    let a := alignUp cursor (max 1 g.align)
    gmap := gmap.insert g.name a
    cursor := a + max 1 g.size
  let mut fmap : Std.HashMap String Nat := Std.HashMap.empty
  let mut symMap : Std.HashMap String Nat := gmap
  let mut idx := 0
  for fn in m.funcs do
    fmap := fmap.insert fn.name idx
    symMap := symMap.insert fn.name (fnAddrBase + 16 * idx)
    idx := idx + 1
  let mut eidx := 0
  for e in m.externs do
    if !symMap.contains e then
      symMap := symMap.insert e (fnAddrBase + 16 * (m.funcs.size + eidx))
    eidx := eidx + 1
  -- machine + global initializers
  let mut mach : Machine := { mem := Std.HashMap.empty, out := "", stdin := stdin, inPos := 0, brk := heapBase, mmapTop := mmapBase, steps := 0, fuel := fuel, halt := none, gmap := gmap, fmap := fmap, symMap := symMap }
  for g in m.globals do
    let a := gmap.getD g.name 0
    let mut c := a
    match g.init with
    | none => pure ()
    | some items =>
      for it in items do
        match it with
        | .bytes bs =>
          for byte in bs do
            mach := memSet mach c byte
            c := c + 1
        | .zero n => c := c + n
        | .addr sym addend size =>
          let some sa := symMap.get? sym
            | throw s!"interpMain: undefined symbol '{sym}' in global initializer"
          mach := memWriteN mach c size (i64ToNat (Int.ofNat sa + addend))
          c := c + size
  -- main
  let some mainIdx := fmap.get? "main" | throw "interpMain: no 'main' function"
  let some mainFn := m.funcs.get? mainIdx | throw "interpMain: internal: bad function index"
  let mut cargs : List CallArg := []
  match mainFn.params.length with
  | 0 => pure ()
  | 1 => cargs := [.sval .i32 1]
  | _ =>
    -- argc = 1, argv = ["a.out", NULL], envp = [NULL]
    let mut a := auxBase
    for ch in "a.out".data do
      mach := memSet mach a (UInt8.ofNat ch.toNat)
      a := a + 1
    mach := memSet mach a 0
    let argvArr := auxBase + 16
    mach := memWriteN mach argvArr 8 auxBase
    mach := memWriteN mach (argvArr + 8) 8 0
    let envpArr := auxBase + 32
    mach := memWriteN mach envpArr 8 0
    cargs := [.sval .i32 1, .sval .i64 argvArr, .sval .i64 envpArr]
  let (mach1, rv) ← runFunc m mach mainFn stackBase cargs false 0 0
  let code := match mach1.halt with
    | some c => c
    | none =>
      match rv with
      | some v => v.asInt
      | none => 0
  return { exitCode := code, stdout := mach1.out, steps := mach1.steps }

end C23.IR
