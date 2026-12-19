/-
  C23.Sema.GnuExpr — GNU expression extensions (phase 2, ELEC-500; docs/PHASE2.md §GNU).
  * statement expressions `({ ... })` (`AST.Expr.stmtExpr`): a new block scope; the value and type
    are those of the last block item when it is an expression statement (lvalue-converted), else
    `void`. The last expression statement is NOT emitted as a statement of the body — its checked
    expression is the value of the whole statement expression, so it is evaluated exactly once
    (GCC semantics). Produces `TExprKind.stmtExpr body result`.
  * `__alignof__ expr` / `_Alignof(expr)` / `alignof(expr)` (`AST.Expr.alignofExpr`): the declared
    alignment of a named object (type alignment raised by `_Alignas`), or the fundamental
    alignment of the expression's type; folded to an integer constant of type `size_t`.

  * `__builtin_types_compatible_p(T1, T2)` (`AST.Expr.typesCompatible`) and
    `__builtin_choose_expr(c, e1, e2)` (`AST.Expr.chooseExpr`): `checkTypesCompatible` /
    `checkChooseExpr` below with GCC semantics (PH2-FIX-GNU-REV).

  Called from `Sema.Expr.checkExpr`. Uses only `SemaHooks` (`h.stmt`, `h.declaration`, `h.expr`).

  OWNER: task PH2-GNU-EXPR.
-/
import C23.Sema.Env
import C23.Sema.Types

namespace C23.Sema
open C23.TAST

/-! ## Statement expressions -/

