/-
  C23.IR.LowerExpr — lowering of typed expressions to IR: constants, variables (locals in slots,
  globals by symbol, VLA locals via address vregs), loads/stores of all scalar types, bit-field
  extract/insert, arithmetic with signedness-correct ops (sdiv/udiv, ashr/lshr), comparisons
  (signed/unsigned/float ordered), casts (all CastKinds), pointer arithmetic, `&&`/`||`/`?:`
  short-circuit via blocks, comma, assignment, compound assignment, `++`, `--`, calls (scalar and
  aggregate arguments/results; integer arguments narrower than 32 bits are extended to the full
  32-bit slot, the gcc 13 / clang fact standard), member access, struct copies, compound literals, string literals.

  Value convention: a scalar rvalue is its `Val`; an aggregate rvalue is represented by the
  ADDRESS of the object holding it (copies happen at assignment/argument/return boundaries via
  `memcpy`/aggregate call arguments). `h.addr` gives the address of an lvalue or of the temporary
  holding an aggregate rvalue.
-/
import C23.IR.LowerMonad
import C23.Lex.Literal.Decimal
import C23.IR.LowerAtomic
import C23.IR.LowerGnu

namespace C23.IR
open C23.TAST

/-- Cache key under which `lowerStmt` records the lowered size of a VLA declaration, so
    `sizeof` on the object reuses it instead of re-evaluating the size expression.
    (Shared, by agreement, with the identical private definition in `LowerStmt.lean`.) -/
private def vlaSizeKey (sz : TExpr) : String := "vlaSz:" ++ toString (repr sz)

/-! ## Small helpers -/

/-! ## Wide `_BitInt` lowering -/

/-- Mangle the name of a `libc/src/bitint` runtime helper. -/
def mangleBi (s : String) : String := "__c23_bitint_" ++ s

/-- The `(width, signedness)` flag arguments every wide `_BitInt` helper takes. -/
def flagsOf (k : IntKind) : List Arg :=
  [Arg.scalar .i32 (.imm (k.width : Int)),
   Arg.scalar .i32 (.imm (if k.isSigned then 1 else 0))]

/-- A fresh zero-initialized temporary of `n` bytes (a wide `_BitInt` temporary or a
    single-limb staging slot). -/
def tempOf (n : Nat) : LowerM Val := do
  let s ← newSlot n 8
  pure (.slot s 0)

/-- `addr + off`, reusing the static addend of a slot/global address when possible. -/
def addrPlus (addr : Val) (off : Nat) : LowerM Val := do
  match addr with
  | .slot s a => pure (.slot s (a + off))
  | .global n a => pure (.global n (a + off))
  | _ =>
    let d ← freshVReg
    emit (.bin d .add .i64 addr (.imm (off : Int)))
    pure (.reg d)

/-- Store the `n`-limb two's complement of `v` at `addr` (little-endian; the padding of the
    top limb comes out sign-extended for negative `v`, zero for non-negative). -/
def storeWideConst (addr : Val) (n : Nat) (v : Int) : LowerM Unit := do
  let m : Int := (2 : Int) ^ (64 * n)
  let u : Int := v % m
  for i in [0:n] do
    let limb : Int := u / (2 : Int) ^ (64 * i) % (2 : Int) ^ 64
    emit (.store .i64 (← addrPlus addr (8 * i)) (.imm limb))

/-- Call a void wide `_BitInt` helper. -/
def callVoid (name : String) (args : List Arg) : LowerM Unit :=
  emit (Inst.call CallRet.none (.global (mangleBi name) 0) args false args.length)

/-- Call a wide `_BitInt` helper returning `ty` into a fresh vreg. -/
def callOf (name : String) (args : List Arg) (ty : Ty) : LowerM Val := do
  let d ← freshVReg
  emit (Inst.call (CallRet.scalar d ty) (.global (mangleBi name) 0) args false args.length)
  pure (.reg d)

/-- A canonical (padding-normalized) copy of the wide value `a` of `k` in a fresh
    temporary: `__c23_bitint_cast` to the same kind canonicalizes the unspecified bits
    above bit `N-1` (sign extension for signed types, zero for unsigned).  Helpers such
    as `__c23_bitint_cmp`/`eq0` compare whole limbs without normalizing their inputs, so
    operands whose padding may be dirty — e.g. values stored by a foreign compiler —
    must pass through here first. -/
def wideNormOf (k : IntKind) (a : Val) : LowerM Val := do
  let d ← tempOf (k.limbs * 8)
  callVoid "cast" ([Arg.scalar .i64 d, Arg.scalar .i64 a] ++ flagsOf k ++ flagsOf k)
  pure d

