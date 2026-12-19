/-
  C23.IR.LowerGnu — lowering of GNU expression extensions (phase 2, ELEC-500).
  `TExprKind.stmtExpr body result`: lower the body statements in order (`h.stmt`), then the
  result expression (`h.expr`). The result is the checked (rvalue-converted) last expression
  statement, so it is evaluated exactly once and never also emitted as a body statement. For a
  scalar result `h.expr` yields its value; for an aggregate result the IR convention (as for
  compound literals and other aggregate rvalues in IR.LowerExpr) is that `h.expr` yields the
  address of the object holding the value, which is exactly GCC's semantics for
  `({ struct S s = {...}; s })`. `break`/`continue`/`goto` out of the statement expression keep
  working: they were checked against the enclosing loop / switch / function and lower to the
  enclosing targets (the statement expression introduces no new breakable/labelled target).

  Owner: task PH2-GNU-EXPR.
-/
import C23.IR.LowerMonad

namespace C23.IR
open C23.TAST

def lowerStmtExpr (h : LowerHooks) (_e : TExpr) (body : List TStmt) (result : Option TExpr) :
    LowerM Val := do
  for s in body do
    h.stmt s
  match result with
  | some r => h.expr r
  | none => pure (.imm 0)

end C23.IR
