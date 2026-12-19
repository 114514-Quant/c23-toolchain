/-
  C23.Sema.Atomic — atomic builtins (phase 2, ELEC-500; docs/PHASE2.md §Atomics).
  Type-checks calls of the GCC/Clang atomic builtins and maps them onto `TAST.Builtin.atomic*`:
  `__atomic_load_n/store_n/exchange_n/compare_exchange_n/thread_fence/signal_fence/test_and_set/
  clear/always_lock_free/is_lock_free/fetch_<op>/<op>_fetch` and the generic pointer forms
  `__atomic_load/store/exchange/compare_exchange`, the `__c11_atomic_*` family used by
  `<stdatomic.h>`, and the legacy `__sync_*` family (sequentially consistent).
  Arguments are converted as GCC does: value arguments to the pointee type, memory orders to
  `int`. Every memory order is implemented sequentially consistent — the order arguments are
  evaluated (for their side effects) and ignored by lowering.

  Called from `Sema.Expr` for any undeclared callee whose name starts with `__atomic_`,
  `__c11_atomic_` or `__sync_`.

  CONTRACT STATUS: complete (task PH2-ATOMIC).
-/
import C23.Sema.Env
import C23.Sema.ExprOps

namespace C23.Sema
open C23.TAST

/-- Is `name` routed to `checkAtomicBuiltin`? -/
def isAtomicBuiltinName (name : String) : Bool :=
  name.startsWith "__atomic_" || name.startsWith "__c11_atomic_" || name.startsWith "__sync_"

private def voidQ : QType := CType.void.q

private def needArgs (n : Nat) (name : String) (args : List AST.Expr) (loc : SrcLoc) :
    SemaM Unit :=
  if args.length != n then
    semaFail loc s!"'{name}' expects {n} argument(s), got {args.length}"
  else
    pure ()

/-- At least `n` arguments (the `__sync_*` builtins accept an optional trailing barrier argument). -/
private def needMinArgs (n : Nat) (name : String) (args : List AST.Expr) (loc : SrcLoc) :
    SemaM Unit :=
  if args.length < n then
    semaFail loc s!"'{name}' expects at least {n} argument(s), got {args.length}"
  else
    pure ()

/-- A pointer argument: returns the rvalue and its pointee type. -/
private def ptrArg (h : SemaHooks) (name : String) (a : AST.Expr) (loc : SrcLoc) :
    SemaM (TExpr × QType) := do
  let p ← h.rvalue a
  match p.ty.ty with
  | .pointer pt => pure (p, pt)
  | _ => semaFail loc s!"'{name}' expects a pointer argument"

/-- A memory-order argument: converted to `int` (lowering evaluates and ignores it). -/
private def orderArg (h : SemaHooks) (a : AST.Expr) (loc : SrcLoc) : SemaM TExpr :=
  return convertInt (← h.rvalue a) CType.intT.q

/-- A value argument converted to the pointee type `elem`. -/
private def valArg (h : SemaHooks) (a : AST.Expr) (elem : QType) (loc : SrcLoc) : SemaM TExpr :=
  return ← h.convertAssign (← h.rvalue a) elem.unqual loc

/-- Atomic load/store work on scalar objects. -/
private def checkScalar (name : String) (elem : QType) (loc : SrcLoc) : SemaM Unit :=
  match elem.ty with
  | .int _ | .float _ | .nullptrT | .pointer _ | .enum _ => pure ()
  | _ => semaFail loc s!"'{name}' is not supported for this type"

/-- Read-modify-write atomics work on integers and pointers only (x86 has no locked FP RMW and
    there is no libatomic to fall back to). -/
private def checkRmw (name : String) (elem : QType) (loc : SrcLoc) : SemaM Unit :=
  if elem.ty.isFloating then
    semaFail loc s!"'{name}' on floating-point atomics is not supported"
  else
    pure ()

/-- `__atomic_fetch_<op>` / `__atomic_<op>_fetch` / `__sync_fetch_and_<op>` / `__sync_<op>_and_fetch`
    → (operation, fetch-first?). -/
private def fetchName? (name : String) : Option (AtomicOp × Bool) :=
  let fetchFirst := name.startsWith "__atomic_fetch_" || name.startsWith "__sync_fetch_and_"
  match name with
  | "__atomic_fetch_add" | "__atomic_add_fetch" | "__c11_atomic_fetch_add"
  | "__sync_fetch_and_add" | "__sync_add_and_fetch" => some (.add, fetchFirst)
  | "__atomic_fetch_sub" | "__atomic_sub_fetch" | "__c11_atomic_fetch_sub"
  | "__sync_fetch_and_sub" | "__sync_sub_and_fetch" => some (.sub, fetchFirst)
  | "__atomic_fetch_and" | "__atomic_and_fetch" | "__c11_atomic_fetch_and"
  | "__sync_fetch_and_and" | "__sync_and_and_fetch" => some (.and, fetchFirst)
  | "__atomic_fetch_or" | "__atomic_or_fetch" | "__c11_atomic_fetch_or"
  | "__sync_fetch_and_or" | "__sync_or_and_fetch" => some (.or, fetchFirst)
  | "__atomic_fetch_xor" | "__atomic_xor_fetch" | "__c11_atomic_fetch_xor"
  | "__sync_fetch_and_xor" | "__sync_xor_and_fetch" => some (.xor, fetchFirst)
  | "__atomic_fetch_nand" | "__atomic_nand_fetch" | "__c11_atomic_fetch_nand"
  | "__sync_fetch_and_nand" | "__sync_nand_and_fetch" => some (.nand, fetchFirst)
  | _ => none

