import C23
import C23.Test.Unit

/-!
# Tests.Unit.Impl.W2_LEXPR — implementer-owned unit tests of task W2-LEXPR (group "impl-w2-lexpr")

Tests of expression lowering to IR through the real pipeline (parse → sema → lower with the
real `C23.IR.LowerExpr` → IR interpreter): arithmetic with correct signedness, comparisons,
logical/short-circuit operators, the conditional operator, assignment and compound assignment,
`++`/`--`, pointer arithmetic and difference, struct copy/pass-by-value/return, compound
literals, string literals, bit-fields, casts and conversions, and calls.
-/

namespace Tests.Unit.Impl.W2_LEXPR
open C23
open C23.IR
open C23.TAST
open C23.Test

/-- Hooks wiring the REAL expression lowering (`C23.IR.LowerExpr`) to the statement lowering. -/
def mkRealHooks : Nat → LowerHooks
  | 0 => LowerHooks.exhausted
  | n + 1 =>
    let h := mkRealHooks n
    { expr := lowerExpr h
      addr := lowerAddr h
      cond := lowerCond h
      stmt := lowerStmt h
      init := lowerInit h
      builtin := lowerBuiltin h }

/-- Lower a translation unit with the real expression lowering. -/
def lowerRealTU (tu : TUnit) : CResult Module := do
  let h := mkRealHooks 2000
  let mut funcs : Array Func := #[]
  for f in tu.funcs do
    funcs := funcs.push (← lowerFunction h tu.tags f)
  return { globals := tu.globals.toArray.map (lowerGlobal tu.tags)
           funcs := funcs, externs := tu.externs }

/-- Parse + semantic analysis of `src`. -/
def sema (src : String) : CResult TUnit := do
  let toks ← Lex.convertTokens (← Lex.ppTokenize "t.c" src)
  let tu ← Parse.parseTranslationUnit toks
  match Sema.analyze tu with
  | .error d => throw d
  | .ok (tu2, _) => pure tu2

/-- Full pipeline: parse, analyze, lower, run in the IR interpreter. -/
def runSrc (src : String) : Except String (Int × String) :=
  match sema src with
  | .error d => .error s!"sema: {d.msg}"
  | .ok tu =>
    match lowerRealTU tu with
    | .error d => .error s!"lower: {d.msg}"
    | .ok m =>
      match interpMain m 100000 with
      | .error e => .error e
      | .ok r => .ok (r.exitCode, r.stdout)

/-- The program must run and exit with `code`. -/
def exitCase (name : String) (src : String) (code : Int) : Case :=
  eq name (fun _ => match runSrc src with | .ok (c, _) => some c | .error _ => none) (some code)

/-- The program must fail to lower or run (rejected by sema, lowering or the interpreter). -/
def runFailCase (name : String) (src : String) : Case :=
  check name (fun _ => match runSrc src with | .error _ => true | .ok _ => false)
    "expected the program to fail"

/-! ## exit codes through the full pipeline -/

def cases : List Case := [
    --! integer arithmetic, signedness-correct division
    exitCase "add mul precedence" "int main(void) { return 2 + 3 * 4; }" 14,
    exitCase "signed division and modulo" "int main(void) { return 7 / 2 + 3 % 2; }" 4,
    exitCase "unsigned division" "int main(void) { unsigned u = 9; return u / 2 == 4 ? 0 : 1; }" 0,
    exitCase "negative division" "int main(void) { return -7 / 2 == -3 ? 5 : 6; }" 5,
    --! shifts and bitwise ops
    exitCase "shift left" "int main(void) { return (1 << 4) == 16 ? 5 : 1; }" 5,
    exitCase "arithmetic shift right keeps sign" "int main(void) { return (-8 >> 1) == -4 ? 3 : 4; }" 3,
    exitCase "bitwise and or xor" "int main(void) { return (0xF0 | 0x0F) == 0xFF && (0xFF ^ 0xFF) == 0 && (0xF0 & 0x3C) == 0x30 ? 7 : 1; }" 7,
    --! comparisons and short-circuit logic
    exitCase "logical and short-circuits" "int f(void) { return 1; } int main(void) { if (0 && f()) return 1; return 6; }" 6,
    exitCase "logical or evaluates second" "int f(void) { return 1; } int main(void) { if (f() || 1) return 7; return 0; }" 7,
    exitCase "logical not" "int main(void) { return !0 ? 3 : 4; }" 3,
    --! conditional operator
    exitCase "cond takes true arm" "int main(void) { int x = 5; return x > 3 ? 7 : 8; }" 7,
    exitCase "cond takes false arm" "int main(void) { int x = 2; return x > 3 ? 7 : 8; }" 8,
    --! comma, assignment, compound assignment, inc/dec
    exitCase "comma yields right operand" "int main(void) { int a; a = (1, 2); return a == 2 ? 4 : 0; }" 4,
    exitCase "compound assignment" "int main(void) { int a = 10; a += 5; a *= 2; a -= 10; return a; }" 20,
    exitCase "inc dec" "int main(void) { int i = 5; i++; ++i; i--; return i; }" 6,
    exitCase "post-increment value" "int main(void) { int i = 5; int j = i++; return j * 10 + i; }" 56,
    --! pointers
    exitCase "pointer arithmetic" "int main(void) { int a[4] = {10, 20, 30, 40}; int *p = a; return *(p + 2); }" 30,
    exitCase "pointer difference" "int main(void) { int a[10]; int *p = &a[2]; int *q = &a[7]; return q - p == 5 ? 1 : 0; }" 1,
    exitCase "pointer compound assign" "int main(void) { int a[5] = {1, 2, 3, 4, 5}; int *p = a; p += 3; return *p; }" 4,
    --! structs: copy, member, pass by value, return by value
    exitCase "struct copy" "struct P { int x; int y; }; int main(void) { struct P a = {1, 2}; struct P b; b = a; b.x = 9; return a.x * 10 + b.x; }" 19,
    exitCase "struct by value" "struct P { int x; int y; }; int sum(struct P p) { return p.x + p.y; } int main(void) { struct P a = {3, 4}; return sum(a); }" 7,
    exitCase "struct return" "struct P { int x; int y; }; struct P mk(int v) { struct P r; r.x = v; r.y = v * 2; return r; } int main(void) { struct P p; p = mk(3); return p.x + p.y; }" 9,
    --! compound literals and string literals
    exitCase "compound literal array" "int main(void) { int *p = (int[]){1, 2, 3}; return p[1]; }" 2,
    exitCase "string literal indexing" "int main(void) { return \"hi\"[1] == 'i' ? 1 : 0; }" 1,
    --! bit-fields (3-bit signed field wraps: 5 -> -3)
    exitCase "bit-field read write" "struct B { int a : 3; int b : 5; }; int main(void) { struct B x = {0, 0}; x.a = 5; x.b = 9; return x.a * 10 + x.b; }" (-21),
    --! casts and conversions
    exitCase "int to double and back" "int main(void) { double d = 2.5; return (int)(d + 1.5); }" 4,
    exitCase "char arithmetic promotes" "int main(void) { char c = 100; return c + c; }" 200,
    --! calls
    exitCase "recursion through expressions" "int fib(int n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); } int main(void) { return fib(10); }" 55,
    exitCase "nested calls and args" "int add(int a, int b) { return a + b; } int main(void) { return add(add(1, 2), add(3, 4)); }" 10,
    --! failures
    runFailCase "type error rejected" "int main(void) { return 1 + \"x\"; }"
  ]

def group : Group := { name := "impl-w2-lexpr", cases := cases }

end Tests.Unit.Impl.W2_LEXPR
