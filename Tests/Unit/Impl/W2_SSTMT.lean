/-
  Tests.Unit.Impl.W2_SSTMT — implementer-owned unit tests of task W2-SSTMT (group "impl-w2-sstmt").
  Focused tests for statement semantics (§6.8) and function definitions / translation units (§6.9):
  conditions, iteration, switch promotion and case checks, labels/goto, return constraints,
  `__func__`, `main` implicit `return 0`. Every case must pass.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_SSTMT
open C23 C23.TAST C23.Test

def toks (src : String) : CResult (Array Token) := do
  Lex.convertTokens (← Lex.ppTokenize "t.c" src)

/-- Full pipeline: parse + semantic analysis. -/
def sema (src : String) : CResult (TUnit × Array Diag) := do
  let tu ← Parse.parseTranslationUnit (← toks src)
  Sema.analyze tu

/-- `src` must analyze without errors. -/
def okSema (src : String) : Bool := (sema src).toBool

/-- `src` must analyze without errors. -/
def acc (name : String) (src : String) : Case :=
  check name (fun _ => okSema src)

/-- `src` must be rejected with a diagnostic containing `sub`. -/
def rejCase (name : String) (src : String) (sub : String) : Case :=
  check name (fun _ => match sema src with
    | .error d => (d.msg.splitOn sub).length > 1
    | .ok _ => false)

/-- The typed body of the first function of `src`. -/
def fbody (src : String) : CResult TStmt := do
  let (u, _) ← sema src
  match u.funcs.head? with
  | some f => pure f.body
  | none => throw { msg := "no function" }

/-- Does the first function's body match `p`? -/
def bodyIs (p : TStmt → Bool) (src : String) : Bool :=
  match fbody src with
  | .ok b => p b
  | .error _ => false

/-- Is the body a `switch` whose case list contains `n` (and `dflt` iff `hasD`)? -/
def switchHas (n : Int) (hasD : Bool) : TStmt → Bool
  | .switch_ _ _ cs hd => cs.contains n && hd == hasD
  | _ => false

