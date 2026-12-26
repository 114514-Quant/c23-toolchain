/-
  C23.IR.Builtins — lowering of compiler builtins (TAST.Builtin) and `va_arg`:
  `__builtin_va_start/va_end/va_copy/va_arg`, `__builtin_alloca` (and VLA allocation helpers),
  `__builtin_{add,sub,mul}_overflow` (exact mathematical result check for all integer types, C23
  `ckd_*`), `__builtin_expect`, `__builtin_unreachable`, `__builtin_trap`, `__builtin_bswap*`,
  `__builtin_clz/ctz/popcount`.

  OWNER: task W2-LBUILTIN.

  Lowering notes:
  * `va_start`/`va_end`/`va_copy` lower to the IR `vaStart`/`vaCopy` instructions (and a no-op);
    the System V `__va_list_tag` layout is owned by the interpreter and the code generator.
  * Overflow builtins widen both operands to i64 (value-preserving), compute the low 64 bits of
    the exact mathematical result and decide, per target type `T`, whether the exact result fits:
    - `+`/`-`: the exact result is `E = kk·2^64 + s` with the 64-bit sum `s` and a small `kk`
      (carry resp. borrow minus the operands' sign bits), so a range check on `s` and `kk` decides.
    - `*`: the product of the magnitudes is compared against the target bound; a product above
      64 bits is detected by a division before it can wrap.
  * `popcount`/`clz`/`ctz` are built from shifts/masks (SWAR); `clz`/`ctz` of `0` are undefined
    and yield arbitrary values.
-/
import C23.IR.LowerMonad
import C23.IR.LowerAtomic

namespace C23.IR

open C23.TAST

/-! ## Small emitters -/

/-- `dst ← a op b` of type `ty`. -/
private def binV (op : BinOp) (ty : Ty) (a b : Val) : LowerM Val := do
  let d ← freshVReg
  emit (Inst.bin d op ty a b)
  return .reg d

/-- `dst = a ⊕ b` as an `i32` 0/1. -/
private def cmpV (op : CmpOp) (ty : Ty) (a b : Val) : LowerM Val := do
  let d ← freshVReg
  emit (Inst.cmp d op ty a b)
  return .reg d

/-- `dst ← conv a` from `fromTy` to `toTy`. -/
private def convV (op : ConvOp) (fromTy toTy : Ty) (a : Val) : LowerM Val := do
  let d ← freshVReg
  emit (Inst.conv d op fromTy toTy a)
  return .reg d

/-- Boolean `i32` 0/1 flag helpers. -/
private def and32 (a b : Val) : LowerM Val := binV .and .i32 a b
private def or32 (a b : Val) : LowerM Val := binV .or .i32 a b
private def xor32 (a b : Val) : LowerM Val := binV .xor .i32 a b
private def not32 (a : Val) : LowerM Val := cmpV .eq .i32 a (.imm 0)

/-- The IR type of the C integer kind `k`. -/
private def intTyOf (k : IntKind) : Ty :=
  match k.size with
  | 1 => .i8 | 2 => .i16 | 4 => .i32 | _ => .i64

/-- Widen the integer value `v` of C type `t` to i64, preserving its value. -/
private def widen64 (loc : SrcLoc) (v : Val) (t : QType) : LowerM Val := do
  let ty ← tyOf loc t
  if ty == .i64 then
    return v
  else
    let signed := match t.ty with | .int k => k.isSigned | _ => false
    convV (if signed then .sext else .zext) ty .i64 v

/-- Truncate an i64 value to the IR type of the C integer kind `k`. -/
private def narrowOf (k : IntKind) (v : Val) : LowerM Val := do
  let ty := intTyOf k
  if ty == .i64 then
    return v
  else
    convV .trunc .i64 ty v

/-- Truncate an i64 value to i32 (the `int` result of the bit builtins). -/
private def toInt32 (v : Val) : LowerM Val := do
  convV .trunc .i64 .i32 v

/-- The `i32` 0/1 result of a `bool`-typed builtin. -/
private def boolOf (v : Val) : LowerM Val := do
  convV .trunc .i32 .i8 v

/-- The C integer kind pointed to by the third argument of an overflow builtin. -/
private def ovfKind (loc : SrcLoc) (args : List TExpr) : LowerM IntKind := do
  match args[2]? with
  | some e =>
    match e.ty.ty with
    | .pointer t => match t.ty with
      | .int k => pure k
      | _ => lowerFail loc "internal: overflow builtin result is not an integer"
    | _ => lowerFail loc "internal: overflow builtin result is not an integer"
  | none => lowerFail loc "internal: overflow builtin arity"

/-- `1` (i32) iff the exact mathematical result of `x ± y` (i64-widened operands) does not fit in
    the C integer type `k`; also emits the wrapped low bits of the result. -/
private def ovfAddSub (isAdd : Bool) (k : IntKind) (x y : Val) : LowerM (Val × Val) := do
  let s ← binV (if isAdd then .add else .sub) .i64 x y
  -- unsigned carry (add) resp. borrow (sub) of the 64-bit operation
  let c ← if isAdd then cmpV .ult .i64 s x else cmpV .ult .i64 x y
  let sx ← cmpV .slt .i64 x (.imm 0)
  let sy ← cmpV .slt .i64 y (.imm 0)
  -- exact result E = kk·2^64 + s
  let kk ←
    if isAdd then
      binV .sub .i32 (← binV .sub .i32 c sx) sy
    else
      binV .sub .i32 (← binV .sub .i32 sy sx) c
  let k0 ← cmpV .eq .i32 kk (.imm 0)
  let km1 ← cmpV .eq .i32 kk (.imm (-1))
  let w := k.width
  let fitsU ← and32 k0 (← cmpV .ule .i64 s (.imm (2 ^ w - 1)))
  let fitsS ← or32 (← and32 k0 (← cmpV .ule .i64 s (.imm (2 ^ (w - 1) - 1))))
                   (← and32 km1 (← cmpV .uge .i64 s (.imm (2 ^ 64 - 2 ^ (w - 1)))))
  let fits ← if k.isSigned then pure fitsS else pure fitsU
  let ovf ← not32 fits
  pure (ovf, ← narrowOf k s)

/-- `1` (i32) iff the exact mathematical product of the i64-widened `x` and `y` does not fit in
    the C integer type `k`; also emits the wrapped low 64 bits of the product. -/
private def ovfMul (k : IntKind) (x y : Val) : LowerM (Val × Val) := do
  let m64 ← binV .mul .i64 x y
  -- magnitudes of the factors (unsigned interpretation for unsigned types, |x| for signed)
  let (ua, ub) ←
    if k.isSigned then
      let ax ← binV .xor .i64 x (← binV .ashr .i64 x (.imm 63))
      let ay ← binV .xor .i64 y (← binV .ashr .i64 y (.imm 63))
      pure (← binV .sub .i64 ax (← binV .ashr .i64 x (.imm 63)),
            ← binV .sub .i64 ay (← binV .ashr .i64 y (.imm 63)))
    else
      pure (x, y)
  -- detect a product of magnitudes above 64 bits by division (guard the divisor)
  let ua1 ← binV .add .i64 ua (← convV .zext .i32 .i64 (← cmpV .eq .i64 ua (.imm 0)))
  let lim ← binV .udiv .i64 (.imm 18446744073709551615) ua1
  let big ← cmpV .ult .i64 lim ub
  let mag ← binV .mul .i64 ua ub
  let w := k.width
  let ovf ←
    if k.isSigned then do
      let neg ← xor32 (← cmpV .slt .i64 x (.imm 0)) (← cmpV .slt .i64 y (.imm 0))
      let eqB ← and32 (← cmpV .eq .i64 mag (.imm (2 ^ (w - 1)))) (← not32 neg)
      or32 big (← or32 (← cmpV .ugt .i64 mag (.imm (2 ^ (w - 1)))) eqB)
    else do
      -- 2^64 is not representable as an i64 immediate: for the 64-bit unsigned
      -- type the division check alone is exact (ua·ub ≥ 2^64 iff no-fit).
      if w == 64 then
        pure big
      else do
        or32 big (← cmpV .uge .i64 mag (.imm (2 ^ w)))
  pure (ovf, ← narrowOf k m64)

/-- `popcount`-style bit counting on the i64-widened unsigned value. -/
private def popcount64 (x : Val) : LowerM Val := do
  let a ← binV .sub .i64 x (← binV .and .i64 (← binV .lshr .i64 x (.imm 1)) (.imm 0x5555555555555555))
  let b ← binV .add .i64 (← binV .and .i64 a (.imm 0x3333333333333333))
                         (← binV .and .i64 (← binV .lshr .i64 a (.imm 2)) (.imm 0x3333333333333333))
  let c ← binV .and .i64 (← binV .add .i64 b (← binV .lshr .i64 b (.imm 4))) (.imm 0x0F0F0F0F0F0F0F0F)
  let d ← binV .add .i64 c (← binV .lshr .i64 c (.imm 8))
  let e ← binV .add .i64 d (← binV .lshr .i64 d (.imm 16))
  let f ← binV .add .i64 e (← binV .lshr .i64 e (.imm 32))
  binV .and .i64 f (.imm 0x7F)

/-- All bits of `x` below its highest set bit (undefined for `x = 0`). -/
private def smear64 (x : Val) : LowerM Val := do
  let x1 ← binV .or .i64 x (← binV .lshr .i64 x (.imm 1))
  let x2 ← binV .or .i64 x1 (← binV .lshr .i64 x1 (.imm 2))
  let x3 ← binV .or .i64 x2 (← binV .lshr .i64 x2 (.imm 4))
  let x4 ← binV .or .i64 x3 (← binV .lshr .i64 x3 (.imm 8))
  let x5 ← binV .or .i64 x4 (← binV .lshr .i64 x4 (.imm 16))
  binV .or .i64 x5 (← binV .lshr .i64 x5 (.imm 32))

/-- Lower one `TAST.Builtin` call. `ty` is the node's (qualified) type, `args` the already
    converted argument expressions. -/
def lowerBuiltin (h : LowerHooks) (b : Builtin) (args : List TExpr) (ty : QType)
    (loc : SrcLoc) : LowerM Val := do
  let eval (i : Nat) : LowerM Val :=
    match args[i]? with
    | some e => h.expr e
    | none => lowerFail loc s!"internal: builtin {repr b} arity"
  let argT (i : Nat) : LowerM TExpr :=
    match args[i]? with
    | some e => pure e
    | none => lowerFail loc s!"internal: builtin {repr b} arity"
  match b with
  -- phase 2: atomics (IR.LowerAtomic, task PH2-ATOMIC-FE)
  | .atomicLoad | .atomicStore | .atomicExchange | .atomicCmpxchg _ | .atomicFetch _ _
  | .atomicFence _ | .atomicIsLockFree | .atomicTestAndSet | .atomicClear =>
    lowerAtomicBuiltin h b args ty loc
  | .frameAddress | .returnAddress => do
    let constArg : Option Int := match args[0]? with
      | some (TExpr.mk (TExprKind.intConst v) _ _) => some v
      | some (TExpr.mk (TExprKind.cast _ (TExpr.mk (TExprKind.intConst v) _ _)) _ _) => some v
      | _ => none
    let some lvl := constArg
      | lowerFail loc "the argument of __builtin_frame_address/__builtin_return_address must be an integer constant"
    let d ← freshVReg
    emit (if b == Builtin.frameAddress then Inst.frameAddr d lvl.toNat else Inst.retAddr d lvl.toNat)
    pure (Val.reg d)
  | .vaStart => do
    let ap ← eval 0
    emit (Inst.vaStart ap)
    pure (.imm 0)
  | .vaEnd => pure (.imm 0)   -- no-op
  | .vaCopy => do
    let d ← eval 0
    let s ← eval 1
    emit (Inst.vaCopy d s)
    pure (.imm 0)
  | .alloca => do
    let sz ← eval 0
    let d ← freshVReg
    emit (.alloca d sz 16)
    pure (.reg d)
  | .trap => do
    emit (Inst.trap)
    pure (.imm 0)
  | .expect => eval 0
  | .unreachable => pure (.imm 0)  -- undefined behaviour: no code
  | .bswap16 => do
    let v ← eval 0
    let t ← tyOf loc ty
    let hi ← binV .shl t v (.imm 8)
    let lo ← binV .lshr t v (.imm 8)
    binV .or t hi lo
  | .bswap32 => do
    let v ← eval 0
    let t ← tyOf loc ty
    let m1 ← binV .and t v (.imm 0x00FF00FF)
    let a1 ← binV .shl t m1 (.imm 8)
    let s1 ← binV .lshr t v (.imm 8)
    let b1 ← binV .and t s1 (.imm 0x00FF00FF)
    let t1 ← binV .or t a1 b1
    let a2 ← binV .shl t t1 (.imm 16)
    let s2 ← binV .lshr t t1 (.imm 16)
    binV .or t a2 s2
  | .bswap64 => do
    let v ← eval 0
    let t ← tyOf loc ty
    let m1 ← binV .and t v (.imm 0x00FF00FF00FF00FF)
    let a1 ← binV .shl t m1 (.imm 8)
    let s1 ← binV .lshr t v (.imm 8)
    let b1 ← binV .and t s1 (.imm 0x00FF00FF00FF00FF)
    let t1 ← binV .or t a1 b1
    let m2 ← binV .and t t1 (.imm 0x0000FFFF0000FFFF)
    let a2 ← binV .shl t m2 (.imm 16)
    let s2 ← binV .lshr t t1 (.imm 16)
    let b2 ← binV .and t s2 (.imm 0x0000FFFF0000FFFF)
    let t2 ← binV .or t a2 b2
    let a3 ← binV .shl t t2 (.imm 32)
    let s3 ← binV .lshr t t2 (.imm 32)
    binV .or t a3 s3
  | .popcount => do
    let ea ← argT 0
    let w ← widen64 loc (← h.expr ea) ea.ty
    toInt32 (← popcount64 w)
  | .clz => do
    let ea ← argT 0
    let w ← widen64 loc (← h.expr ea) ea.ty
    let s ← smear64 w
    let pc ← popcount64 s
    let width : Int := (match ea.ty.ty with | .int k => k.width | _ => 64 : Nat)
    toInt32 (← binV .sub .i64 (.imm width) pc)
  | .parity => do
    let ea ← argT 0
    let w ← widen64 loc (← h.expr ea) ea.ty
    -- parity is preserved by sign extension (the replicated sign bit adds an even count)
    toInt32 (← binV .and .i64 (← popcount64 w) (.imm 1))
  | .ffs => do
    let ea ← argT 0
    let v ← widen64 loc (← h.expr ea) ea.ty
    -- ctz(v) lowers to -1 for v = 0, so ctz(v) + 1 is exactly ffs (0 for v = 0)
    let inv ← binV .sub .i64 (.imm 0) v
    let lb ← binV .and .i64 v inv
    toInt32 (← binV .add .i64 (← binV .sub .i64 (← popcount64 (← smear64 lb)) (.imm 1)) (.imm 1))
  | .prefetch => do
    -- evaluate the address argument for its side effects, then discard the value:
    -- a prefetch is an architectural hint with no observable effect on program state
    let _ ← eval 0
    pure (.imm 0)
  | .ctz => do
    let ea ← argT 0
    let v ← widen64 loc (← h.expr ea) ea.ty
    let inv ← binV .sub .i64 (.imm 0) v
    let lb ← binV .and .i64 v inv
    toInt32 (← binV .sub .i64 (← popcount64 (← smear64 lb)) (.imm 1))
  | .addOverflow | .subOverflow | .mulOverflow => do
    let k ← ovfKind loc args
    let ea ← argT 0
    let eb ← argT 1
    let x ← widen64 loc (← h.expr ea) ea.ty
    let y ← widen64 loc (← h.expr eb) eb.ty
    let (ovf, wrapped) ←
      if b == .mulOverflow then
        ovfMul k x y
      else
        ovfAddSub (b == .addOverflow) k x y
    let res ← eval 2
    emit (Inst.store (intTyOf k) res wrapped)
    boolOf ovf

end C23.IR
