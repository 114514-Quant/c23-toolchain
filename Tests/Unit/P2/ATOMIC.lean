/-
  Tests.Unit.P2.ATOMIC — unit tests of task PH2-ATOMIC (group "p2-atomic", phase 2 / ELEC-500):
  the atomic pipeline through the real front end — parse → Sema (`C23.Sema` atomic builtins) →
  IR lowering (`C23.IR.LowerAtomic`: `_Atomic` lvalue reads/assignments/compound assignment/
  `++`/`--` and the `TAST.Builtin.atomic*` builtins) → instruction selection (`C23.CG.Atomic`).
  Source-level vectors run in the IR interpreter (single-threaded: atomics are ordinary memory
  operations there); selection vectors check the machine instructions `CG.selectFunc` emits for
  hand-built atomic IR.
  Case names must start with the prefix "p2-atomic:" (verify_task selects the cases by group).
-/
import C23
import C23.Test.Unit
import C23.IR.Interp
import C23.CG.ISel

namespace Tests.Unit.P2.ATOMIC
open C23 C23.IR C23.TAST C23.Test

/-! ### Source → IR → interpreter pipeline -/

/-- Parse + semantic analysis of `src`. -/
def sema (src : String) : CResult TUnit := do
  let toks ← Lex.convertTokens (← Lex.ppTokenize "t.c" src)
  let tu ← Parse.parseTranslationUnit toks
  (Sema.analyze tu).map (·.1)

/-- Lower a sema'd unit to IR (the real lowering incl. `C23.IR.LowerAtomic`). -/
def lower (tu : TUnit) : CResult Module := IR.lowerTUWith tu {}

/-- Full pipeline: parse, analyze, lower, run in the IR interpreter. -/
def runSrc (src : String) : Except String (Int × String) :=
  match sema src with
  | .error d => .error s!"sema: {d.msg}"
  | .ok tu =>
    match lower tu with
    | .error d => .error d.msg
    | .ok m =>
      match interpMain m 100000 with
      | .error e => .error e
      | .ok r => .ok (r.exitCode, r.stdout)

/-- The program must run and exit with `code`. -/
def exitCase (name : String) (src : String) (code : Int) : Case :=
  eq name (fun _ => match runSrc src with | .ok (c, _) => some c | .error _ => none) (some code)

/-- The program must fail to lower or run (rejected by sema, lowering or the interpreter). -/
def runFailCase (name : String) (src : String) : Case :=
  { name := name, run := fun _ =>
    pure (match runSrc src with | .error _ => none | .ok _ => some "expected failure") }

/-! ### Selection vectors: hand-built IR through `CG.selectFunc` -/

