/-
  C23.IR.LowerAtomic — lowering of atomics (phase 2, ELEC-500; docs/PHASE2.md §Atomics).
  * `_Atomic`-qualified lvalues: reads become `Inst.atomicLoad`, simple assignment
    `Inst.atomicStore`, compound assignment / `++` / `--` on integers and pointers
    `Inst.atomicRMW` (add/sub/and/or/xor) and for the remaining operators a `cmpxchg` loop.
    The `try…` functions return `none` when the expression is not atomic (or of a type we do
    not lower atomically, e.g. floating), and the caller (IR.LowerExpr) then uses the
    ordinary path.
  * `TAST.Builtin.atomic*` (from Sema.Atomic): load/store/exchange/cmpxchg/fetch-op/fence/
    test-and-set/clear/is-lock-free (sizes 1, 2, 4, 8 are lock-free).
  All operations are sequentially consistent (memory-order arguments are evaluated and ignored).
-/
import C23.IR.LowerMonad

namespace C23.IR
open C23.TAST

/-! ## Helpers -/

/-- The lvalue under conversions: the expression itself. -/
private partial def stripCasts (e : TExpr) : TExpr :=
  match e.kind with
  | .cast _ x => stripCasts x
  | _ => e

/-- Type of the object a pointer expression points to. -/
private def pointeeTy (loc : SrcLoc) (p : TExpr) : LowerM Ty := do
  match p.ty with
  | .mk (.pointer elem) _ => tyOf loc elem
  | _ => tyOf loc p.ty

/-- Is `t` a signed integer/enum type? -/
private def signedOf (_tags : TagTable) (t : QType) : Bool :=
  match t.ty with
  | .int k => k.isSigned
  | _ => false

/-- `AtomicRMWOp` of an atomic fetch operation. -/
private def rmwOfAtomic : AtomicOp → AtomicRMWOp
  | .add => .add | .sub => .sub | .and => .and | .or => .or | .xor => .xor | .nand => .nand

/-- IR bin op of an atomic fetch operation (for computing the new value). -/
private def binOfAtomic : AtomicOp → BinOp
  | .add => .add | .sub => .sub | .and => .and | .or => .or | .xor => .xor | .nand => .and

/-- `atomicStore ty addr v` through a fresh copy of the value: the backend lowers
    `atomicStore` to `xchg mem, reg`, which leaves the *old* memory value in the
    value's register.  Storing a copy keeps every other vreg intact no matter what
    the optimizer keeps live across the store (task PH2-FIX-VOLATILE). -/
def atomicStoreVal (ty : Ty) (addr : Val) (v : Val) : LowerM Unit := do
  match v with
  | .reg _ =>
    let t ← freshVReg
    emit (Inst.copy t ty v)
    emit (Inst.atomicStore ty addr (.reg t))
  | _ => emit (Inst.atomicStore ty addr v)

/-- `atomicRMW dst op ty addr v` through a fresh copy of the value operand: the RMW
    leaves its result (the old memory value) in the value's register, so the operand
    must be a dead vreg. -/
def atomicRmwVal (dst : VReg) (op : AtomicRMWOp) (ty : Ty) (addr : Val) (v : Val) :
    LowerM Unit := do
  match v with
  | .reg _ =>
    let t ← freshVReg
    emit (Inst.copy t ty v)
    emit (Inst.atomicRMW dst op ty addr (.reg t))
  | _ => emit (Inst.atomicRMW dst op ty addr v)

/-- Direct `atomicRMW` for a compound assignment operator (`none` = CAS loop). -/
private def rmwOp? : TAST.BinOp → Option AtomicRMWOp
  | .add => some .add | .sub => some .sub
  | .bitAnd => some .and | .bitOr => some .or | .bitXor => some .xor
  | _ => none

/-- IR bin op of a compound assignment operator at the computation type. -/
private def intBinOf (op : TAST.BinOp) (signed : Bool) : BinOp :=
  match op with
  | .add => .add | .sub => .sub | .mul => .mul
  | .div => if signed then .sdiv else .udiv
  | .mod => if signed then .srem else .urem
  | .shl => .shl
  | .shr => if signed then .ashr else .lshr
  | .bitAnd => .and | .bitXor => .xor | .bitOr => .or

/-- Integer conversion between IR types (no floats: callers exclude them). -/
private def emitConv (fromTy toTy : Ty) (fromSigned _toSigned : Bool) (a : Val) : LowerM Val := do
  if fromTy == toTy then
    return a
  let d ← freshVReg
  let op : ConvOp :=
    if toTy.size < fromTy.size then .trunc else if fromSigned then .sext else .zext
  emit (.conv d op fromTy toTy a)
  return .reg d

/-! ## volatile-qualified lvalues (task PH2-FIX-VOLATILE) -/

