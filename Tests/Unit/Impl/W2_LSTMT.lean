import C23
import C23.Test.Unit

/-!
# Tests.Unit.Impl.W2_LSTMT — implementer-owned unit tests of task W2-LSTMT (group "impl-w2-lstmt")

Focused tests for statement/function/global lowering: control flow (blocks, if, loops, switch,
goto, break/continue), `main` implicit `return 0`, void functions, recursion, and failure
handling.  Programs run through the real pipeline (parse → sema → lower → IR interpreter) and
their exit codes are checked.  Expression lowering is provided by a small test-local hook
implementation (the real `C23.IR.LowerExpr` is owned by task W2-LEXPR, still a skeleton, and
these tests must not depend on its completeness).
-/

namespace Tests.Unit.Impl.W2_LSTMT
open C23
open C23.IR
open C23.TAST
open C23.Test

/-- Signedness of an integer type. -/
def signedOf (t : QType) : Bool :=
  match t.ty with | .int k => k.isSigned | _ => false

/-- Address of a variable lvalue (local slot / global symbol). -/
def tAddr (e : TExpr) : LowerM Val := do
  match e.kind with
  | .var (.local id) =>
    match (← get).localSlot.get? id with
    | some s => return .slot s 0
    | none => lowerFail e.loc s!"test hook: no slot for local {id}"
  | .var (.global n) => return .global n 0
  | _ => lowerFail e.loc "test hook: unsupported address expression"

/-- Lower the integer rvalue `e` (the subset used by the test programs), with the `.toBool`
    condition conversion the W2-LEXPR skeleton does not implement yet. -/
partial def tExpr (h : LowerHooks) (e : TExpr) : LowerM Val := do
  match e.kind with
  | .intConst v => return .imm v
  | .cast .toBool x =>
    let ty ← tyOf x.loc x.ty
    let v ← h.expr x
    let d ← freshVReg
    emit (.cmp d .ne ty v (.imm 0))
    return .reg d
  | .cast .lvalueToRvalue x =>
    let ty ← tyOf e.loc e.ty
    let a ← h.addr x
    let d ← freshVReg
    emit (.load d ty a)
    return .reg d
  | .cast .intToInt x =>
    let fromTy ← tyOf x.loc x.ty
    let toTy ← tyOf e.loc e.ty
    let v ← h.expr x
    if fromTy.size == toTy.size then return v
    let d ← freshVReg
    let signed := match x.ty.ty with | .int k => k.isSigned | _ => false
    let op := if toTy.size < fromTy.size then ConvOp.trunc else if signed then .sext else .zext
    emit (.conv d op fromTy toTy v)
    return .reg d
  | .cast .funcDecay x =>
    match x.kind with
    | .var (.global n) => return .global n 0
    | _ => lowerFail e.loc "test hook: unsupported function designator"
  | .binary op a b =>
    let ty ← tyOf e.loc e.ty
    let va ← h.expr a
    let vb ← h.expr b
    let signed := match e.ty.ty with | .int k => k.isSigned | _ => true
    let iop : IR.BinOp := match op with
      | .add => .add | .sub => .sub | .mul => .mul
      | .div => if signed then .sdiv else .udiv
      | .mod => if signed then .srem else .urem
      | .shl => .shl | .shr => if signed then .ashr else .lshr
      | .bitAnd => .and | .bitXor => .xor | .bitOr => .or
    let d ← freshVReg
    emit (.bin d iop ty va vb)
    return .reg d
  | .cmp op a b =>
    let ty ← tyOf a.loc a.ty
    let va ← h.expr a
    let vb ← h.expr b
    let signed := match a.ty.ty with | .int k => k.isSigned | _ => false
    let iop : IR.CmpOp := match op with
      | .eq => .eq | .ne => .ne
      | .lt => if signed then .slt else .ult | .le => if signed then .sle else .ule
      | .gt => if signed then .sgt else .ugt | .ge => if signed then .sge else .uge
    let d ← freshVReg
    emit (.cmp d iop ty va vb)
    return .reg d
  | .assign lhs rhs =>
    let ty ← tyOf e.loc lhs.ty
    let v ← h.expr rhs
    let a ← h.addr lhs
    emit (.store ty a v)
    return v
  | .call f args =>
    let callee ← h.expr f
    let mut iargs : List Arg := []
    for a in args do
      iargs := iargs ++ [.scalar (← tyOf a.loc a.ty) (← h.expr a)]
    match e.ty.ty with
    | .void =>
      emit (.call .none callee iargs false args.length)
      return .imm 0
    | _ =>
      let ty ← tyOf e.loc e.ty
      let d ← freshVReg
      emit (.call (.scalar d ty) callee iargs false args.length)
      return .reg d
  | _ => lowerFail e.loc "test hook: unsupported expression"

/-- Branch to `t` when the scalar condition is nonzero, else `f`. -/
def tCond (h : LowerHooks) (e : TExpr) (t f : Label) : LowerM Unit := do
  let v ← h.expr e
  let ty ← tyOf e.loc e.ty
  let c ← freshVReg
  emit (.cmp c .ne ty v (.imm 0))
  terminate (.br (.reg c) t f)