/-- Wrap `s` in the (already recorded) `names` labels, outermost first (as `Sema.Stmt` does for
    compound statements; duplicated here because importing `C23.Sema.Stmt` would clash with
    `Sema.Expr`'s own `intKindOf?`). -/
private def wrapStmtLabels (names : List String) (s : TStmt) : TStmt :=
  names.foldr (fun n acc => .label n acc) s

/-- Record a label definition (as `Sema.Stmt.defineLabel`; duplicated for the same reason). -/
private def defineStmtExprLabel (name : String) (loc : SrcLoc) : SemaM Unit := do
  let f ← getFn loc
  if f.labelsDefined.contains name then semaFail loc s!"duplicate label '{name}'"
  modifyFn fun f => { f with labelsDefined := name :: f.labelsDefined }

/-- Check a GNU statement expression `({ block-items })` (§6.5 GNU). The value of the whole
    construct is the value of the last block item when it is an expression statement; the
    statements run in a new block scope. `break`/`continue`/`goto` inside keep referring to the
    enclosing loop / switch / function (they are checked and lowered by the statement machinery). -/
def checkStmtExpr (h : SemaHooks) (items : List AST.BlockItem) (loc : SrcLoc) : SemaM TExpr := do
  -- statement expressions only occur inside a function body (GCC rejects them in file-scope
  -- initialisers, which are not integer constant expressions either)
  let _ ← getFn loc
  pushScope
  let mut out : List TStmt := []
  let mut pending : List String := []
  let mut result : Option TExpr := none
  -- the last block item provides the value when it is an expression statement
  let lastExpr : Option AST.Expr :=
    match items.reverse with
    | .stmt (.expr _ (some e) _) :: _ => some e
    | _ => none
  let bodyItems : List AST.BlockItem :=
    match lastExpr with
    | some _ => (items.reverse.drop 1).reverse
    | none => items
  for it in bodyItems do
    match it with
    | .decl d =>
      -- C23: a label may precede a declaration; attach it to the first generated statement.
      let ss ← recover (h.declaration d) []
      match ss with
      | [] => pure ()          -- no runtime statement: keep the labels pending
      | s' :: rest =>
        out := out ++ [wrapStmtLabels pending s'] ++ rest
        pending := []
    | .stmt st =>
      -- phase 2: debug line marker before each statement (-g), per-statement error recovery
      if (← getOpts).debug then out := out ++ [.marker (.srcLoc st.loc)]
      let ts ← recover (h.stmt st) .null
      out := out ++ [wrapStmtLabels pending ts]
      pending := []
    | .label name _ l =>
      defineStmtExprLabel name l
      pending := pending ++ [name]
  -- Labels left pending bind to the value of the statement expression (a labelled last
  -- expression statement, e.g. `({ goto out; out: r; })`). The last expression statement is
  -- the result, not a body statement, so emit the labels on a null statement right before the
  -- result expression is evaluated — exactly where the labelled statement would run.
  if pending != [] then
    out := out ++ [wrapStmtLabels pending .null]
    pending := []
  if let some e := lastExpr then
    result := some (← h.rvalue e)
  popScope
  let ty := match result with | some r => r.ty | none => CType.void.q
  pure (mkExpr (.stmtExpr out result) ty loc)

/-! ## `__alignof__` applied to an expression -/

/-- `__alignof__ expr` / `_Alignof(expr)` / `alignof(expr)`: the alignment of the expression's
    type. For a named object the declared alignment is used (the type alignment, raised by
    `_Alignas` / `__attribute__((aligned))` once attributes land); GCC's extension that the
    operand is an expression, not a type, is what makes `__alignof__ x` differ from
    `_Alignof(int)` for over-aligned objects. -/
def checkAlignofExpr (h : SemaHooks) (e : AST.Expr) (loc : SrcLoc) : SemaM TExpr := do
  let te ← h.expr e
  let st ← get
  -- an object with a name: use its declared alignment
  let declared : Option Nat :=
    match te.kind with
    | .var (.local id) => ((st.fn.map (fun f => f.locals[id]?)).join).map (·.align)
    | .var (.global n) => (st.globals.find? (fun g => g.name == n)).map (·.align)
    | _ => none
  match declared with
  | some a => pure (intConstOf (a : Int) .ulong loc)
  | none =>
    match te.ty.ty.alignOf? st.tags with
    | some a => pure (intConstOf (a : Int) .ulong loc)
    | none => semaFail loc "not implemented: __alignof__ of variable-length type"

/-! ## `__builtin_types_compatible_p` -/

/-- GCC `comptypes` semantics for `__builtin_types_compatible_p` (GCC manual, "Compatible
    Types"): §6.2.7 `compatible`, except that top-level qualifiers are ignored on both sides
    ("the unqualified versions of the types" — `int` and `const int` are compatible, while
    `char *` and `const char *` are not, because the pointee qualifiers are not top-level),
    and an enumerated type is compatible with its underlying integer type (§6.7.3.4).
    Arrays (element + length, an incomplete array being compatible with the completed one),
    struct/union (same declaration), function and pointer types all compare directly. -/
private def tcpComptypes (tags : TagTable) : QType → QType → Bool
  | a, b =>
    compatible tags a.unqual b.unqual ||
    match a.unqual.ty, b.unqual.ty with
    -- §6.7.3.4: each enumerated type is compatible with its underlying integer type
    | .int k, .enum id | .enum id, .int k => (tags[id]? >>= (·.enumUnderlying)) == some k
    | _, _ => false

/-- `__builtin_types_compatible_p(T1, T2)` (`AST.Expr.typesCompatible`): resolves both type
    names and compares them directly with GCC `comptypes` semantics (`tcpComptypes`), folding
    the result to an integer constant 0 or 1 (the builtin is an integer constant expression,
    usable in `_Static_assert`, array sizes and case labels). -/
def checkTypesCompatible (h : SemaHooks) (t1 t2 : AST.TypeName) (loc : SrcLoc) : SemaM TExpr := do
  pure (intConstOf (if tcpComptypes (← get).tags (← h.typeName t1) (← h.typeName t2) then 1 else 0) .int loc)

/-! ## `__builtin_choose_expr` -/

/-- `h.constInt c`, with GCC's diagnostic when `c` is not an integer constant expression
    (the generic "not an integer constant expression" error is replaced, not duplicated). -/
private def chooseConstInt (h : SemaHooks) (c : AST.Expr) (loc : SrcLoc) : SemaM Int := do
  let st ← get
  match h.constInt c st with
  | .ok (v, st') => set st'; pure v
  | .error _ => semaFail loc "first argument to '__builtin_choose_expr' not a constant"

/-- `__builtin_choose_expr(c, e1, e2)` (`AST.Expr.chooseExpr`): `c` must be an integer constant
    expression; the result is the selected operand with its own type and value category (no
    lvalue conversion, no unification with the other branch — `__builtin_choose_expr(1, x, y) = 3`
    is valid). The unselected operand is still checked (GCC diagnoses errors in it) but is never
    evaluated or emitted. -/
def checkChooseExpr (h : SemaHooks) (c e1 e2 : AST.Expr) (loc : SrcLoc) : SemaM TExpr := do
  let v ← chooseConstInt h c loc
  let a1 ← h.expr e1
  let a2 ← h.expr e2
  pure (if v != 0 then a1 else a2)

end C23.Sema