def cases : List Case := [
    --! ### conditions
    acc "if statement" "int f(void) { if (1) return 1; return 0; }",
    acc "if-else" "int f(void) { if (0) return 1; else return 2; }",
    acc "nested if" "int f(int a) { if (a < 1) if (a < 0) return 1; return 0; }",
    --! ### iteration statements
    acc "while loop" "int f(void) { while (0) { } return 0; }",
    acc "do-while loop" "int f(void) { int i = 0; do { i = i + 1; } while (i < 3); return i; }",
    acc "for with declaration" "int f(void) { for (int i = 0; i < 3; i = i + 1) { } return 0; }",
    acc "for scope ends" "int f(void) { for (int i = 0; i < 3; i = i + 1) { } int i = 7; return i; }",
    acc "break and continue in loop" "int f(void) { int i = 0; while (1) { i = i + 1; if (i > 3) break; if (i == 2) continue; } return i; }",
    --! ### switch
    acc "switch with cases and default" "int f(int x) { switch (x) { case 1: return 1; case 2: return 2; default: return 0; } }",
    acc "switch on char promotes" "int f(char c) { switch (c) { case 97: return 1; } return 0; }",
    acc "break in switch" "int f(int x) { switch (x) { case 1: break; } return 0; }",
    acc "nested switch" "int f(int x, int y) { switch (x) { case 1: switch (y) { case 1: return 1; } return 2; case 2: return 3; } return 0; }",
    rejCase "duplicate case" "int f(int x) { switch (x) { case 1: return 1; case 1: return 2; } }" "duplicate case",
    rejCase "two default labels" "int f(int x) { switch (x) { default: return 1; default: return 2; } }" "default",
    rejCase "case outside switch" "int f(void) { case 1: return 1; }" "case",
    rejCase "default outside switch" "int f(void) { default: return 1; }" "default",
    rejCase "continue in switch" "int f(int x) { switch (x) { case 1: continue; } return 0; }" "continue",
    --! ### labels and goto
    acc "goto forward" "int f(void) { goto done; done: return 0; }",
    acc "goto backward" "int f(void) { int i = 0; loop: i = i + 1; if (i < 5) goto loop; return i; }",
    acc "label at end of block" "int f(void) { done: }",
    acc "label before declaration" "int f(void) { top: int i = 0; return i; }",
    rejCase "goto undefined label" "int f(void) { goto nowhere; return 0; }" "undeclared label",
    rejCase "duplicate label" "int f(void) { a: a: return 0; }" "duplicate label",
    --! ### return
    rejCase "return no value in non-void" "int f(void) { return; }" "non-void",
    rejCase "return value in void" "void f(void) { return 1; }" "void function",
    acc "return in void" "void f(void) { return; }",
    acc "return converts" "int f(char c) { return c; }",
    --! ### function definitions
    acc "variadic definition" "int f(int a, ...) { return a; }",
    acc "unnamed parameter" "int f(int) { return 0; }",
    acc "main implicit return" "int main(void) { }",
    --! ### shapes
    check "main gets implicit return 0" (fun _ =>
      bodyIs (fun
        | .compound [_, .return_ (some e)] => match e.kind with | .intConst v => v == 0 | _ => false
        | _ => false) "int main(void) { }"),
    check "__func__ is a const char array" (fun _ => match sema "int f(void) { return 0; }" with
      | .ok (u, _) => u.globals.any (fun g => g.name.startsWith "__func__." &&
          match g.init with | some [.bytes b] => b == #[102, 0] | _ => false)
      | .error _ => false),
    check "switch shape collects cases" (fun _ =>
      bodyIs (fun
        | .compound [.switch_ _ _ cs hd] => cs.contains 2 && hd
        | _ => false) "int f(int x) { switch (x) { case 1: return 1; case 2: return 2; default: return 0; } }"),
    check "nested switch does not leak cases" (fun _ =>
      bodyIs (fun
        | .compound [.switch_ _ (.compound [.case_ _ (.switch_ _ _ ics _), _, .case_ _ _]) ocs _, .return_ _] =>
          ocs.length == 2 && ics.length == 1
        | _ => false) "int f(int x, int y) { switch (x) { case 1: switch (y) { case 1: return 1; } return 2; case 2: return 3; } return 0; }"),
    --! ### declaration semantics (P0 fixes)
    acc "restrict on pointer" "int f(void) { int a[2]; int * restrict p = a; *p = 1; return *p; }",
    acc "restrict on pointer parameter" "int f(int * restrict p) { return *p; }",
    acc "restrict on pointer to pointer" "int f(void) { int x; int * restrict p = &x; return *p; }",
    rejCase "restrict on non-pointer object" "int f(void) { int restrict x = 1; return x; }" "restrict",
    rejCase "file-scope register" "register int x = 1;" "file scope",
    rejCase "file-scope auto" "auto int x = 1;" "file scope",
    rejCase "block thread_local without static" "int f(void) { _Thread_local int t = 1; return 0; }" "_Thread_local",
    acc "block static thread_local" "int f(void) { static _Thread_local int t = 1; return 0; }",
    acc "block extern thread_local" "int f(void) { extern int t; _Thread_local extern int t2; return 0; }",
    rejCase "static function declaration in block" "void f(void) { static void g(void); }" "storage class",
    acc "extern function declaration in block" "void f(void) { extern void g(void); }",
    acc "function declaration in block without storage" "void f(void) { void g(void); }",
    acc "inner block shadows parameter" "int f(int a) { { int a = 1; } return a; }",
    rejCase "parameter redeclared in body" "void f(int a) { int a; }" "redeclared",
    rejCase "second parameter redeclared in body" "int f(int a, int b) { int b; return a + b; }" "redeclared",
    acc "parameter redeclared in inner block" "int f(int a) { { int a = 1; a = a + 1; } return a; }",
    rejCase "array of functions" "int f[3](void);" "array of functions",
    rejCase "keyword bool as identifier" "int bool;" "does not declare",
    rejCase "no declarator at all" "int;" "does not declare",
    acc "struct forward declaration" "struct S; int f(void) { return 0; }",
    acc "inline function definition" "inline int f(int x) { return x + 1; } int main(void) { return f(1) - 2; }",
    acc "static inline function" "static inline int f(int x) { return x; } int main(void) { return f(0); }"
  ]

def group : Group := { name := "impl-w2-sstmt", cases := cases }

end Tests.Unit.Impl.W2_SSTMT