/-- Hooks wiring the test expression lowering to the functions under test. -/
def mkTestHooks : Nat → LowerHooks
  | 0 => LowerHooks.exhausted
  | n + 1 =>
    let h := mkTestHooks n
    { expr := tExpr h
      addr := tAddr
      cond := tCond h
      stmt := lowerStmt h
      init := lowerInit h
      builtin := fun _ _ _ _ => lowerFail {} "test hook: no builtins" }

/-- Lower a translation unit with the test hooks. -/
def lowerTestTU (tu : TUnit) : CResult Module := do
  let h := mkTestHooks 100000
  let mut funcs : Array Func := #[]
  for f in tu.funcs do
    funcs := funcs.push (← lowerFunction h tu.tags f)
  return { globals := tu.globals.toArray.map (lowerGlobal tu.tags)
           funcs := funcs, externs := tu.externs }

/-! ### Pipeline: source → run -/

/-- Parse + semantic analysis of `src`. -/
def sema (src : String) : CResult (TUnit × Array Diag) := do
  let toks ← Lex.convertTokens (← Lex.ppTokenize "t.c" src)
  Sema.analyze (← Parse.parseTranslationUnit toks)

/-- Full pipeline: parse, analyze, lower, run in the IR interpreter. -/
def runSrc (src : String) : Except String (Int × String) :=
  match sema src with
  | .error d => .error s!"sema: {d.msg}"
  | .ok (tu, _) =>
    match lowerTestTU tu with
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
    --! return and main
    exitCase "main returns constant" "int main(void) { return 0; }" 0,
    exitCase "main returns nonzero" "int main(void) { return 7; }" 7,
    exitCase "main falls off the end returns 0" "int main(void) { int x = 1; }" 0,
    exitCase "void function falls off" "void f(void) { } int main(void) { f(); return 3; }" 3,
    exitCase "return without value in void" "void f(void) { return; } int main(void) { f(); return 1; }" 1,
    --! if / else
    exitCase "if takes then branch" "int main(void) { if (1) return 4; return 0; }" 4,
    exitCase "if takes else branch" "int main(void) { if (0) return 4; else return 5; }" 5,
    exitCase "nested if" "int main(void) { int a = 2; if (a == 1) return 1; else if (a == 2) return 2; return 3; }" 2,
    --! loops
    exitCase "while counts" "int main(void) { int i = 0; while (i < 5) i = i + 1; return i; }" 5,
    exitCase "do-while runs once" "int main(void) { int i = 10; do { i = i + 1; } while (0); return i; }" 11,
    exitCase "for loop sums" "int main(void) { int s = 0; for (int i = 0; i < 4; i = i + 1) s = s + i; return s; }" 6,
    exitCase "for without condition" "int main(void) { int i = 0; for (;;) { i = i + 1; if (i > 3) return i; } }" 4,
    exitCase "break exits loop" "int main(void) { int i = 0; while (1) { i = i + 1; if (i == 3) break; } return i; }" 3,
    exitCase "continue skips" "int main(void) { int s = 0; for (int i = 0; i < 5; i = i + 1) { if (i == 2) continue; s = s + i; } return s; }" 8,
    exitCase "nested loops with break" "int main(void) { int c = 0; for (int i = 0; i < 3; i = i + 1) { for (int j = 0; j < 3; j = j + 1) { if (j == 2) break; c = c + 1; } } return c; }" 6,
    --! switch
    exitCase "switch picks a case" "int main(void) { int x = 2; switch (x) { case 1: return 10; case 2: return 20; } return 0; }" 20,
    exitCase "switch default" "int main(void) { int x = 9; switch (x) { case 1: return 10; default: return 30; } }" 30,
    exitCase "switch no match falls through" "int main(void) { int x = 9; switch (x) { case 1: return 10; } return 44; }" 44,
    exitCase "switch case fallthrough" "int main(void) { int x = 1; switch (x) { case 1: case 2: return 5; } return 0; }" 5,
    exitCase "switch break exits" "int main(void) { int x = 1; switch (x) { case 1: break; } return 6; }" 6,
    --! goto / labels
    exitCase "goto forward" "int main(void) { goto done; return 1; done: return 8; }" 8,
    exitCase "goto backward loops" "int main(void) { int i = 0; loop: i = i + 1; if (i < 4) goto loop; return i; }" 4,
    --! functions and recursion
    exitCase "call another function" "int f(void) { return 6; } int main(void) { return f(); }" 6,
    exitCase "arguments" "int add(int a, int b) { return a + b; } int main(void) { return add(20, 3); }" 23,
    exitCase "recursion" "int fib(int n) { if (n < 2) return n; return fib(n - 1) + fib(n - 2); } int main(void) { return fib(10); }" 55,
    exitCase "void function with early return" "void f(int x) { if (x) return; return; } int main(void) { f(1); return 9; }" 9,
    --! locals and initializers
    exitCase "uninitialized local reads zero" "int main(void) { int x; return x; }" 0,
    exitCase "local initialized" "int main(void) { int x = 42; return x - 42; }" 0,
    --! failures (rejected by sema, not crashing the lowering)
    runFailCase "duplicate case rejected" "int main(void) { int x; switch (x) { case 1: break; case 1: break; } return 0; }",
    runFailCase "goto undefined label rejected" "int main(void) { goto nowhere; return 0; }"
  ]

def group : Group := { name := "impl-w2-lstmt", cases := cases }

end Tests.Unit.Impl.W2_LSTMT