/-- A boundary-canonical copy of the wide value `a` of `k` in a fresh temporary: like
    `wideNormOf`, but for a signed type whose width is not a multiple of 64 the unspecified
    bits above bit `N-1` are forced to ZERO (clang's canonical form) instead of the sign
    extension `__c23_bitint_cast` produces.  A foreign compilation reads whole limbs
    including the padding — e.g. clang-15 compares the full top limb of a 127-bit value —
    so every value handed to or returned across a call boundary must use this form.
    Internal arithmetic keeps the sign-extended form of `wideNormOf`, which every helper
    accepts, and unsigned types / whole-limb widths have no padding to fix. -/
def wideBoundaryOf (k : IntKind) (a : Val) : LowerM Val := do
  let v ← wideNormOf k a
  if k.isSigned && k.width % 64 != 0 then
    let mask : Int := (2 : Int) ^ (k.width % 64) - 1
    let top ← addrPlus v (8 * (k.limbs - 1))
    let cur ← freshVReg
    emit (.load cur .i64 top)
    let d ← freshVReg
    emit (.bin d .and .i64 (.reg cur) (.imm mask))
    emit (.store .i64 top (.reg d))
  pure v

/-- The `i32` 0/1 of "the wide value `a` of `k` is nonzero" (`__c23_bitint_eq0` yields 1
    for zero). -/
def wideNonZeroOf (k : IntKind) (a : Val) : LowerM Val := do
  -- `__c23_bitint_eq0` tests every limb, so the operand must be canonical.
  let a ← wideNormOf k a
  let z ← callOf "eq0" [Arg.scalar .i64 a, Arg.scalar .i32 (.imm (k.width : Int))] .i32
  let d ← freshVReg
  emit (Inst.cmp d .eq .i32 z (.imm 0))
  pure (.reg d)

/-- The IR scalar type of `t`, or `none` for aggregates/void/functions/arrays. -/
private def scalarTy? (tags : TagTable) (t : QType) : Option Ty := irTyOf tags t.ty
/-- The `_BitInt` kind of `t` when `t` is a wide (more than 64 bits) `_BitInt`. -/
def wideOf? (t : QType) : Option IntKind :=
  match t.ty with
  | .int k => if k.isWideBitInt then some k else none
  | _ => none

/-- Is `t` a signed integer/enum type? -/
private def signedOf (tags : TagTable) (t : QType) : Bool :=
  match t.ty with
  | .int k => k.isSigned
  | .enum id => match tags[id]? with
    | some ti => (ti.enumUnderlying.getD .int).isSigned
    | none => false
  | _ => false

/-- Aggregate layout info for by-value arguments and results, complex-aware: a `_Complex`
    type contributes its two float leaves (real part at 0, imaginary part at the float size)
    so System V classification sees the SSE eightbytes; `x87Complex` marks
    `long double _Complex` for the `%st0`/`%st1` return convention. -/
def aggInfoOfX (tags : TagTable) (t : CType) : AggInfo :=
  match t with
  | .complex k =>
    let ty := (irTyOf tags (.float k)).getD .f64
    { size := 2 * k.size, align := k.align, scalars := [(0, ty), (k.size, ty)],
      x87Complex := k == .longDouble }
  | _ => aggInfoOf tags t

/-- Size in bytes of a complete object type (0 if unknown). -/
private def sizeOfTy (tags : TagTable) (t : QType) : Nat := (t.ty.sizeOf? tags).getD 0

/-- Alignment in bytes of a complete object type (1 if unknown). -/
private def alignOfTy (tags : TagTable) (t : QType) : Nat := (t.alignOf? tags).getD 1

/-- Zero constant of type `ty` (float bit pattern 0.0 for float types). -/
private def zeroOf (ty : Ty) : Val := if ty.isFloat then .fimm 0 else .imm 0

/-- Floating-point constant 1.0 of the given type (for `++`/`--` on floats). -/
private def fOne (ty : Ty) : Val :=
  if ty == .f32 then .fimm 0x3F800000
  else if ty == .f80 then .fimm 0x3FFF8000000000000000
  else .fimm 0x3FF0000000000000

/-- Emit a `conv` from `v : fromTy` to `toTy` (identity when the types coincide). -/
private def emitConv (fromTy toTy : Ty) (fromSigned toSigned : Bool) (v : Val) : LowerM Val := do
  if fromTy == toTy then
    return v
  let d ← freshVReg
  let op : ConvOp :=
    if fromTy.isFloat && toTy.isFloat then
      if toTy.size ≥ fromTy.size then .fpext else .fptrunc
    else if fromTy.isFloat then
      if toSigned then .fptosi else .fptoui
    else if toTy.isFloat then
      if fromSigned then .sitofp else .uitofp
    else
      if toTy.size < fromTy.size then .trunc else if fromSigned then .sext else .zext
  emit (.conv d op fromTy toTy v)
  return .reg d

/-- Truncate a value of `_BitInt(N)` type (held in its container-width IR type) to `N` bits:
    unsigned `and (2^N-1)`, signed sign-extension from bit `N` (§6.7.2.2). Other types pass
    through unchanged. -/
private def truncBitInt (tags : TagTable) (t : QType) (v : Val) : LowerM Val := do
  match t.ty, irTyOf tags t.ty with
  | .int (.bitInt signed width), some ty =>
    if width ≥ ty.bits then
      pure v
    else if signed then
      -- sign-extend from bit `width`: shift left, then arithmetic shift right
      let shL ← freshVReg
      emit (.bin shL .shl ty v (.imm ((ty.bits - width : Nat) : Int)))
      let shR ← freshVReg
      emit (.bin shR .ashr ty (.reg shL) (.imm ((ty.bits - width : Nat) : Int)))
      return .reg shR
    else
      let masked ← freshVReg
      emit (.bin masked .and ty v (.imm (((2 ^ width - 1 : Nat) : Int))))
      return .reg masked
  | _, _ => pure v

/-- Convert the scalar value `v` of type `fromQ` to type `toQ` (identity for non-scalars). -/
private def convTo (tags : TagTable) (fromQ toQ : QType) (v : Val) : LowerM Val := do
  match irTyOf tags fromQ.ty, irTyOf tags toQ.ty with
  | some f, some t =>
    if toQ.ty == .int .bool && fromQ.ty != .int .bool then
      -- C23 6.3.1.2: conversion to `_Bool` yields 0 or 1, not the truncated low bits
      let nz ← freshVReg
      emit (Inst.cmp nz (if f.isFloat then .fune else .ne) f v (zeroOf f))
      emitConv .i32 t false (signedOf tags toQ) (.reg nz)
    else
      let w ← emitConv f t (signedOf tags fromQ) (signedOf tags toQ) v
      truncBitInt tags toQ w
  | _, _ => return v

/-- The lvalue under conversions: the expression itself. -/
private partial def stripCasts (e : TExpr) : TExpr :=
  match e.kind with
  | .cast _ x => stripCasts x
  | _ => e

/-- The bit-field info if `e` is a bit-field member access. -/
private def bitFieldOf? (e : TExpr) : Option BitField :=
  match e.kind with
  | .member _ _ (some bf) => some bf
  | _ => none

/-- Emit a load of `ty` from `addr`.  A volatile access to an integer/pointer object
    (task PH2-FIXVOLATILE) uses the atomic load the optimizer must keep — on x86-64 the
    same plain `mov`, but no pass value-numbers, removes or moves an `atomicLoad`.  Float
    accesses keep the plain load: float loads are never value-numbered (GVN) and float
    slots are never promoted (SSA), so they already execute exactly once. -/
private def emitLoad (ty : Ty) (addr : Val) (vol : Bool) : LowerM Val := do
  let d ← freshVReg
  if vol && !ty.isFloat then
    emit (.atomicLoad d ty addr)
  else
    emit (.load d ty addr)
  return .reg d

/-- Read the bit-field `bf` of declared type `ty` stored at `addr`. -/
private def loadBitField (addr : Val) (ty : Ty) (bf : BitField) (signed vol : Bool) :
    LowerM Val := do
  let v ← emitLoad ty addr vol
  if bf.width ≥ ty.bits then
    return v
  if signed then
    -- sign-extend from bit `width`: shift left, then arithmetic shift right
    let shL ← freshVReg
    emit (.bin shL .shl ty v (.imm ((ty.bits - bf.width - bf.bitOffset : Nat) : Int)))
    let t ← freshVReg
    emit (.bin t .ashr ty (.reg shL) (.imm ((ty.bits - bf.width : Nat) : Int)))
    return .reg t
  else
    let t ← freshVReg
    emit (.bin t .lshr ty v (.imm (bf.bitOffset : Int)))
    let mask : Int := ((2 ^ bf.width - 1 : Nat) : Int)
    let r ← freshVReg
    emit (.bin r .and ty (.reg t) (.imm mask))
    return .reg r

/-- Store the low `bf.width` bits of `v` into the bit-field at `addr` (read-modify-write of
    the storage unit; a volatile field keeps both the read and the write, as atomic
    load/store of the unit). -/
private def storeBitField (addr : Val) (ty : Ty) (bf : BitField) (v : Val) (vol : Bool) :
    LowerM Unit := do
  if bf.width ≥ ty.bits && bf.bitOffset == 0 then
    if vol && !ty.isFloat then
      atomicStoreVal ty addr v
    else
      emit (.store ty addr v)
  else
    let old ← emitLoad ty addr vol
    let nv ← freshVReg
    emit (.bin nv .and ty v (.imm (((2 ^ bf.width - 1 : Nat) : Int))))
    let shifted ← freshVReg
    emit (.bin shifted .shl ty (.reg nv) (.imm (bf.bitOffset : Int)))
    let keepMask : Nat := (2 ^ ty.bits - 1) - (2 ^ (bf.width + bf.bitOffset) - 2 ^ bf.bitOffset)
    let k ← freshVReg
    emit (.bin k .and ty old (.imm ((keepMask : Nat) : Int)))
    let comb ← freshVReg
    emit (.bin comb .or ty (.reg k) (.reg shifted))
    if vol && !ty.isFloat then
      atomicStoreVal ty addr (.reg comb)
    else
      emit (.store ty addr (.reg comb))

/-- The address of a symbol reference (VLA vreg, local slot or global). -/
private def addrOfSym (sym : SymRef) (loc : SrcLoc) : LowerM Val := do
  match sym with
  | .local id =>
    let st ← get
    match st.localAddr.get? id with
    | some r => return .reg r
    | none => match st.localSlot.get? id with
      | some s => return .slot s 0
      | none => lowerFail loc s!"internal: unknown local {id}"
  | .global n => return .global n 0

/-- The address of the lvalue `e` (or of the temporary holding an aggregate rvalue). -/
partial def lowerAddr (h : LowerHooks) (e : TExpr) : LowerM Val := do
  let tags ← getTags
  match e.kind with
  | .var sym =>
    -- phase 2: thread-local objects are addressed through %fs (Inst.tlsAddr)
    match sym with
    | .global n =>
      if (← get).tlsGlobals.contains n then
        let d ← freshVReg
        emit (.tlsAddr d n 0)
        return .reg d
      else addrOfSym sym e.loc
    | _ => addrOfSym sym e.loc
  | .cast .lvalueToRvalue x => h.addr x
  | .strLit s => return .global s 0
  | .deref p => h.expr p
  | .member base off bf =>
      let b ← h.addr base
      let byteOff := match bf with | some bf => bf.storageOffset | none => off
      match b with
      | .slot s a => return .slot s (a + byteOff)
      | .global n a => return .global n (a + byteOff)
      | _ =>
        let d ← freshVReg
        emit (.bin d .add .i64 b (.imm (byteOff : Int)))
        return .reg d
  | .compoundLit obj init =>
      match obj with
      | .global n => return .global n 0
      | .local _ =>
        -- a fresh block-scope object, initialized at every evaluation
        let s ← newSlot (sizeOfTy tags e.ty) (alignOfTy tags e.ty)
        let addr : Val := .slot s 0
        h.init addr e.ty init
        return addr
  | _ =>
      -- An aggregate rvalue (function-call result, `va_arg` of struct type, conditional or
      -- assignment expression of struct/union type) is not an lvalue, but `lowerExpr`
      -- materializes it into a temporary and returns that temporary's address (C23 6.7.10p13).
      match e.ty.ty with
      | .struct _ | .union _ | .array _ _ | .complex _ | .decimal .d128 => h.expr e
      | _ =>
        -- a wide `_BitInt` rvalue is likewise the address of its limb-buffer temporary
        if (wideOf? e.ty).isSome then h.expr e else lowerFail e.loc "not an lvalue"

/-! ## Value of an lvalue -/

/-- Read the value of the lvalue `e` (scalar: load; aggregate: its address).  A volatile
    access (task PH2-FIX-VOLATILE) of an integer/pointer object becomes an `atomicLoad` —
    the form no optimization pass removes, merges or moves — so every volatile read
    executes exactly once at every optimization level. -/
partial def readLvalue (h : LowerHooks) (e : TExpr) : LowerM Val := do
  let tags ← getTags
  -- phase 2: `_Atomic` objects (IR.LowerAtomic, task PH2-ATOMIC-FE)
  if let some v ← tryAtomicRead h e then return v
  let vol := volatileLvalue e
  match irTyOf tags e.ty.ty with
  | some ty =>
    let a ← h.addr e
    match bitFieldOf? e with
    | some bf => loadBitField a ty bf (signedOf tags e.ty) vol
    | none => emitLoad ty a vol
  | none => h.addr e

/-! ## Rvalue lowering -/

/-- Map a TAST binary operator to the IR integer op of the right signedness. -/
private def intBinOf (op : TAST.BinOp) (signed : Bool) : BinOp :=
  match op with
  | .add => .add | .sub => .sub | .mul => .mul
  | .div => if signed then .sdiv else .udiv
  | .mod => if signed then .srem else .urem
  | .shl => .shl | .shr => if signed then .ashr else .lshr
  | .bitAnd => .and | .bitXor => .xor | .bitOr => .or

private def cmpOf (op : TAST.CmpOp) (signed : Bool) : CmpOp :=
  match op with
  | .eq => .eq | .ne => .ne
  | .lt => if signed then .slt else .ult
  | .le => if signed then .sle else .ule
  | .gt => if signed then .sgt else .ugt
  | .ge => if signed then .sge else .uge

private def floatCmpOf (op : TAST.CmpOp) : CmpOp :=
  match op with
  | .eq => .foeq | .ne => .fune
  | .lt => .folt | .le => .fole | .gt => .fogt | .ge => .foge

private def floatBinOf (op : TAST.BinOp) : BinOp :=
  match op with
  | .add => .fadd | .sub => .fsub | .mul => .fmul | .div => .fdiv
  | _ => .fadd

/-- Evaluate a comparison `a op b` (operands of a common type) to an `i32` 0/1. -/
private def emitCmp (h : LowerHooks) (op : TAST.CmpOp) (a b : TExpr) : LowerM Val := do
  let tags ← getTags
  match scalarTy? tags a.ty with
  | none => lowerFail a.loc "internal: comparison of non-scalar"
  | some ty =>
    let va ← h.expr a
    let vb ← h.expr b
    let va ← convTo tags a.ty b.ty va
    let vb ← convTo tags a.ty b.ty vb
    let d ← freshVReg
    let cop : CmpOp := if ty.isFloat then floatCmpOf op else cmpOf op (signedOf tags a.ty)
    emit (Inst.cmp d cop ty va vb)
    return .reg d

/-- Evaluate a binary arithmetic operation (operands already converted to the node type). -/
private def emitBin (h : LowerHooks) (op : TAST.BinOp) (e : TExpr) (a b : TExpr) : LowerM Val := do
  let tags ← getTags
  match scalarTy? tags e.ty with
  | none => lowerFail e.loc "internal: arithmetic on non-scalar"
  | some ty =>
    let va ← h.expr a
    let vb ← h.expr b
    let va ← convTo tags a.ty e.ty va
    let vb ← convTo tags b.ty e.ty vb
    let d ← freshVReg
    let bop : BinOp := if ty.isFloat then floatBinOf op else intBinOf op (signedOf tags e.ty)
    emit (Inst.bin d bop ty va vb)
    truncBitInt tags e.ty (.reg d)

/-! ## Control flow -/

/-- Continue lowering into block `l` without emitting a jump. Only valid immediately after a
    terminator (`terminate`/`h.cond`), when the current block is the empty placeholder. -/
private def continueAt (l : Label) : LowerM Unit := do
  let s ← get
  set { s with curLabel := l, curInsts := #[] }

/-- Turn the `i32` 0/1 of a comparison into a value of type `t`. -/
private def boolResult (loc : SrcLoc) (t : QType) (c : VReg) : LowerM Val := do
  let ty ← tyOf loc t
  if ty == .i32 then pure (.reg c) else emitConv .i32 ty false false (.reg c)

/-! ## Decimal floating types (task PH3-DFP-FRONT)

`_Decimal32`/`_Decimal64` values are BID bit patterns kept in SSE-class
registers (IR types `.f32`/`.f64`); a `_Decimal128` value is the address of a
16-byte temporary.  All arithmetic goes through the `__c23_bid*` runtime in
`libc/src/dfp`, so the optimizer never sees a decimal value as a binary float
and never folds it.
-/

/-- The decimal kind of a type (`none` for a non-decimal type). -/
def decOf? (t : QType) : Option DecKind :=
  match t.ty with
  | .decimal k => some k
  | _ => none

/-- The IR type a decimal value of width `k` travels in as a helper
    argument/result (the runtime represents `_Decimal32`/`_Decimal64` as
    `uint32_t`/`uint64_t` bit patterns). -/
def decIntTy (k : DecKind) : Ty := match k with | .d32 => .i32 | _ => .i64

/-- The float register type holding a `_Decimal32`/`_Decimal64` pattern. -/
def decFltTy (k : DecKind) : Ty := match k with | .d32 => .f32 | _ => .f64

/-- The decimal width suffix of a kind, as used in the `__c23_bidNN_*` helper
    names. -/
def decWidthOf (k : DecKind) : String :=
  match k with | .d32 => "32" | .d64 => "64" | .d128 => "128"

/-- A zero-initialized 16-byte temporary, 16-byte aligned (a `_Decimal128`
    value or staging slot). -/
def decTemp : LowerM Val := do
  let s ← newSlot 16 16
  pure (.slot s 0)

/-- Move a decimal pattern between its float register form and its integer
    form (a bit-preserving GP↔XMM move, selected in `CG.ISel`). -/
def decBitcast (fromTy toTy : Ty) (v : Val) : LowerM Val := do
  if fromTy == toTy then return v
  else do
    let d ← freshVReg
    emit (.conv d .bitcast fromTy toTy v)
    return .reg d

/-- Call a `__c23_bid*` helper returning `ty`. -/
def decCall (name : String) (args : List Arg) (ty : Ty) : LowerM Val := do
  let d ← freshVReg
  emit (Inst.call (CallRet.scalar d ty) (.global name 0) args false args.length)
  pure (.reg d)

/-- Call a helper that writes its result through an out pointer. -/
def decCallOut (name : String) (args : List Arg) : LowerM Unit :=
  emit (Inst.call CallRet.none (.global name 0) args false args.length)

/-- The helper name of a decimal operation at width `k`. -/
def decName (k : DecKind) (op : String) : String :=
  "__c23_bid" ++ decWidthOf k ++ "_" ++ op

/-- Binary helper name of a TAST operator (decimal arithmetic supports
    `+ - * /` only; Sema rejects the rest). -/
def decBinName (op : TAST.BinOp) : String :=
  match op with
  | .add => "add" | .sub => "sub" | .mul => "mul" | .div => "div" | _ => "add"

/-- Decimal binary arithmetic: both operands already have the node's kind. -/
def decBin (h : LowerHooks) (k : DecKind) (op : TAST.BinOp) (a b : TAST.TExpr) : LowerM Val := do
  let va ← h.expr a
  let vb ← h.expr b
  match k with
  | .d128 =>
    let d ← decTemp
    decCallOut (decName k (decBinName op))
      [Arg.scalar .i64 d, Arg.scalar .i64 va, Arg.scalar .i64 vb]
    return d
  | _ =>
    let ity := decIntTy k
    let fty := decFltTy k
    let ia ← decBitcast fty ity va
    let ib ← decBitcast fty ity vb
    let r ← decCall (decName k (decBinName op)) [Arg.scalar ity ia, Arg.scalar ity ib] ity
    decBitcast ity fty r

/-- Decimal negation (exact sign flip). -/
def decNeg (h : LowerHooks) (k : DecKind) (x : TAST.TExpr) : LowerM Val := do
  let vx ← h.expr x
  match k with
  | .d128 =>
    let d ← decTemp
    decCallOut (decName k "neg") [Arg.scalar .i64 d, Arg.scalar .i64 vx]
    pure d
  | _ =>
    let ix ← decBitcast (decFltTy k) (decIntTy k) vx
    let r ← decCall (decName k "neg") [Arg.scalar (decIntTy k) ix] (decIntTy k)
    decBitcast (decIntTy k) (decFltTy k) r

/-- The `__c23_bidNN_cmp_{sig,quiet}` result of `a ? b`:
    1 / 0 / -1, or 2 when unordered. -/
def decCmpRaw (h : LowerHooks) (k : DecKind) (sig : Bool) (a b : TAST.TExpr) : LowerM Val := do
  let va ← h.expr a
  let vb ← h.expr b
  match k with
  | .d128 =>
    decCall (decName k (if sig then "cmp_sig" else "cmp_quiet"))
      [Arg.scalar .i64 va, Arg.scalar .i64 vb] .i32
  | _ =>
    let ity := decIntTy k
    let ia ← decBitcast (decFltTy k) ity va
    let ib ← decBitcast (decFltTy k) ity vb
    decCall (decName k (if sig then "cmp_sig" else "cmp_quiet")) [Arg.scalar ity ia, Arg.scalar ity ib] .i32

/-- Decimal comparison to an `i32` 0/1.  The runtime result is 1 / 0 / -1
    (2 = unordered): `lt`/`le`/`gt`/`eq`/`ne` map onto direct integer
    comparisons; `ge` is `r ∈ {0, 1}`, i.e. `r u< 2`. -/
def decCmp (h : LowerHooks) (op : TAST.CmpOp) (a b : TAST.TExpr) (k : DecKind) : LowerM Val := do
  let sig := match op with | .eq | .ne => false | _ => true
  let r ← decCmpRaw h k sig a b
  let d ← freshVReg
  let cop : CmpOp := match op with
    | .eq => .eq | .ne => .ne
    | .lt => .slt | .le => .sle
    | .gt => .sgt
    -- `ge`: r ∈ {0, 1} (r = -1 means a < b, 2 = unordered) — `r u< 2`.
    | .ge => .ult
  let rhs : Val := match op with | .ge => .imm 2 | _ => .imm 0
  emit (Inst.cmp d cop .i32 r rhs)
  pure (.reg d)

/-- The `i32` 0/1 of "decimal value is nonzero" (NaN counts as nonzero,
    §6.3.1.2). -/
def decNonZero (h : LowerHooks) (k : DecKind) (v : Val) : LowerM Val := do
  let r ← match k with
    | .d128 =>
      let z ← decTemp
      decCall (decName k "cmp_quiet") [Arg.scalar .i64 v, Arg.scalar .i64 z] .i32
    | _ =>
      let ity := decIntTy k
      let iv ← decBitcast (decFltTy k) ity v
      decCall (decName k "cmp_quiet") [Arg.scalar (decIntTy k) iv, Arg.scalar (decIntTy k) (.imm 0)] .i32
  let d ← freshVReg
  emit (Inst.cmp d .ne .i32 r (.imm 0))
  pure (.reg d)

/-- The form a decimal value takes when passed to a `__c23_bid*` helper: a
    `_Decimal128` is the address of its 16-byte temporary, `_Decimal32`/`_Decimal64`
    travel as integer bit patterns. -/
private def decArg (k : DecKind) (v : Val) : LowerM Val := do
  match k with
  | .d128 => pure v
  | _ => decBitcast (decFltTy k) (decIntTy k) v

/-- Lower a conversion involving a decimal floating type (Sema has already
    rejected the invalid combinations). -/
private def decConv (tags : TagTable) (loc : SrcLoc) (fromTy toTy : QType) (v : Val) :
    LowerM Val := do
  match decOf? fromTy, decOf? toTy with
  | some k, some k' =>
      if k == k' then
        pure v
      else do
        let va ← decArg k v
        match k' with
        | .d128 =>
          let d ← decTemp
          decCallOut (decName k "to_bid128") [Arg.scalar .i64 d, Arg.scalar (decIntTy k) va]
          pure d
        | _ =>
          -- `__c23_bidNN_to_bidMM` takes the source width and returns the TARGET width
          let r ← decCall (decName k ("to_bid" ++ decWidthOf k')) [Arg.scalar (decIntTy k) va] (decIntTy k')
          decBitcast (decIntTy k') (decFltTy k') r
      | some k, none =>
      match irTyOf tags toTy.ty with
      | some ty =>
        if ty.isFloat then
          let fname := match ty with
            | .f32 => "to_f32" | .f64 => "to_f64" | _ => "to_f80"
          decCall (decName k fname) [Arg.scalar (decIntTy k) (← decArg k v)] ty
        else
          let raw ← decCall (decName k (if signedOf tags toTy then "to_i64" else "to_u64"))
            [Arg.scalar (decIntTy k) (← decArg k v)] .i64
          emitConv .i64 ty true (signedOf tags toTy) raw
      | none => lowerFail loc "internal: invalid decimal conversion"
    | none, some k =>
      match irTyOf tags fromTy.ty with
      | some ty =>
        if ty.isFloat then
          let fname := match ty with
            | .f32 => "from_f32" | .f64 => "from_f64" | _ => "from_f80"
          if k == .d128 then
            let d ← decTemp
            decCallOut (decName k fname) [Arg.scalar .i64 d, Arg.scalar ty v]
            pure d
          else
            let r ← decCall (decName k fname) [Arg.scalar ty v] (decIntTy k)
            decBitcast (decIntTy k) (decFltTy k) r
        else
          let v64 ← emitConv ty .i64 (signedOf tags fromTy) true v
          if k == .d128 then
            let d ← decTemp
            decCallOut (decName k (if signedOf tags fromTy then "from_i64" else "from_u64"))
              [Arg.scalar .i64 d, Arg.scalar .i64 v64]
            pure d
          else
            let r ← decCall (decName k (if signedOf tags fromTy then "from_i64" else "from_u64"))
              [Arg.scalar .i64 v64] (decIntTy k)
            decBitcast (decIntTy k) (decFltTy k) r
      | none => lowerFail loc "internal: invalid decimal conversion"
    | none, none => pure v


/-- Branch to `t` if the scalar condition `e` is nonzero, else to `f`. -/
partial def lowerCond (h : LowerHooks) (e : TExpr) (t f : Label) : LowerM Unit := do
  match e.kind with
  | .unary .logNot x => lowerCond h x f t
  | .logAnd a b =>
    let l ← freshLabel
    lowerCond h a l f
    continueAt l
    lowerCond h b t f
  | .logOr a b =>
    let l ← freshLabel
    lowerCond h a t l
    continueAt l
    lowerCond h b t f
  | .cast .toBool x => lowerCond h x t f
  | _ =>
    if let some k := decOf? e.ty then
      -- decimal condition: nonzero test via `__c23_bidNN_cmp_quiet` (NaN is nonzero).
      let nz ← decNonZero h k (← h.expr e)
      terminate (.br nz t f)
      return
    else if let some k := wideOf? e.ty then
      -- wide `_BitInt` condition: nonzero test via `__c23_bitint_eq0`.
      let nz ← wideNonZeroOf k (← h.expr e)
      terminate (.br nz t f)
      return
    else
      pure ()
    let v ← h.expr e
    let tv ← tyOf e.loc e.ty
    let c ← freshVReg
    if tv.isFloat then
      -- `f != 0.0` ordered: branch to `f` when `f == 0.0` (NaN included)
      emit (Inst.cmp c .foeq tv v (zeroOf tv))
      terminate (.br (.reg c) f t)
    else
      emit (Inst.cmp c .ne tv v (zeroOf tv))
      terminate (.br (.reg c) t f)

/-- Value of a short-circuit expression: both arms write a shared result vreg. A `void`
    result only evaluates the branch side effects (no value); an aggregate result is built
    into a fresh temporary whose address is the value. -/
private def condValue (h : LowerHooks) (e : TExpr) (c : TExpr)
    (tArm : LowerM Val) (fArm : LowerM Val) : LowerM Val := do
  let tags ← getTags
  -- a wide `_BitInt` rvalue *is* an address (of its limb buffer), so a conditional or
  -- short-circuit result of wide `_BitInt` type selects between two addresses: treat it
  -- like a scalar of type `.i64`.
  let scalarTy :=
    (irTyOf tags e.ty.ty).orElse (fun _ => if (wideOf? e.ty).isSome then some .i64 else none)
  match scalarTy with
  | some tv =>
    let d ← freshVReg
    let lT ← freshLabel
    let lF ← freshLabel
    let lE ← freshLabel
    lowerCond h c lT lF
    continueAt lT
    let vt ← tArm
    emit (Inst.copy d tv vt)
    terminate (.jmp lE)
    continueAt lF
    let vf ← fArm
    emit (Inst.copy d tv vf)
    terminate (.jmp lE)
    continueAt lE
    pure (.reg d)
  | none =>
    if e.ty.ty == .void then
      -- `void` conditional: no value, only the side effects of the taken branch.
      let lT ← freshLabel
      let lF ← freshLabel
      let lE ← freshLabel
      lowerCond h c lT lF
      continueAt lT
      discard tArm
      terminate (.jmp lE)
      continueAt lF
      discard fArm
      terminate (.jmp lE)
      continueAt lE
      pure (.imm 0)
    else
      -- Aggregate conditional: copy the selected branch into a fresh temporary.
      let info := aggInfoOf tags e.ty.ty
      let d ← freshVReg
      emit (.alloca d (.imm (info.size : Int)) info.align)
      let lT ← freshLabel
      let lF ← freshLabel
      let lE ← freshLabel
      lowerCond h c lT lF
      continueAt lT
      let vt ← tArm
      emit (Inst.memcpy (.reg d) vt info.size)
      terminate (.jmp lE)
      continueAt lF
      let vf ← fArm
      emit (Inst.memcpy (.reg d) vf info.size)
      terminate (.jmp lE)
      continueAt lE
      pure (.reg d)

/-- `p ± i` (pointer arithmetic, §6.5.6). -/
private def lowerPtrAdd (h : LowerHooks) (p i : TExpr) (negate : Bool)
    (elemSize : Option Nat) (vlaElemSize : Option TExpr) : LowerM Val := do
  let pa ← h.expr p
  let iv ← h.expr i
  let ity ← tyOf i.loc i.ty
  let iv ← emitConv ity .i64 (signedOf (← getTags) i.ty) true iv
  let step : Val ←
    match vlaElemSize with
    | some szE => h.expr szE
    | none => pure (.imm ((elemSize.getD 1 : Nat) : Int))
  let off ← freshVReg
  emit (Inst.bin off .mul .i64 iv step)
  let d ← freshVReg
  -- `p - i`: subtract the byte offset from the pointer (operands in this order).
  emit (Inst.bin d (if negate then .sub else .add) .i64 pa (.reg off))
  pure (.reg d)

/-- `a - b` in elements (§6.5.6p9). -/
private def ptrDiffOf (h : LowerHooks) (a b : TExpr)
    (elemSize : Option Nat) (vlaElemSize : Option TExpr) : LowerM Val := do
  let va ← h.expr a
  let vb ← h.expr b
  let t ← freshVReg
  emit (Inst.bin t .sub .i64 va vb)
  let step : Val ←
    match vlaElemSize with
    | some szE => h.expr szE
    | none => pure (.imm ((elemSize.getD 1 : Nat) : Int))
  let d ← freshVReg
  emit (Inst.bin d .sdiv .i64 (.reg t) step)
  pure (.reg d)

/-- An integer argument type narrower than 32 bits (`_Bool`, the `char` types, `short`,
    `unsigned short`, an enum whose underlying type is one of those, `_BitInt(N)` with
    N ≤ 16): its container IR type and how an argument of it must be extended —
    zero-extended for `_Bool` and unsigned types, sign-extended for signed types.  gcc 13
    and clang both extend such arguments to the full 32-bit register / stack slot, and
    clang-compiled callees read the whole 32-bit value, so this is the de-facto psABI
    standard for narrow integer arguments. -/
private def narrowArgOf (tags : TagTable) (t : QType) : Option (Ty × Bool) :=
  let narrow (k : IntKind) : Option (Ty × Bool) :=
    if k.size < 4 then some ((irTyOf tags (.int k)).getD .i32, k.isSigned) else none
  match t.ty with
  | .int k => narrow k
  | .enum id => match tags[id]? with
    | some ti => narrow (ti.enumUnderlying.getD .int)
    | none => none
  | _ => none

/-- One call argument: scalar by value, aggregate by address.  Integer arguments narrower
    than 32 bits are extended to 32 bits here, while the C type (and with it the signedness
    the IR type does not carry) is still known. -/
private def callArg (h : LowerHooks) (tags : TagTable) (a : TExpr) : LowerM Arg := do
  match irTyOf tags a.ty.ty with
  | some ty =>
    let v ← h.expr a
    match narrowArgOf tags a.ty with
    | some (fromTy, signed) =>
      -- `_BitInt` values keep garbage above their width in the container register
      let v ← truncBitInt tags a.ty v
      let w ← emitConv fromTy .i32 signed false v
      pure (Arg.scalar .i32 w)
    | none => pure (Arg.scalar ty v)
  | none =>
    match wideOf? a.ty with
    | some k =>
      -- a wide `_BitInt` crosses the call boundary limb-exact: canonicalize the
      -- unspecified padding bits to the boundary form (zero above bit N-1, clang's
      -- canonical form) so a foreign callee never sees garbage or a sign extension
      -- it does not reproduce
      let v ← wideBoundaryOf k (← h.expr a)
      pure (Arg.agg v (aggInfoOfX tags a.ty.ty))
    | none => pure (Arg.agg (← h.addr a) (aggInfoOfX tags a.ty.ty))

/-- A call: scalar and aggregate arguments, scalar and aggregate results. -/
private def lowerCall (h : LowerHooks) (e : TExpr) (f : TExpr) (args : List TExpr) :
    LowerM Val := do
  let tags ← getTags
  let fn ← h.expr f
  let iargs ← (args.mapM (callArg h tags))
  let (variadic, fixed) := match f.ty.ty with
    | .pointer t => match t.ty with
      | .func _ ps v _ => (v, ps.length)
      | _ => (false, args.length)
    | .func _ ps v _ => (v, ps.length)
    | _ => (false, args.length)
  let ret : CallRet ←
    match irTyOf tags e.ty.ty with
    | some ty => do
      let d ← freshVReg
      pure (CallRet.scalar d ty)
    | none =>
      if e.ty.ty == .void then
        pure CallRet.none
      else do
        let info := aggInfoOfX tags e.ty.ty
        let d ← freshVReg
        emit (.alloca d (.imm (info.size : Int)) info.align)
        pure (CallRet.agg (.reg d) info)
  emit (Inst.call ret fn iargs variadic fixed)
  match ret with
  | .scalar d _ => pure (.reg d)
  | .agg d _ => pure d
  | .none => pure (.imm 0)

/-! ## Expression lowering -/

/-- Store the scalar value `v` (of IR type `ty`) into the lvalue `lhs` at address `a`
    (bit-field aware).  A volatile integer/pointer object is stored with the atomic store
    the optimizer must keep (task PH2-FIX-VOLATILE); float objects keep the plain store. -/
private def storeScalar (lhs : TExpr) (a : Val) (ty : Ty) (v : Val) : LowerM Unit := do
  let vol := volatileLvalue lhs
  match bitFieldOf? lhs with
  | some bf => storeBitField a ty bf v vol
  | none =>
    if vol && !ty.isFloat then
      atomicStoreVal ty a v
    else
      emit (Inst.store ty a v)

/-- Store the value `v` into the lvalue `lhs` at address `a`: scalar store, bit-field
    read-modify-write, or aggregate `memcpy`. -/
private def storeInto (tags : TagTable) (lhs : TExpr) (a : Val) (v : Val) : LowerM Unit := do
  match irTyOf tags lhs.ty.ty with
  | some ty => storeScalar lhs a ty v
  | none => emit (Inst.memcpy a v (sizeOfTy tags lhs.ty))

/-- BID bit pattern of the decimal value 1 (the `++`/`--` step): the add/sub
    helpers take decimal operands, so the step must be a decimal constant,
    not the integer 1. -/
private def decOneBits (k : DecKind) : Nat :=
  match k with
  | .d32 => 0x3200000A
  | .d64 => 0x31A000000000000A
  | .d128 => 0x303E000000000000000000000000000A

/-- Lower `++`/`--` on the decimal lvalue `x` of kind `k`: a helper add/sub of the
    encoding of 1, then the result compiled back into the object. -/
private def decIncDecOf (h : LowerHooks) (tags : TagTable) (pre inc : Bool) (x : TExpr)
    (k : DecKind) : LowerM Val := do
  let a ← h.addr x
  match k with
  | .d128 =>
    let d ← decTemp
    let one ← decTemp
    storeWideConst one 2 (decOneBits k)
    decCallOut (decName k (if inc then "add" else "sub"))
      [Arg.scalar .i64 d, Arg.scalar .i64 a, Arg.scalar .i64 one]
    if pre then do
      storeInto tags x a d
      pure d
    else do
      let old ← decTemp
      emit (Inst.memcpy old a 16)
      storeInto tags x a d
      pure old
  | _ =>
    let fty := decFltTy k
    let ity := decIntTy k
    let old ← readLvalue h x
    let oldi ← decBitcast fty ity old
    let ni ← decCall (decName k (if inc then "add" else "sub"))
      [Arg.scalar ity oldi, Arg.scalar ity (.imm (decOneBits k))] ity
    let nv ← decBitcast ity fty ni
    storeScalar x a fty nv
    pure (if pre then nv else old)

/-- The scalar value of `x` tested against zero (an `i32` 0/1). -/
private def boolOf (h : LowerHooks) (x : TAST.TExpr) : LowerM Val := do
  if let some k := decOf? x.ty then
    decNonZero h k (← h.expr x)
  else if let some k := wideOf? x.ty then
    wideNonZeroOf k (← h.expr x)
  else do
    let v ← h.expr x
    let ty ← tyOf x.loc x.ty
    let c ← freshVReg
    if ty.isFloat then
      emit (Inst.cmp c .fune ty v (zeroOf ty))
    else
      emit (Inst.cmp c .ne ty v (zeroOf ty))
    pure (.reg c)

/-! ## Wide `_BitInt` operations -/

/-- A fresh zero-initialized wide temporary of `k` (the rvalue representation of a wide
    `_BitInt` value: the address of its little-endian limb buffer). -/
def wideTempOf (k : IntKind) : LowerM Val := tempOf (k.limbs * 8)

/-- The name of the binary wide `_BitInt` helper for `op`. -/
private def wideBinNameOf (op : TAST.BinOp) : String :=
  match op with
  | .add => "add" | .sub => "sub" | .mul => "mul"
  | .div => "div" | .mod => "rem"
  | .bitAnd => "and" | .bitXor => "xor" | .bitOr => "or"
  | _ => "add"

/-- Widen the scalar value `v` (of IR type `ty`, signedness `sgn`) into a fresh wide
    temporary of `k`: store it into an 8-byte staging slot and let `__c23_cast`
    sign/zero-extend it. -/
private def widenScalarOf (ty : Ty) (sgn : Bool) (k : IntKind) (v : Val) : LowerM Val := do
  let st ← tempOf 8
  emit (.store ty st v)
  let d ← wideTempOf k
  callVoid "cast" ([Arg.scalar .i64 d, Arg.scalar .i64 st,
    Arg.scalar .i32 (.imm (ty.bits : Int)),
    Arg.scalar .i32 (.imm (if sgn then 1 else 0))] ++ flagsOf k)
  pure d

/-- Narrow the wide value `a` of `k` into the scalar type `toQ` (IR type `ty`,
    signedness `sgn`): `__c23_bitint_cast` into an 8-byte staging slot, then load. -/
private def narrowScalarOf (k : IntKind) (toQ : QType) (ty : Ty) (sgn : Bool) (a : Val) :
    LowerM Val := do
  let st ← tempOf 8
  callVoid "cast" ([Arg.scalar .i64 st, Arg.scalar .i64 a] ++ flagsOf k ++
    [Arg.scalar .i32 (.imm (ty.bits : Int)),
     Arg.scalar .i32 (.imm (if sgn then 1 else 0))])
  let v ← emitLoad ty st false
  truncBitInt (← getTags) toQ v

/-- Convert the wide value `a` of `k` to the wide kind `dk` (identity for the same kind). -/
private def wideConvOf (k : IntKind) (a : Val) (dk : IntKind) : LowerM Val :=
  if k == dk then pure a else do
    let d ← wideTempOf dk
    callVoid "cast" ([Arg.scalar .i64 d, Arg.scalar .i64 a] ++ flagsOf k ++ flagsOf dk)
    pure d

/-- Convert the wide value `a` of `k` to the float type `ty`. -/
private def wideToFloatOf (k : IntKind) (ty : Ty) (a : Val) : LowerM Val := do
  let name := match ty with | .f32 => "to_f32" | .f64 => "to_f64" | _ => "to_f80"
  callOf name ([Arg.scalar .i64 a] ++ flagsOf k) ty

/-- Convert the float value `v` of type `ty` to a fresh wide temporary of `k`. -/
private def floatToWideOf (ty : Ty) (k : IntKind) (v : Val) : LowerM Val := do
  let name := match ty with | .f32 => "from_f32" | .f64 => "from_f64" | _ => "from_f80"
  let d ← wideTempOf k
  callVoid name ([Arg.scalar .i64 d, Arg.scalar ty v] ++ flagsOf k)
  pure d

/-- Convert the value `v` (of `fromQ`) to `toQ` when either side is a wide `_BitInt`. -/
private def wideConv (tags : TagTable) (fromQ toQ : QType) (v : Val) : LowerM Val := do
  match wideOf? fromQ, wideOf? toQ with
  | some k, some dk => wideConvOf k v dk
  | some k, none =>
      let ty := (irTyOf tags toQ.ty).getD .i64
      if ty.isFloat then wideToFloatOf k ty v
      else narrowScalarOf k toQ ty (signedOf tags toQ) v
  | none, some k =>
      let ty := (irTyOf tags fromQ.ty).getD .i64
      if ty.isFloat then floatToWideOf ty k v
      else widenScalarOf ty (signedOf tags fromQ) k v
  | none, none => convTo tags fromQ toQ v

/-- The `u64` value of the wide `_BitInt` operand `a` of `k` (a shift count):
    `__c23_bitint_cast` into an 8-byte staging slot, then load. -/
private def wideToU64Of (k : IntKind) (a : Val) : LowerM Val := do
  let st ← tempOf 8
  callVoid "cast" ([Arg.scalar .i64 st, Arg.scalar .i64 a] ++ flagsOf k ++
    [Arg.scalar .i32 (.imm 64), Arg.scalar .i32 (.imm 0)])
  emitLoad .i64 st false

/-- Lower a binary operation whose node type is the wide `_BitInt` kind `k` (operands
    already converted to the node type by Sema; a shift count keeps its own type). -/
private def wideBinaryOf (h : LowerHooks) (op : TAST.BinOp) (a b : TExpr) (k : IntKind) :
    LowerM Val := do
  let va ← h.expr a
  match op with
  | .shl | .shr =>
    let cnt : Val ←
      if let some kb := wideOf? b.ty then
        let vb ← h.expr b
        wideToU64Of kb vb
      else
        let vb ← h.expr b
        let bty ← tyOf b.loc b.ty
        emitConv bty .i64 (signedOf (← getTags) b.ty) true vb
    let d ← wideTempOf k
    callVoid (if op == TAST.BinOp.shl then "shl" else "shr")
      ([Arg.scalar .i64 d, Arg.scalar .i64 va, Arg.scalar .i64 cnt] ++ flagsOf k)
    pure d
  | _ =>
    let vb ← h.expr b
    let d ← wideTempOf k
    callVoid (wideBinNameOf op)
      ([Arg.scalar .i64 d, Arg.scalar .i64 va, Arg.scalar .i64 vb] ++ flagsOf k)
    pure d

/-- Lower a comparison of two wide `_BitInt` operands of the common kind `k` to an
    `i32` 0/1. -/
private def wideCmpOf (h : LowerHooks) (op : TAST.CmpOp) (a b : TExpr) (k : IntKind) :
    LowerM Val := do
  -- `__c23_bitint_cmp` compares whole limbs, so both operands must be canonical.
  let va ← wideNormOf k (← h.expr a)
  let vb ← wideNormOf k (← h.expr b)
  let r ← callOf "cmp" ([Arg.scalar .i64 va, Arg.scalar .i64 vb] ++ flagsOf k) .i32
  let d ← freshVReg
  emit (Inst.cmp d (cmpOf op true) .i32 r (.imm 0))
  pure (.reg d)

/-- The name of the unary wide `_BitInt` helper for `op` (`logNot` is handled inline). -/
private def wideUnaryNameOf (op : TAST.UnOp) : String :=
  match op with | .neg => "neg" | _ => "not"

private def wideUnaryOf (h : LowerHooks) (op : TAST.UnOp) (x : TExpr) (k : IntKind) :
    LowerM Val := do
  let vx ← h.expr x
  match op with
  | .logNot =>
    -- `__c23_bitint_eq0` tests every limb, so the operand must be canonical.
    let vx ← wideNormOf k vx
    callOf "eq0" [Arg.scalar .i64 vx, Arg.scalar .i32 (.imm (k.width : Int))] .i32
  | _ =>
    let d ← wideTempOf k
    callVoid (wideUnaryNameOf op) ([Arg.scalar .i64 d, Arg.scalar .i64 vx] ++ flagsOf k)
    pure d

/-- Lower `++`/`--` on the wide `_BitInt` lvalue `x` of kind `k`: a helper call on the
    object address, then the result copied back into the object. -/
private def wideIncDecOf (h : LowerHooks) (tags : TagTable) (pre inc : Bool) (x : TExpr)
    (k : IntKind) : LowerM Val := do
  let a ← h.addr x
  let d ← wideTempOf k
  let one ← wideTempOf k
  storeWideConst one k.limbs 1
  callVoid (if inc then "add" else "sub")
    ([Arg.scalar .i64 d, Arg.scalar .i64 a, Arg.scalar .i64 one] ++ flagsOf k)
  if pre then do
    storeInto tags x a d
    pure d
  else do
    let oldv ← wideTempOf k
    emit (Inst.memcpy oldv a (k.limbs * 8))
    storeInto tags x a d
    pure oldv

/-- Lower a cast expression: `x` converted to the node type of `e`. -/
private def lowerCast (h : LowerHooks) (e : TExpr) (kind : CastKind) (x : TExpr) :
    LowerM Val := do
  let tags ← getTags
  match kind with
  | .lvalueToRvalue => readLvalue h x
  | .funcDecay => h.addr x
  | .arrayDecay => h.addr x
  | .noop => h.expr x
  | .toVoid => do let _ ← h.expr x; pure (.imm 0)
  | .nullToPtr => pure (.imm 0)
  | .toBool => do
    -- `boolOf` yields the i32 0/1 of a `cmp`; a `_Bool` register is `i8`, so convert the
    -- comparison result to the target type.
    let v ← boolOf h x
    let tty ← tyOf e.loc e.ty
    if tty == .i32 then pure v else emitConv .i32 tty false (signedOf tags e.ty) v
  | _ =>
    let v ← h.expr x
    if (decOf? x.ty).isSome || (decOf? e.ty).isSome then
      decConv tags e.loc x.ty e.ty v
    else if (wideOf? x.ty).isSome || (wideOf? e.ty).isSome then
      wideConv tags x.ty e.ty v
    else
      match irTyOf tags x.ty.ty, irTyOf tags e.ty.ty with
      | some _, some _ => convTo tags x.ty e.ty v
      | _, _ => lowerFail e.loc "internal: cast of non-scalar"

/-- Lower the expression `e` to its value (scalar) or the address of its temporary
    (aggregate). -/
partial def lowerExpr (h : LowerHooks) (e : TExpr) : LowerM Val := do
  let tags ← getTags
  match e.kind with
  | .intConst v =>
      if let some k := wideOf? e.ty then
        let a ← wideTempOf k
        storeWideConst a k.limbs v
        pure a
      else
        pure (.imm v)
  | .floatConst f => pure (.fimm f.bits)
  | .decConst k bits =>
      if k == .d128 then do
        let a ← decTemp
        storeWideConst a 2 bits
        pure a
      else
        pure (.fimm bits)
  | .strLit s => pure (.global s 0)
  | .var _ => readLvalue h e
  | .comma a b => do let _ ← h.expr a; h.expr b
  | .assign lhs rhs => do
    if let some v ← tryAtomicAssign h lhs rhs then return v
    let v ← h.expr rhs
    let a ← h.addr lhs
    storeInto tags lhs a v
    pure v
  | .compoundAssign op lhs rhs compTy ptrElem => do
    if let some v ← tryAtomicUpdate h e then return v
    -- Sema may wrap the lvalue in a conversion cast; the object is underneath it.
    let lhs := stripCasts lhs
    if let some k := wideOf? compTy then do
      -- wide `_BitInt` compound assignment: helper call, then copy back into the object.
      let dst ← wideBinaryOf h op lhs rhs k
      let a ← h.addr lhs
      storeInto tags lhs a dst
      return dst
    if let some k := decOf? compTy then do
      -- decimal compound assignment: the helper computes the new value, then it is
      -- copied back into the object.
      let dst ← decBin h k op lhs rhs
      let a ← h.addr lhs
      storeInto tags lhs a dst
      return dst
    let a ← h.addr lhs
    let old0 ← readLvalue h lhs
    match ptrElem with
    | some sz =>
      -- pointer += / -= : old +/- sz * rhs (rhs already converted to `long`)
      let ity ← tyOf rhs.loc rhs.ty
      let iv ← h.expr rhs
      let iv ← emitConv ity .i64 (signedOf tags rhs.ty) true iv
      let off ← freshVReg
      emit (Inst.bin off .mul .i64 iv (.imm (sz : Int)))
      let r ← freshVReg
      emit (Inst.bin r (if op == TAST.BinOp.add then .add else .sub) .i64 old0 (.reg off))
      storeScalar lhs a .i64 (.reg r)
      pure (.reg r)
    | none =>
      let rv ← h.expr rhs
      let cty ← tyOf e.loc compTy
      -- read the old value at the compound-assignment type
      let oty ← tyOf lhs.loc lhs.ty
      let old ← emitConv oty cty (signedOf tags lhs.ty) (signedOf tags compTy) old0
      let r ← freshVReg
      let bop := if cty.isFloat then floatBinOf op else intBinOf op (signedOf tags compTy)
      emit (Inst.bin r bop cty old rv)
      let lty ← tyOf e.loc lhs.ty
      let back ← convTo tags compTy lhs.ty (.reg r)
      storeScalar lhs a lty back
      pure back
  | .incDec pre inc x delta => do
    if let some v ← tryAtomicUpdate h e then return v
    if let some k := wideOf? x.ty then
      -- wide `_BitInt` ++/--: helper add/sub of ±1 on the object, value = new/old temp.
      return (← wideIncDecOf h tags pre inc x k)
    if let some k := decOf? x.ty then
      return (← decIncDecOf h tags pre inc x k)
    let a ← h.addr x
    match x.ty.ty with
    | .complex k =>
      -- complex ++/-- (GNU extension): only the real part changes by ±1; the value of the
      -- expression is the old (postfix) or new (prefix) whole object, in a fresh temporary.
      let ty := (irTyOf tags (.float k)).getD .f64
      let t ← freshVReg
      emit (.alloca t (.imm (2 * k.size : Int)) k.align)
      if pre then
        pure ()
      else
        emit (Inst.memcpy (.reg t) a (2 * k.size))
      let rv ← emitLoad ty a false
      let one : Val := fOne ty
      let nv ← freshVReg
      emit (Inst.bin nv (if inc then .fadd else .fsub) ty rv one)
      emit (Inst.store ty a (.reg nv))
      if pre then
        emit (Inst.memcpy (.reg t) a (2 * k.size))
      -- The value of the expression is the whole (old/new) object: a complex rvalue
      -- *is* the address of its 2*k.size temporary, so hand that back directly.
      -- Falling through to the scalar path would fail `tyOf` on a complex type.
      return (.reg t)
    | _ => pure ()
    let old ← readLvalue h x
    let isPtr := match x.ty.ty with | .pointer _ => true | _ => false
    let xty ← tyOf x.loc x.ty
    let nv : Val ←
      if isPtr then do
        let d ← freshVReg
        emit (Inst.bin d (if inc then .add else .sub) .i64 old (.imm (delta : Int)))
        pure (.reg d)
      else do
        let one : Val := if xty.isFloat then fOne xty else .imm 1
        let d ← freshVReg
        if xty.isFloat then
          emit (Inst.bin d (if inc then .fadd else .fsub) xty old one)
        else
          emit (Inst.bin d (if inc then .add else .sub) xty old one)
        truncBitInt tags x.ty (.reg d)
    if pre then
      storeInto tags x a nv
      pure nv
    else do
      storeInto tags x a nv
      pure old
  | .unary op x => do
    if let some k := decOf? x.ty then
      match op with
      | .neg => decNeg h k x
      | .logNot => do
        let nz ← decNonZero h k (← h.expr x)
        let d ← freshVReg
        emit (Inst.cmp d .eq .i32 nz (.imm 0))
        pure (.reg d)
      | _ => lowerFail e.loc "internal: invalid decimal unary operator"
    else if let some k := wideOf? x.ty then
      wideUnaryOf h op x k
    else do
      let v ← h.expr x
      let ty ← tyOf e.loc e.ty
      match op with
      | .neg =>
        let d ← freshVReg
        if ty.isFloat then
          emit (Inst.un d .fneg ty v)
        else
          emit (Inst.bin d .sub ty (zeroOf ty) v)
        truncBitInt tags e.ty (.reg d)
      | .bitNot =>
        let d ← freshVReg
        emit (Inst.un d .not ty v)
        truncBitInt tags e.ty (.reg d)
      | .logNot =>
        -- compare by the operand's own type (the result type is always i32)
        let xty ← tyOf x.loc x.ty
        let d ← freshVReg
        if xty.isFloat then
          emit (Inst.cmp d .foeq xty v (zeroOf xty))
        else
          emit (Inst.cmp d .eq xty v (zeroOf xty))
        pure (.reg d)
  | .addrOf x => h.addr x
  | .deref _ => readLvalue h e
  | .member _ _ _ => readLvalue h e
  | .cond c t2 e2 => condValue h e c (h.expr t2) (h.expr e2)
  | .logAnd a b => condValue h e a (boolOf h b) (pure (.imm 0))
  | .logOr a b => condValue h e a (pure (.imm 1)) (boolOf h b)
  | .binary op a b =>
      if let some k := decOf? e.ty then
        decBin h k op a b
      else if let some k := wideOf? e.ty then
        wideBinaryOf h op a b k
      else
        emitBin h op e a b
  | .cmp op a b =>
      if let some k := decOf? a.ty then
        decCmp h op a b k
      else if let some k := wideOf? a.ty then
        wideCmpOf h op a b k
      else
        emitCmp h op a b
  | .call f args => lowerCall h e f args
  | .builtin b args => h.builtin b args e.ty e.loc
  | .cast kind x => lowerCast h e kind x
  | .ptrAdd p i negate elemSize vlaElemSize => lowerPtrAdd h p i negate elemSize vlaElemSize
  | .ptrDiff a b elemSize vlaElemSize => ptrDiffOf h a b elemSize vlaElemSize
  | .compoundLit _ _ => readLvalue h e
  | .vlaSizeof sz =>
    -- `sizeof` of a VLA object: reuse the size lowered at its declaration (recorded there by
    -- `lowerStmt` under `vlaSizeKey`), so the size expression is evaluated exactly once
    -- (§6.7.6.3) and its side effects do not repeat.  Fall back to lowering the expression
    -- for `sizeof` of a VLA *type* (no declaration lowered it; C evaluates that expression).
    match (← get).labelMap[vlaSizeKey sz]? with
    | some v => pure (.reg v)
    | none => h.expr sz
  | .vaArg ap => do
    let a ← h.expr ap
    match irTyOf tags e.ty.ty with
    | some t => do
      let d ← freshVReg
      emit (Inst.vaArg d t a)
      pure (.reg d)
    | none => do
      let info := aggInfoOf tags e.ty.ty
      let d ← freshVReg
      emit (.alloca d (.imm (info.size : Int)) info.align)
      emit (Inst.vaArgAgg (.reg d) info a)
      pure (.reg d)
  -- phase 2 (GNU): IR.LowerGnu (task PH2-GNU-EXPR)
  | .stmtExpr body result => lowerStmtExpr h e body result

end C23.IR