/-- Is the lvalue `e` an access to a volatile-qualified object?  The qualifier of the
    *object* stays visible in the expression tree: a volatile variable, a dereference of
    a pointer-to-volatile (the pointee's qualifiers are kept on the `deref` node), or a
    member access into a volatile object (the record's volatility is visible in the base
    expression; the member's own qualifiers are the member's).  Conversions are looked
    through, so an lvalue under a cast keeps the underlying object's volatility. -/
partial def volatileLvalue (e : TExpr) : Bool :=
  if e.ty.quals.volatile then true
  else match e.kind with
    | .cast _ x => volatileLvalue x
    | .member base _ _ => volatileLvalue base
    | _ => false

/-! ## `_Atomic`-qualified lvalues -/

/-- Read of an lvalue (`lvalueToRvalue`); `none` = not atomic. -/
def tryAtomicRead (h : LowerHooks) (lv : TExpr) : LowerM (Option Val) := do
  if !lv.ty.quals.atomic then
    return none
  let ty ← tyOf lv.loc lv.ty
  if ty.isFloat then
    return none
  let a ← h.addr lv
  let v ← freshVReg
  emit (.atomicLoad v ty a)
  return some (.reg v)

/-- `lhs = rhs`; `none` = not atomic. -/
def tryAtomicAssign (h : LowerHooks) (lhs rhs : TExpr) : LowerM (Option Val) := do
  let lhs := stripCasts lhs
  if !lhs.ty.quals.atomic then
    return none
  let ty ← tyOf lhs.loc lhs.ty
  if ty.isFloat then
    return none
  let tags ← getTags
  let a ← h.expr rhs
  let vty ← tyOf rhs.loc rhs.ty
  let a ← emitConv vty ty (signedOf tags rhs.ty) (signedOf tags lhs.ty) a
  let addr ← h.addr lhs
  atomicStoreVal ty addr a
  return some a

/-- The whole `compoundAssign` / `incrDecr` node `e`; `none` = not atomic. -/
def tryAtomicUpdate (h : LowerHooks) (e : TExpr) : LowerM (Option Val) := do
  match e.kind with
  | .compoundAssign op lhs rhs compTy ptrElemSize =>
    let lhs := stripCasts lhs
    if !lhs.ty.quals.atomic then
      return none
    let ty ← tyOf lhs.loc lhs.ty
    if ty.isFloat then
      return none
    let tags ← getTags
    let a ← h.expr rhs
    let addr ← h.addr lhs
    match ptrElemSize with
    | some sz =>
      -- pointer += / -=: `rhs` is the element count (already `long`); scale to bytes
      let off ←
        if sz == 1 then
          pure a
        else do
          let d ← freshVReg
          emit (Inst.bin d .mul .i64 a (.imm (sz : Int)))
          pure (.reg d)
      let old ← freshVReg
      atomicRmwVal old (if op == TAST.BinOp.add then .add else .sub) .i64 addr off
      let nv ← freshVReg
      emit (Inst.bin nv (if op == TAST.BinOp.add then .add else .sub) .i64 (.reg old) off)
      pure (some (.reg nv))
    | none =>
      let vty ← tyOf rhs.loc rhs.ty
      let v' ← emitConv vty ty (signedOf tags rhs.ty) (signedOf tags lhs.ty) a
      match rmwOp? op with
      | some rmw =>
        -- `*lhs op= v'`: for add/sub/and/or/xor the narrow-width arithmetic is the same as the
        -- promote-compute-truncate sequence, so a single RMW at the object's width suffices.
        let old ← freshVReg
        atomicRmwVal old rmw ty addr v'
        let nv ← freshVReg
        emit (Inst.bin nv (intBinOf op (signedOf tags compTy)) ty (.reg old) v')
        pure (some (.reg nv))
      | none =>
        -- mul/div/mod/shifts: `old = *addr; new = (compTy)old op v; CAS` until it succeeds
        let ct ← tyOf e.loc compTy
        let c ← emitConv vty ct (signedOf tags rhs.ty) (signedOf tags compTy) a
        let lTop ← freshLabel
        let lDone ← freshLabel
        startBlock lTop
        let old ← freshVReg
        emit (.atomicLoad old ty addr)
        let oldC ← emitConv ty ct (signedOf tags lhs.ty) (signedOf tags compTy) (.reg old)
        let newC ← freshVReg
        emit (Inst.bin newC (intBinOf op (signedOf tags compTy)) ct oldC c)
        let newL ← emitConv ct ty (signedOf tags compTy) (signedOf tags lhs.ty) (.reg newC)
        let d ← freshVReg
        emit (.cmpxchg d ty addr (.reg old) newL)
        let cc ← freshVReg
        emit (Inst.cmp cc .eq ty (.reg d) (.reg old))
        terminate (.br (.reg cc) lDone lTop)
        startBlock lDone
        pure (some newL)
  | _ => pure none

/-! ## `TAST.Builtin.atomic*` -/

def lowerAtomicBuiltin (h : LowerHooks) (b : Builtin) (args : List TExpr) (ty : QType)
    (loc : SrcLoc) : LowerM Val := do
  let tags ← getTags
  match b, args with
  | .atomicLoad, [p, ord] => do
    let _ ← h.expr ord
    let t ← pointeeTy p.loc p
    let a ← h.expr p
    -- floats: no locked FP RMW exists and the CG atomic ops are integer-only;
    -- aligned float loads/stores on x86-64 are atomic, so use the plain ones
    if t.isFloat then
      let v ← freshVReg
      emit (Inst.load v t a)
      pure (.reg v)
    else
      let v ← freshVReg
      emit (.atomicLoad v t a)
      pure (.reg v)
  | .atomicStore, [p, v, ord] => do
    let v ← h.expr v
    let a ← h.expr p
    let _ ← h.expr ord
    let t ← pointeeTy p.loc p
    if t.isFloat then
      emit (Inst.store t a v)
    else
      atomicStoreVal t a v
    pure (.imm 0)
  | .atomicExchange, [p, v, ord] => do
    let _ ← h.expr ord
    let v ← h.expr v
    let a ← h.expr p
    let t ← pointeeTy p.loc p
    let d ← freshVReg
    atomicRmwVal d .xchg t a v
    pure (.reg d)
  | .atomicFetch op ff, [p, v, ord] => do
    let _ ← h.expr ord
    let v ← h.expr v
    let a ← h.expr p
    let t ← pointeeTy p.loc p
    -- pointer arithmetic on an atomic pointer object: the value is an element count;
    -- scale to bytes (the object type is the pointee of `p`, not `p` itself)
    let v' ←
      match p.ty with
      | .mk (.pointer obj) _ =>
        match obj.ty with
        | .pointer elem =>
          let sz := (elem.ty.sizeOf? tags).getD 0
          if sz <= 1 then
            pure v
          else do
            let d ← freshVReg
            emit (Inst.bin d .mul .i64 v (.imm (sz : Int)))
            pure (.reg d)
        | _ => pure v
      | _ => pure v
    let d ← freshVReg
    atomicRmwVal d (rmwOfAtomic op) t a v'
    if ff then
      pure (.reg d)
    else
      let nv ← freshVReg
      if op matches .nand then
        let t1 ← freshVReg
        emit (Inst.bin t1 .and t (.reg d) v')
        emit (Inst.un nv .not t (.reg t1))
      else
        emit (Inst.bin nv (binOfAtomic op) t (.reg d) v')
      pure (.reg nv)
  | .atomicCmpxchg _, [p, ep, want, so, fo] => do
    let a ← h.expr p
    let t ← pointeeTy p.loc p
    let want ← h.expr want
    let ea ← h.expr ep
    let et ← pointeeTy ep.loc ep
    let ev ← freshVReg
    emit (Inst.load ev et ea)
    let _ ← h.expr so
    let _ ← h.expr fo
    let d ← freshVReg
    emit (.cmpxchg d t a (.reg ev) want)
    -- C11: on failure the current value is written back to `*expectedPtr` (on success the
    -- loaded expected value equals the old value, so an unconditional store is equivalent)
    emit (Inst.store et ea (.reg d))
    if ty.ty == CType.boolT then
      let c ← freshVReg
      emit (Inst.cmp c .eq t (.reg d) (.reg ev))
      -- the builtin's declared result type is `bool` (i8); `cmp` yields i32
      let bt ← tyOf loc ty
      emitConv .i32 bt false false (.reg c)
    else
      pure (.reg d)
  | .atomicTestAndSet, [p, ord] => do
    let _ ← h.expr ord
    let t ← pointeeTy p.loc p
    let a ← h.expr p
    let d ← freshVReg
    emit (.atomicRMW d .xchg t a (.imm 1))
    let r ← freshVReg
    emit (Inst.cmp r .ne t (.reg d) (.imm 0))
    -- the builtin's declared type is `bool` (i8); `cmp` yields i32
    let bt ← tyOf loc ty
    emitConv .i32 bt false false (.reg r)
  | .atomicClear, [p, ord] => do
    let _ ← h.expr ord
    let t ← pointeeTy p.loc p
    let a ← h.expr p
    emit (.atomicStore t a (.imm 0))
    pure (.imm 0)
  | .atomicFence so, args => do
    let _ ← args.mapM h.expr
    emit (.fence so)
    pure (.imm 0)
  | .atomicIsLockFree, _ => pure (.imm 0)   -- Sema folds this to a constant
  | _, _ => lowerFail loc s!"internal: bad atomic builtin {repr b}"

end C23.IR