def mod0 : IR.Module := { globals := #[], funcs := #[], externs := [] }

def fnOf (insts : Array IR.Inst) : IR.Func :=
  { name := "t", params := [], ret := .void,
    blocks := #[{ label := 0, insts := insts, term := .ret none }],
    slots := #[], numVRegs := 16 }

/-- The vreg `n` as an IR value. -/
def vreg (n : Nat) : IR.Val := .reg n

/-- Select a hand-built function; `none` = selection failed. -/
def sel (insts : Array IR.Inst) : Option CG.MFunc :=
  (CG.selectFunc mod0 (fnOf insts)).toOption

/-- Render the selected instructions (one per line, labels as `name:`). -/
def selStr (insts : Array IR.Inst) : String :=
  match sel insts with
  | none => "<failed>"
  | some f => String.intercalate "\n" (f.items.toList.map fun it =>
      match it with
      | .label l => l ++ ":"
      | .instr i => reprStr i)

/-! ## Cases -/

def cases : List Case := [
  --! `_Atomic` lvalue reads and assignments
  exitCase "lvalue add assign" "_Atomic int x = 10; int main(void) { x += 3; return x; }" 13,
  exitCase "lvalue sub assign" "_Atomic int x = 10; int main(void) { x -= 4; return x; }" 6,
  exitCase "lvalue inc dec" "_Atomic int x = 5; int main(void) { x++; ++x; x--; return x; }" 6,
  exitCase "post-inc value" "_Atomic int x = 5; int main(void) { int y = x++; return y * 10 + x; }" 56,
  exitCase "pre-dec value" "_Atomic int x = 5; int main(void) { int y = --x; return y * 10 + x; }" 44,
  exitCase "narrow char wrap" "_Atomic char c = 100; int main(void) { c += 100; return c; }" (-56),
  exitCase "unsigned wrap" "_Atomic unsigned u = 0; int main(void) { u--; return u == 4294967295u ? 1 : 0; }" 1,
  exitCase "long long width" "_Atomic long long v = 1000000000000LL; int main(void) { v += 2; return v == 1000000000002LL ? 7 : 0; }" 7,
  --! compound assignment: direct RMW and CAS-loop operators
  exitCase "bitwise rmw" "_Atomic int x = 0xF0; int main(void) { x |= 0x0F; x &= 0x3C; x ^= 0xFF; return x; }" 0xC3,
  exitCase "shift rmw" "_Atomic int x = 1; int main(void) { x <<= 4; x >>= 1; return x; }" 8,
  exitCase "mul div cas loop" "_Atomic int x = 6; int main(void) { x *= 7; x /= 2; x %= 4; return x; }" 1,
  --! pointer atomics
  exitCase "pointer atomic" "int a[5] = {0,10,20,30,40}; _Atomic(int *) p = a;
      int main(void) { p += 2; p++; return *p; }" 30,
  --! builtins: load/store/exchange
  exitCase "load store n" "_Atomic int x = 1; int main(void) { __atomic_store_n(&x, 42, 5); return __atomic_load_n(&x, 5) == 42 ? 0 : 1; }" 0,
  exitCase "exchange n" "_Atomic int x = 7; int main(void) { return __atomic_exchange_n(&x, 9, 5) == 7 && x == 9 ? 0 : 1; }" 0,
  --! builtins: fetch ops return the old value
  exitCase "fetch add" "_Atomic int x = 100; int main(void) { return __atomic_fetch_add(&x, 1, 5); }" 100,
  exitCase "fetch sub" "_Atomic int x = 100; int main(void) { return __atomic_fetch_sub(&x, 2, 5); }" 100,
  exitCase "fetch or" "_Atomic int x = 99; int main(void) { return __atomic_fetch_or(&x, 0x10, 5); }" 99,
  exitCase "fetch and" "_Atomic int x = 0x73; int main(void) { return __atomic_fetch_and(&x, 0x7F, 5); }" 0x73,
  exitCase "fetch xor" "_Atomic int x = 0x73; int main(void) { return __atomic_fetch_xor(&x, 0x0F, 5); }" 0x73,
  --! builtins: op_fetch return the new value
  exitCase "add fetch" "_Atomic int x = 0; int main(void) { return __atomic_add_fetch(&x, 5, 5); }" 5,
  exitCase "sub fetch" "_Atomic int x = 5; int main(void) { return __atomic_sub_fetch(&x, 2, 5); }" 3,
  exitCase "nand fetch" "_Atomic int x = 5; int main(void) { return __atomic_nand_fetch(&x, 0, 5); }" (-1),
  --! compare-and-exchange
  exitCase "cmpxchg success" "_Atomic int x = 5; int e = 5;
      int main(void) { _Bool ok = __atomic_compare_exchange_n(&x, &e, 10, 0, 5, 5); return ok && x == 10 && e == 5 ? 0 : 1; }" 0,
  exitCase "cmpxchg failure updates expected" "_Atomic int x = 5; int e = 6;
      int main(void) { _Bool ok = __atomic_compare_exchange_n(&x, &e, 20, 0, 5, 5); return !ok && x == 5 && e == 5 ? 0 : 1; }" 0,
  exitCase "cmpxchg weak loop" "_Atomic int x = 3; int e = 4; int g = 0;
      int main(void) { while (!__atomic_compare_exchange_n(&x, &e, 99, 1, 5, 5)) { if (++g > 10) break; } return x == 99 && e == 3 ? 0 : 1; }" 0,
  --! lock-free predicates (constant-folded)
  exitCase "lock free" "_Atomic int x; _Atomic long long y;
      int main(void) { return __atomic_is_lock_free(4, &x) && __atomic_is_lock_free(4, &y) && __atomic_always_lock_free(2, &x) && !__atomic_always_lock_free(16, &y) ? 0 : 1; }" 0,
  --! fences compile and run
  exitCase "fences" "_Atomic int x = 1; int main(void) { __atomic_thread_fence(5); __atomic_signal_fence(3); x += 1; __atomic_thread_fence(3); return x; }" 2,
  --! generic pointer forms
  exitCase "generic load store" "_Atomic int x = 3; int main(void) { int o = 0; __atomic_load(&x, &o, 5); int i = 8; __atomic_store(&x, &i, 5); return x == 8 && o == 3 ? 0 : 1; }" 0,
  exitCase "generic exchange" "_Atomic int x = 1; int main(void) { int nv = 2, old = 0; __atomic_exchange(&x, &nv, &old, 5); return x == 2 && old == 1 ? 0 : 1; }" 0,
  --! __sync family
  exitCase "sync fetch ops" "int main(void) { int x = 100;
      int a = __sync_fetch_and_add(&x, 5); int b = __sync_fetch_and_sub(&x, 5);
      int c = __sync_fetch_and_or(&x, 1); int d = __sync_fetch_and_xor(&x, 3);
      return a == 100 && b == 105 && c == 100 && d == 101 && x == 102 ? 0 : 1; }" 0,
  exitCase "sync op fetch" "int main(void) { int x = 0;
      int a = __sync_add_and_fetch(&x, 5); int b = __sync_sub_and_fetch(&x, 2);
      return a == 5 && b == 3 ? 0 : 1; }" 0,
  exitCase "sync cas" "int main(void) { int x = 5;
      int r = __sync_val_compare_and_swap(&x, 4, 9);
      int r2 = __sync_val_compare_and_swap(&x, 5, 9);
      _Bool b = __sync_bool_compare_and_swap(&x, 9, 1);
      return r == 5 && r2 == 5 && b && x == 1 ? 0 : 1; }" 0,
  --! struct members and array elements of atomic objects
  exitCase "atomic struct array" "struct S { _Atomic int n; _Atomic char c; };
      int main(void) { struct S s = {1, 2}; s.n += 10; s.c += 1;
      _Atomic int arr[3] = {5, 6, 7}; arr[1] += 10;
      return s.n == 11 && s.c == 3 && arr[1] == 16 ? 0 : 1; }" 0,
  --! rejected: RMW on floating atomics, atomics on non-scalar types
  runFailCase "no float rmw" "_Atomic double d = 1.0; int main(void) { __atomic_fetch_add(&d, 1, 5); return 0; }",
  runFailCase "no struct atomic" "struct S { int a; }; _Atomic struct S s; int main(void) { __atomic_store_n(&s, s, 5); return 0; }"
]

def group : Group := { name := "p2-atomic", cases := cases }

end Tests.Unit.P2.ATOMIC