/-- The `__sync` family is sequentially consistent. -/
private def seqCst : TExpr := intConstOf 5

/-- `__atomic_always_lock_free` / `__atomic_is_lock_free` / `__c11_atomic_is_lock_free`. -/
private def isLockFreeName (name : String) : Bool :=
  name = "__atomic_always_lock_free" || name = "__atomic_is_lock_free" ||
    name = "__c11_atomic_is_lock_free"

/-- `__atomic_thread_fence` / `__atomic_signal_fence` / `__c11_atomic_thread_fence` /
    `__c11_atomic_signal_fence`. -/
private def isFenceName (name : String) : Bool :=
  name = "__atomic_thread_fence" || name = "__atomic_signal_fence" ||
    name = "__c11_atomic_thread_fence" || name = "__c11_atomic_signal_fence"

/-- A compound literal `(T){v}` — an unnamed automatic object initialised with `v`. -/
private def tempObject (elem : QType) (v : TExpr) : SemaM TExpr := do
  let id ← newLocal { name := ".Latomic", ty := elem.unqual,
                      align := (elem.ty.alignOf? (← get).tags).getD 1 }
  return mkExpr (.compoundLit (.local id) (TInit.mk false [.store 0 v none])) elem.unqual v.loc

/-- `__atomic_*` / `__c11_atomic_*` / `__sync_*` builtin calls (see the module header). -/
def checkAtomicBuiltin (h : SemaHooks) (name : String) (args : List AST.Expr) (loc : SrcLoc) :
    SemaM TExpr := do
  -- lock-free predicates: constant-folded. On x86_64 every aligned 1/2/4/8-byte access is
  -- lock-free; nothing wider is (no cmpxchg16b code generation).
  if isLockFreeName name then
    if args.isEmpty then semaFail loc s!"'{name}' expects a size argument"
    let sz ← h.constInt args[0]!
    let ok := sz == 1 || sz == 2 || sz == 4 || sz == 8
    return mkExpr (.intConst (if ok then 1 else 0)) CType.boolT.q loc
  -- fetch-modify builtins: (ptr, value, order) → old / new value
  if let some (op, fetchFirst) := fetchName? name then
    let sync := name.startsWith "__sync_"
    if sync then needMinArgs 2 name args loc else needArgs 3 name args loc
    let (p, pt) ← ptrArg h name args[0]! loc
    checkRmw name pt loc
    let elem : QType := if pt.ty.isPointer then CType.longT.q else pt.unqual
    let v ← valArg h args[1]! elem loc
    let o ← if sync then pure seqCst else orderArg h args[2]! loc
    return mkExpr (.builtin (.atomicFetch op fetchFirst) [p, v, o]) pt.unqual loc
  -- fences: (order) → void
  if isFenceName name then
    needArgs 1 name args loc
    let _ ← orderArg h args[0]! loc
    return mkExpr (.builtin (.atomicFence (name = "__atomic_signal_fence" ||
      name = "__c11_atomic_signal_fence")) [intConstOf 5]) CType.void.q loc
  match name with
  | "__atomic_load_n" | "__c11_atomic_load" =>
    needArgs 2 name args loc
    let (p, pt) ← ptrArg h name args[0]! loc
    checkScalar name pt loc
    let o ← orderArg h args[1]! loc
    return mkExpr (.builtin .atomicLoad [p, o]) pt.unqual loc
  | "__atomic_store_n" | "__c11_atomic_store" =>
    needArgs 3 name args loc
    let (p, pt) ← ptrArg h name args[0]! loc
    checkScalar name pt loc
    let v ← valArg h args[1]! pt loc
    let o ← orderArg h args[2]! loc
    return mkExpr (.builtin .atomicStore [p, v, o]) voidQ loc
  | "__atomic_exchange_n" | "__c11_atomic_exchange" =>
    needArgs 3 name args loc
    let (p, pt) ← ptrArg h name args[0]! loc
    checkRmw name pt loc
    let v ← valArg h args[1]! pt loc
    let o ← orderArg h args[2]! loc
    return mkExpr (.builtin .atomicExchange [p, v, o]) pt.unqual loc
  | "__atomic_compare_exchange_n" | "__atomic_compare_exchange" =>
    -- (ptr, expectedPtr, desired[, desiredPtr], weak, succ, fail) → bool
    needArgs 6 name args loc
    let (p, pt) ← ptrArg h name args[0]! loc
    checkRmw name pt loc
    let (ep, _) ← ptrArg h name args[1]! loc
    let d ←
      if name = "__atomic_compare_exchange" then
        let (dp, _) ← ptrArg h name args[2]! loc
        pure (mkExpr (.deref dp) pt loc)
      else
        valArg h args[2]! pt loc
    let weak ← h.constInt args[3]!
    let o1 ← orderArg h args[4]! loc
    let o2 ← orderArg h args[5]! loc
    pure (mkExpr (.builtin (.atomicCmpxchg (weak != 0)) [p, ep, d, o1, o2]) CType.boolT.q loc)
  | "__atomic_test_and_set" =>
    needArgs 2 name args loc
    let (p, _) ← ptrArg h name args[0]! loc
    let _ ← orderArg h args[1]! loc
    pure (mkExpr (.builtin .atomicTestAndSet [p, seqCst]) CType.boolT.q loc)
  | "__atomic_clear" =>
    needArgs 2 name args loc
    let (p, _) ← ptrArg h name args[0]! loc
    let _ ← orderArg h args[1]! loc
    pure (mkExpr (.builtin .atomicClear [p, seqCst]) voidQ loc)
  | "__atomic_thread_fence" | "__atomic_signal_fence" =>
    needArgs 1 name args loc
    let _ ← orderArg h args[0]! loc
    pure (mkExpr (.builtin (.atomicFence (name = "__atomic_signal_fence")) [seqCst]) voidQ loc)
  | "__sync_synchronize" =>
    needArgs 0 name args loc
    pure (mkExpr (.builtin (.atomicFence false) [seqCst]) voidQ loc)
  | "__sync_lock_test_and_set" =>
    needArgs 2 name args loc
    let (p, pt) ← ptrArg h name args[0]! loc
    checkRmw name pt loc
    let elem : QType := if pt.ty.isPointer then CType.longT.q else pt.unqual
    let v ← valArg h args[1]! elem loc
    pure (mkExpr (.builtin .atomicExchange [p, v, seqCst]) pt.unqual loc)
  | "__atomic_load" =>
    needArgs 3 name args loc
    let (p, pt) ← ptrArg h name args[0]! loc
    checkScalar name pt loc
    let (mp, _) ← ptrArg h name args[1]! loc
    let o ← orderArg h args[2]! loc
    let v := mkExpr (.builtin .atomicLoad [p, o]) pt.unqual loc
    pure (mkExpr (.assign (mkExpr (.deref mp) pt loc) v) voidQ loc)
  | "__atomic_store" =>
    needArgs 3 name args loc
    let (p, pt) ← ptrArg h name args[0]! loc
    checkScalar name pt loc
    let (vp, _) ← ptrArg h name args[1]! loc
    let o ← orderArg h args[2]! loc
    let v := mkExpr (.deref vp) pt loc
    pure (mkExpr (.builtin .atomicStore [p, v, o]) voidQ loc)
  | "__atomic_exchange" =>
    needArgs 4 name args loc
    let (p, pt) ← ptrArg h name args[0]! loc
    checkRmw name pt loc
    let (vp, _) ← ptrArg h name args[1]! loc
    let (rp, _) ← ptrArg h name args[2]! loc
    let o ← orderArg h args[3]! loc
    let v := mkExpr (.deref vp) pt loc
    let old := mkExpr (.builtin .atomicExchange [p, v, o]) pt.unqual loc
    let st := mkExpr (.assign (mkExpr (.deref rp) pt loc) old) pt.unqual loc
    pure (mkExpr (.comma st old) pt.unqual loc)
  | "__sync_bool_compare_and_swap" | "__sync_val_compare_and_swap" =>
    needArgs 3 name args loc
    let (p, pt) ← ptrArg h name args[0]! loc
    checkRmw name pt loc
    let expected ← valArg h args[1]! pt.unqual loc
    let tmp ← tempObject pt.unqual expected
    let ep := mkExpr (.addrOf tmp) (CType.pointer pt.unqual).q loc
    let desired ← valArg h args[2]! pt.unqual loc
    if name = "__sync_bool_compare_and_swap" then
      pure (mkExpr (.builtin (.atomicCmpxchg true) [p, ep, desired, seqCst, seqCst]) CType.boolT.q loc)
    else
      pure (mkExpr (.builtin (.atomicCmpxchg false) [p, ep, desired, seqCst, seqCst]) pt.unqual loc)
  | _ => semaFail loc s!"atomic builtin '{name}' is not supported yet"

end C23.Sema
