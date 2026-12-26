/-
  C23.Sema.Stmt — statements (§6.8) and function definitions / translation unit (§6.9):
  block scopes, conditions converted to bool-like scalars, loop/switch context checks, `switch`
  promotion and duplicate/case-type checks, `case` integer constant expressions, labels and `goto`
  (undefined label diagnostics), `return` conversion and void/non-void constraints, `main` implicit
  `return 0`, function definitions (parameters as locals, `__func__`), file-scope declarations,
  external definitions, tentative definitions finalised at the end of the TU.

  OWNER: task W2-SSTMT. SEED STATUS: skeleton — compound, declarations, expression statements,
  `return`; function definitions with `int` parameters.
-/
import C23.Sema.Env
import C23.Sema.ExprOps
import C23.Sema.Decl
import C23.Sema.Asm

namespace C23.Sema
open C23.TAST

/-! ## Shared helpers -/

/-- Wrap `s` in the (already recorded) `names` labels, outermost first. -/
def wrapLabels (names : List String) (s : TStmt) : TStmt :=
  names.foldr (fun n acc => .label n acc) s

/-- Integer kind of a (possibly enum) integer type, without promotion. -/
def intKindOf? (tags : TagTable) (t : CType) : Option IntKind :=
  match t with
  | .int k => some k
  | .enum id => match tags[id]? with
    | some ti => ti.enumUnderlying
    | none => none
  | _ => none

/-- Promoted integer kind of a switch controlling expression (§6.8.4.2p5):
    integer promotions applied; enums promote via their underlying type. -/
def promotedIntKind (tags : TagTable) (t : CType) : Option IntKind :=
  match t with
  | .int k => some (integerPromote k)
  | .enum id => match tags[id]? with
    | some ti => ti.enumUnderlying.map integerPromote
    | none => none
  | _ => none

/-- Check a controlling/conditional expression (§6.8.4): rvalue of scalar type,
    converted to a bool test against zero. -/
def checkCond (h : SemaHooks) (e : AST.Expr) (loc : SrcLoc) : SemaM TExpr := do
  let v ← h.rvalue e
  if !v.ty.ty.isScalar then semaFail loc "controlling expression must have scalar type"
  return mkCast .toBool v (CType.int .bool).q

/-- Record a label definition; duplicate labels in one function are an error (§6.4.1). -/
def defineLabel (name : String) (loc : SrcLoc) : SemaM Unit := do
  let f ← getFn loc
  if f.labelsDefined.contains name then semaFail loc s!"duplicate label '{name}'"
  modifyFn fun f => { f with labelsDefined := name :: f.labelsDefined }

/-- GNU case ranges (PH3-L2-CASERANGE) of one checked `switch` body, in source order: every
    `.caseRange` of THIS switch, in source order — the bodies of nested `switch` statements
    belong to them and are not descended into.  A `.caseRange` body is descended into: further
    case labels of this switch may follow it (e.g. `case 1 ... 2: case 4 ... 6:`). -/
private partial def caseRangesOf : TStmt → List (Int × Int)
  | .caseRange lo hi b => (lo, hi) :: caseRangesOf b
  | .compound items => items.flatMap caseRangesOf
  | .case_ _ b | .default_ b | .label _ b => caseRangesOf b
  | .if_ _ t e => caseRangesOf t ++ (match e with | some e => caseRangesOf e | none => [])
  | .while_ _ b | .doWhile b _ => caseRangesOf b
  | .for_ init _ _ b =>
    (match init with | some i => caseRangesOf i | none => []) ++ caseRangesOf b
  | _ => []   -- nested `switch_` (its ranges are its own), expressions, jumps

/-- The source location of a block-scope declaration (for the `-g` line marker). -/
def declSrcLoc (d : AST.Decl) : SrcLoc :=
  match d with
  | .normal _ _ _ l => l
  | .staticAssert _ _ l => l
  | .attrDecl _ l => l

/-- Does a checked declaration generate code?  A bare `.declLocal id none` lowers to a frame
    slot only — no instructions — unless the object is a VLA (dynamic `alloca`); every other
    statement form (initializer stores, assignments, aggregates) generates code. -/
def declGeneratesCode (ss : List TStmt) : SemaM Bool := do
  let locals := match (← get).fn with | some f => f.locals | none => #[]
  return ss.any (fun t =>
    match t with
    | .declLocal id none => match locals[id]? with
      | some l => l.vlaSize.isSome || hasVLADim l.ty.ty
      | none => false
    | _ => true)



/-! ### AF-PRAGMA: `#pragma STDC FENV_ROUND` / `FENV_DEC_ROUND` scopes (C23 §7.6.2) -/

/-- Is `e` the AST marker expression of a rounding-mode scope (the parser emits it for a
    well-formed `#pragma STDC FENV_ROUND` / `FENV_DEC_ROUND` directive line)?  Returns
    the pragma's (decimal?, direction) spelling. -/
def roundScopeMarker? (e : AST.Expr) : Option (Bool × String) :=
  match e with
  | .call (.ident "__fenv_round_scope" _) [.ident d _] _ => some (false, d)
  | .call (.ident "__fenv_dec_round_scope" _) [.ident d _] _ => some (true, d)
  | _ => none

/-- The value of a rounding-direction spelling (the `<fenv.h>` macro values). -/
def roundDirValue (isDec : Bool) (dir : String) : Option Int :=
  if isDec then
    match dir with
    | "FE_DEC_TONEAREST" => some 0
    | "FE_DEC_DOWNWARD" => some 1
    | "FE_DEC_UPWARD" => some 2
    | "FE_DEC_TOWARDZERO" => some 3
    | "FE_DEC_TONEARESTFROMZERO" => some 4
    | _ => none
  else
    match dir with
    | "FE_TONEAREST" => some 0x0000
    | "FE_DOWNWARD" => some 0x0400
    | "FE_UPWARD" => some 0x0800
    | "FE_TOWARDZERO" => some 0x0C00
    | _ => none

/-- A call to a rounding-mode runtime function, declared as an external symbol if the TU
    does not declare it (the libc provides it at link time). -/
private def roundLibCall (name : String) (args : List TExpr) (loc : SrcLoc) : SemaM TExpr := do
  let ity : QType := (CType.int .int).q
  let fn : CType := .func ity (args.map (fun a => a.ty)) false true
  if (← lookupOrd name).isNone then
    declareOrd name (.global name fn.q .external)
  noteReferenced name
  let callee := mkCast .funcDecay (mkExpr (.var (.global name)) fn.q loc) (CType.pointer fn.q).q
  return mkExpr (.call callee args) ity loc

/-- The checked form of a rounding-mode scope marker: a call to the reserved marker
    symbol with the direction's value; `lowerRoundScopes` rewrites it into the save/set
    sequence of the scope. -/
def roundScopeTStmt (isDec : Bool) (dir : String) (loc : SrcLoc) : SemaM TStmt := do
  let some v := roundDirValue isDec dir |
    semaFail loc s!"internal: invalid rounding mode '{dir}'"
  let ity : QType := (CType.int .int).q
  let fn : CType := .func ity [ity] false true
  let callee := mkExpr (.var (.global (if isDec then "__fenv_dec_round_scope" else "__fenv_round_scope"))) fn.q loc
  return .expr (mkExpr (.call callee [intConstOf v .int loc]) ity loc)

/-! ## Statements (§6.8) -/

partial def checkStmt (h : SemaHooks) (s : AST.Stmt) : SemaM TStmt := do
  match s with
  | .compound items _ =>
    pushScope
    let mut out : List TStmt := []
    let mut pending : List String := []
    for it in items do
      match it with
      | .decl d =>
        -- C23: a label may precede a declaration; attach it to the first generated statement.
        let ss ← recover (h.declaration d) []
        match ss with
        | [] => pure ()          -- no runtime statement: keep the labels pending
        | s :: rest =>
          -- phase 2: a block-scope declaration that generates code (an object with an
          -- initializer, a VLA) gets the declaration's line before its first statement
          if (← getOpts).debug && (← declGeneratesCode ss) then
            out := out ++ [.marker (.srcLoc (declSrcLoc d))]
          out := out ++ [wrapLabels pending s] ++ rest
          pending := []
      | .stmt st =>
        -- phase 2: debug line marker before each statement (-g), and per-statement error recovery
        if (← getOpts).debug then out := out ++ [.marker (.srcLoc st.loc)]
        let ts ← recover (h.stmt st) .null
        out := out ++ [wrapLabels pending ts]
        pending := []
      | .label name _ loc =>
        defineLabel name loc
        pending := pending ++ [name]
    -- C23: a label may appear at the end of a compound statement (§6.8.1p2).
    if pending.length > 0 then out := out ++ [wrapLabels pending .null]
    popScope
    return .compound out
  | .expr attrs none _ =>
    -- phase 2: `[[fallthrough]];` / `__attribute__((fallthrough));` (for -Wimplicit-fallthrough)
    if attrs.any (fun a => a.name == "fallthrough" || a.name == "__fallthrough__") then
      return .marker .fallthrough
    return .null
  | .expr _ (some e) _ =>
    match roundScopeMarker? e with
    | some (isDec, dir) => roundScopeTStmt isDec dir s.loc
    | none => return .expr (← h.expr e)
  | .asm a loc => checkAsmStmt h a loc
  | .labeled name _ body loc =>
    defineLabel name loc
    let tb ← h.stmt body
    return .label name tb
  | .if_ _ c t e _ =>
    let cv ← checkCond h c s.loc
    let tt ← h.stmt t
    let te ← e.mapM (fun st => h.stmt st)
    return .if_ cv tt te
  | .switch_ _ e body loc =>
    let v ← h.rvalue e
    let tags := (← get).tags
    let some k := promotedIntKind tags v.ty.ty
      | semaFail loc "switch controlling expression must have integer type"
    let prom : QType := (CType.int k).q
    let cv := if v.ty.ty == .int k then v else mkCast .intToInt v prom
    modifyFn fun f =>
      { f with switchDepth := f.switchDepth + 1, switchCases := [] :: f.switchCases,
               switchHasDefault := false :: f.switchHasDefault, switchTypes := prom :: f.switchTypes }
    let tb ← h.stmt body
    let f ← getFn loc
    let cases := f.switchCases.headD []
    let hasDefault := f.switchHasDefault.headD false
    -- GNU case ranges (PH3-L2-CASERANGE): every range of this switch must not overlap the
    -- single case values or another range.  A plain `case v:` counts as the single-point
    -- range `v ... v`, and two closed ranges `a ... b` / `c ... d` conflict exactly when
    -- `a == c || (a < c && c <= b) || (c < a && a <= d)` — judged from the two lower
    -- bounds, which matches GCC 13.3 on all 88 two-label combinations (see the review
    -- CSV).  An empty range (`lo > hi`) selects nothing at runtime but still takes part
    -- in this endpoint check, so e.g. `case 4:` + `case 5 ... 4:` is accepted (warn only)
    -- while `case 5:` / `case 5 ... 5:` / `case 5 ... 4:` all conflict.  Duplicate single
    -- values are already diagnosed when the `.case_` label is visited, so singles are only
    -- compared against ranges here (never against each other).
    let rs := (caseRangesOf tb).toArray
    for (lo, hi) in rs do
      for v in cases do
        -- single `v` as the point range `v ... v` against `lo ... hi`
        if v == lo || (lo < v && v ≤ hi) then
          semaFail loc s!"duplicate (or overlapping) case value {v}"
    for i in [0:rs.size] do
      for j in [i+1:rs.size] do
        let (a, b) := rs[i]!
        let (c, d) := rs[j]!
        if a == c || (a < c && c ≤ b) || (c < a && a ≤ d) then
          semaFail loc s!"duplicate (or overlapping) case value in range {a} ... {b}"
    modifyFn fun f =>
      { f with switchDepth := f.switchDepth - 1, switchCases := f.switchCases.drop 1,
               switchHasDefault := f.switchHasDefault.drop 1, switchTypes := f.switchTypes.drop 1 }
    return .switch_ cv tb cases hasDefault
  | .caseRange loE hiE body loc =>
    let f ← getFn loc
    if f.switchDepth == 0 then semaFail loc "'case' label not within a switch statement"
    -- GNU extension: diagnosed only in strict ISO mode (`-std=cNN`), like GCC
    if (← getOpts).strict then pedWarn loc "case ranges are a GNU extension"
    let lo0 ← h.constInt loE
    let hi0 ← h.constInt hiE
    let s ← h.stmt body
    let some prom := f.switchTypes.head?
      | semaFail loc "internal: switch controlling type missing"
    let some k := intKindOf? (← get).tags prom.ty
      | semaFail loc "internal: switch controlling type is not an integer type"
    let lo := IntKind.wrap k lo0
    let hi := IntKind.wrap k hi0
    if lo > hi then warn loc "empty range specified"
    return .caseRange lo hi s
  | .case_ e body loc =>
    let f ← getFn loc
    if f.switchDepth == 0 then semaFail loc "'case' label not within a switch statement"
    let val ← h.constInt e
    let some prom := f.switchTypes.head?
      | semaFail loc "internal: switch controlling type missing"
    let some k := intKindOf? (← get).tags prom.ty
      | semaFail loc "internal: switch controlling type is not an integer type"
    let v := IntKind.wrap k val
    if (f.switchCases.headD []).contains v then
      semaFail loc s!"duplicate case value {v}"
    modifyFn fun f =>
      { f with switchCases := (v :: f.switchCases.headD []) :: f.switchCases.drop 1 }
    let tb ← h.stmt body
    return .case_ v tb
  | .default_ body loc =>
    let f ← getFn loc
    if f.switchDepth == 0 then semaFail loc "'default' label not within a switch statement"
    if f.switchHasDefault.headD false then semaFail loc "multiple 'default' labels in one switch"
    modifyFn fun f => { f with switchHasDefault := true :: f.switchHasDefault.drop 1 }
    let tb ← h.stmt body
    return .default_ tb
  | .while_ _ c body _ =>
    let cv ← checkCond h c s.loc
    modifyFn fun f => { f with loopDepth := f.loopDepth + 1 }
    let tb ← h.stmt body
    modifyFn fun f => { f with loopDepth := f.loopDepth - 1 }
    return .while_ cv tb
  | .doWhile _ body c _ =>
    modifyFn fun f => { f with loopDepth := f.loopDepth + 1 }
    let tb ← h.stmt body
    modifyFn fun f => { f with loopDepth := f.loopDepth - 1 }
    let cv ← checkCond h c s.loc
    return .doWhile tb cv
  | .for_ _ fi cond step body loc =>
    pushScope
    let init : Option TStmt ← match fi with
      | .none => pure none
      | .expr e => pure (some (.expr (← h.expr e)))
      | .decl d =>
        match (← h.declaration d) with
        | [] => pure none
        | ss => pure (some (.compound ss))
    let cv ← cond.mapM (fun e => checkCond h e loc)
    let sv ← step.mapM (fun e => h.expr e)
    modifyFn fun f => { f with loopDepth := f.loopDepth + 1 }
    let tb ← h.stmt body
    modifyFn fun f => { f with loopDepth := f.loopDepth - 1 }
    popScope
    return .for_ init cv sv tb
  | .goto_ name loc =>
    modifyFn fun f => { f with labelsUsed := (name, loc) :: f.labelsUsed }
    return .goto_ name
  | .continue_ loc =>
    let f ← getFn loc
    if f.loopDepth == 0 then semaFail loc "'continue' statement not within a loop"
    return .continue_
  | .break_ loc =>
    let f ← getFn loc
    if f.loopDepth == 0 && f.switchDepth == 0 then
      semaFail loc "'break' statement not within a loop or switch"
    return .break_
  | .return_ e loc =>
    let f ← getFn loc
    match e with
    | none =>
      if f.retTy.ty != .void then semaFail loc "non-void function must return a value"
      return .return_ none
    | some e =>
      if f.retTy.ty == .void then semaFail loc "void function must not return a value"
      return .return_ (some (← convertAssignCtx .ret h (← h.rvalue e) f.retTy loc))

/-! ### Lowering the rounding-mode scopes (C23 §7.6.2) -/

/-- One frame of the rounding-mode scope stack: an active scope (its direction, the local
    holding the saved mode) or the marker of a `break`/`continue` target (a jump out of it
    leaves only the scopes entered inside it). -/
inductive RoundFrame where
  | scope (isDec : Bool) (dirVal : Int) (saved : Nat)
  | brkpt

def RoundFrame.isScope : RoundFrame → Bool
  | .scope _ _ _ => true
  | .brkpt => false

/-- The scope frames of a frame stack, innermost first. -/
def roundScopesOf (fs : List RoundFrame) : List (Bool × Int × Nat) :=
  fs.filterMap (fun f =>
    match f with
    | .scope isDec v saved => some (isDec, v, saved)
    | .brkpt => none)

/-- Does the frame stack contain an active rounding-mode scope? -/
def roundActive (fs : List RoundFrame) : Bool := fs.any (·.isScope)

/-- The marker call of a rounding-mode scope (emitted by `roundScopeTStmt`). -/
private def roundMarker? (s : TStmt) : Option (Bool × Int × SrcLoc) :=
  match s with
  | .expr (.mk (.call (.mk (.var (.global n)) _ _) [.mk (.intConst v) _ _]) _ l) =>
    if n == "__fenv_round_scope" then some (false, v, l)
    else if n == "__fenv_dec_round_scope" then some (true, v, l)
    else none
  | _ => none

/-- One `fesetround` / `fe_dec_setround` call statement. -/
private def roundSetStmt (isDec : Bool) (arg : TExpr) : SemaM TStmt := do
  return .expr (← roundLibCall (if isDec then "fe_dec_setround" else "fesetround") [arg] arg.loc)

/-- The rounding-mode read (`fegetround` / `fe_dec_getround`). -/
private def roundGetExpr (isDec : Bool) (loc : SrcLoc) : SemaM TExpr :=
  roundLibCall (if isDec then "fe_dec_getround" else "fegetround") [] loc

/-- Restore the scope frames `scopes` (innermost first): each sets the rounding mode
    back to the value its scope saved on entry. -/
private partial def roundRestores (scopes : List (Bool × Int × Nat)) (floc : SrcLoc) :
    SemaM (List TStmt) := do
  match scopes with
  | [] => return []
  | fr :: rest =>
    let (isDec, _, saved) := fr
    let r ← roundSetStmt isDec (mkExpr (.var (.local saved)) (CType.int .int).q floc)
    let rs ← roundRestores rest floc
    return r :: rs

/-- The symbol names of the calls that keep the constant rounding mode (C23 §7.6.2p4):
    the rounding-management functions and the listed `<math.h>` functions (with their
    `f`/`l` suffixed variants). -/
private def roundMathNames : List String :=
  ["acos", "asin", "atan", "atan2", "ceil", "cos", "exp", "fabs", "floor", "fma",
   "fmod", "hypot", "log", "log2", "log10", "pow", "sin", "sqrt", "tan"]

/-- The callee symbol of a direct call, if any. -/
private def roundCalleeName (f : TExpr) : Option String :=
  match f.kind with
  | .cast _ g => match g.kind with | .var (.global n) => some n | _ => none
  | .var (.global n) => some n
  | _ => none

private def roundNoWrap (n : String) : Bool :=
  -- The internal scope-marker calls are not user code and stay unwrapped; every other
  -- call not in the `<math.h>` table (fenv functions included) runs in the dynamic
  -- mode and may change it (C23 §7.6.2p4).
  ["__fenv_round_scope", "__fenv_dec_round_scope"].contains n ||
  n.startsWith "__builtin" || n.startsWith "__atomic" || n.startsWith "__c11" ||
  n.startsWith "__sync" ||
  roundMathNames.contains n || (roundMathNames.map (· ++ "f")).contains n ||
  (roundMathNames.map (· ++ "l")).contains n

/-- Wrap one call in the dynamic-mode window (C23 §7.6.2p4): the arguments are evaluated
    first, in the constant mode (the scalar ones into temporaries), then the mode is
    switched to the dynamic mode for the call itself, the (possibly changed) dynamic mode
    is recorded back into the outermost scope's saved local, and the innermost constant
    mode is restored after it. -/
private partial def roundWrapCall (fs : List RoundFrame) (floc : SrcLoc) (f : TExpr)
    (args : List TExpr) (retTy : QType) : SemaM TExpr := do
  let scopes := roundScopesOf fs
  let some (_, _, dynSaved) := scopes.getLast? |
    return mkExpr (.call f args) retTy floc
  let (isDecIn, dirIn, _) := (scopes.head?).getD (false, 0, 0)
  let (isDecOut, _, _) := (scopes.getLast?).getD (false, 0, 0)
  let ity : QType := (CType.int .int).q
  let setDyn ← roundSetStmt isDecOut (mkExpr (.var (.local dynSaved)) ity floc)
  -- `saved = fegetround()` / `saved = fe_dec_getround()`: the call ran in the dynamic
  -- mode and may have changed it; the scope exit restores this updated value.
  let upd : TStmt :=
    .expr (mkExpr (.assign (mkExpr (.var (.local dynSaved)) ity floc)
      (← roundGetExpr isDecOut floc)) ity floc)
  let setBack ← roundSetStmt isDecIn (intConstOf dirIn .int floc)
  -- hoist the scalar arguments into temporaries (evaluated in the constant mode)
  let mut hoists : List TStmt := []
  let mut args2 : List TExpr := []
  for a in args do
    if a.ty.ty.isScalar then
      let tmp ← newLocal { name := "__fenv.arg", ty := a.ty,
                           align := (a.ty.alignOf? (← get).tags).getD 8, loc := floc }
      hoists := hoists ++ [.declLocal tmp (some (.mk false [.store 0 a none]))]
      args2 := args2 ++ [mkExpr (.var (.local tmp)) a.ty floc]
    else
      args2 := args2 ++ [a]
  let call := mkExpr (.call f args2) retTy floc
  if retTy.ty == .void then
    return mkExpr (.stmtExpr (hoists ++ [setDyn, .expr call, upd, setBack]) none) retTy floc
  else
    let rid ← newLocal { name := "__fenv.ret", ty := retTy,
                         align := (retTy.alignOf? (← get).tags).getD 8, loc := floc }
    return mkExpr (.stmtExpr (hoists ++ [setDyn,
      .declLocal rid (some (.mk false [.store 0 call none])), upd, setBack])
      (some (mkExpr (.var (.local rid)) retTy floc))) retTy floc

mutual

/-- Rewrite the calls of one expression under the active rounding-mode scopes `fs`
    (innermost first). -/
partial def roundFixExpr (fs : List RoundFrame) (e : TExpr) : SemaM TExpr := do
  match e.kind with
  | .call f args =>
    let f2 ← roundFixExpr fs f
    let args2 ← args.mapM (roundFixExpr fs)
    let wrap := roundActive fs &&
      (match roundCalleeName f2 with | some n => !(roundNoWrap n) | none => true)
    if wrap then
      roundWrapCall fs e.loc f2 args2 e.ty
    else
      return mkExpr (.call f2 args2) e.ty e.loc
  | .unary op a => return mkExpr (.unary op (← roundFixExpr fs a)) e.ty e.loc
  | .binary op a b =>
    return mkExpr (.binary op (← roundFixExpr fs a) (← roundFixExpr fs b)) e.ty e.loc
  | .cmp op a b =>
    return mkExpr (.cmp op (← roundFixExpr fs a) (← roundFixExpr fs b)) e.ty e.loc
  | .ptrAdd p i neg esz vla =>
    return mkExpr (.ptrAdd (← roundFixExpr fs p) (← roundFixExpr fs i) neg esz
      (← vla.mapM (roundFixExpr fs))) e.ty e.loc
  | .ptrDiff a b esz vla =>
    return mkExpr (.ptrDiff (← roundFixExpr fs a) (← roundFixExpr fs b) esz
      (← vla.mapM (roundFixExpr fs))) e.ty e.loc
  | .logAnd a b =>
    return mkExpr (.logAnd (← roundFixExpr fs a) (← roundFixExpr fs b)) e.ty e.loc
  | .logOr a b =>
    return mkExpr (.logOr (← roundFixExpr fs a) (← roundFixExpr fs b)) e.ty e.loc
  | .cond c t e2 =>
    return mkExpr (.cond (← roundFixExpr fs c) (← roundFixExpr fs t)
      (← roundFixExpr fs e2)) e.ty e.loc
  | .comma a b =>
    return mkExpr (.comma (← roundFixExpr fs a) (← roundFixExpr fs b)) e.ty e.loc
  | .assign lhs rhs =>
    return mkExpr (.assign (← roundFixExpr fs lhs) (← roundFixExpr fs rhs)) e.ty e.loc
  | .compoundAssign op lhs rhs cty psz =>
    return mkExpr (.compoundAssign op (← roundFixExpr fs lhs) (← roundFixExpr fs rhs) cty psz)
      e.ty e.loc
  | .cast k a => return mkExpr (.cast k (← roundFixExpr fs a)) e.ty e.loc
  | .addrOf a => return mkExpr (.addrOf (← roundFixExpr fs a)) e.ty e.loc
  | .deref a => return mkExpr (.deref (← roundFixExpr fs a)) e.ty e.loc
  | .member b off bf =>
    return mkExpr (.member (← roundFixExpr fs b) off bf) e.ty e.loc
  | .incDec pre inc a delta =>
    return mkExpr (.incDec pre inc (← roundFixExpr fs a) delta) e.ty e.loc
  | .vaArg a => return mkExpr (.vaArg (← roundFixExpr fs a)) e.ty e.loc
  | .builtin b args =>
    return mkExpr (.builtin b (← args.mapM (fun a => roundFixExpr fs a))) e.ty e.loc
  | .vlaSizeof sz => return mkExpr (.vlaSizeof (← roundFixExpr fs sz)) e.ty e.loc
  | .compoundLit obj init =>
    return mkExpr (.compoundLit obj (← roundFixInit fs init)) e.ty e.loc
  | .stmtExpr body result =>
    let (body2, _) ← roundStmts fs e.loc body
    let result2 ← result.mapM (fun r => roundFixExpr fs r)
    return mkExpr (.stmtExpr body2 result2) e.ty e.loc
  | _ => return e

/-- Rewrite a statement sequence under the rounding-mode scopes `fs` (innermost first);
    returns the rewritten statements and the frame stack after the sequence. -/
partial def roundStmts (fs : List RoundFrame) (floc : SrcLoc) :
    List TStmt → SemaM (List TStmt × List RoundFrame)
  | [] => return ([], fs)
  | s :: rest => do
    let (s2, fs1) ← roundFixStmt fs floc s
    let (rest2, fs2) ← roundStmts fs1 floc rest
    return (s2 :: rest2, fs2)

/-- Rewrite one statement under the rounding-mode scopes `fs` (innermost first): a scope
    marker becomes the save/set sequence of the scope (the frame is pushed), the end of a
    compound restores the scopes it opened, and jumps restore the scopes they leave. -/
partial def roundFixStmt (fs : List RoundFrame) (floc : SrcLoc) (s : TStmt) :
    SemaM (TStmt × List RoundFrame) := do
  if let some (isDec, v, loc) := roundMarker? s then
    let saved ← newLocal { name := "__fenv_saved", ty := (CType.int .int).q,
                            align := 4, loc := loc }
    let enter : TStmt := .declLocal saved
      (some (.mk false [.store 0 (← roundGetExpr isDec loc) none]))
    let set : TStmt ← roundSetStmt isDec (intConstOf v .int loc)
    return (TStmt.compound [enter, set], .scope isDec v saved :: fs)
  else
    match s with
    | .compound items =>
      let (items2, fs2) ← roundStmts fs floc items
      let opened := fs2.take (fs2.length - fs.length)
      let restores ← roundRestores (roundScopesOf opened) floc
      return (TStmt.compound (items2 ++ restores), fs)
    | .expr e => return (TStmt.expr (← roundFixExpr fs e), fs)
    | .declLocal id init =>
      let init2 ← init.mapM (roundFixInit fs)
      return (TStmt.declLocal id init2, fs)
    | .if_ c t e2 =>
      let c2 ← roundFixExpr fs c
      let (t2, _) ← roundFixStmt fs floc t
      let e3 ← match e2 with
        | some x =>
          let (x2, _) ← roundFixStmt fs floc x
          pure (some x2)
        | none => pure none
      return (TStmt.if_ c2 t2 e3, fs)
    | .while_ c b =>
      let c2 ← roundFixExpr fs c
      let (b2, _) ← roundFixStmt (.brkpt :: fs) floc b
      return (TStmt.while_ c2 b2, fs)
    | .doWhile b c =>
      let (b2, _) ← roundFixStmt (.brkpt :: fs) floc b
      let c2 ← roundFixExpr fs c
      return (TStmt.doWhile b2 c2, fs)
    | .for_ i c st b =>
      let i2 ← match i with
        | some x =>
          let (x2, _) ← roundFixStmt fs floc x
          pure (some x2)
        | none => pure none
      let c2 ← c.mapM (roundFixExpr fs)
      let st2 ← st.mapM (roundFixExpr fs)
      let (b2, _) ← roundFixStmt (.brkpt :: fs) floc b
      return (TStmt.for_ i2 c2 st2 b2, fs)
    | .switch_ e b cases hd =>
      let e2 ← roundFixExpr fs e
      let (b2, _) ← roundFixStmt (.brkpt :: fs) floc b
      return (TStmt.switch_ e2 b2 cases hd, fs)
    | .case_ v b =>
      let (b2, _) ← roundFixStmt fs floc b
      return (TStmt.case_ v b2, fs)
    | .caseRange lo hi b =>
      let (b2, _) ← roundFixStmt fs floc b
      return (TStmt.caseRange lo hi b2, fs)
    | .default_ b =>
      let (b2, _) ← roundFixStmt fs floc b
      return (TStmt.default_ b2, fs)
    | .label n b =>
      let (b2, _) ← roundFixStmt fs floc b
      return (TStmt.label n b2, fs)
    | .return_ e =>
      let e2 ← e.mapM (roundFixExpr fs)
      if roundActive fs then
        let restores ← roundRestores (roundScopesOf fs) floc
        -- §7.6.2: the return expression is still part of the scope; the modes are
        -- restored only after it has been evaluated.
        match e2 with
        | some v =>
          let rid ← newLocal { name := "__fenv.ret", ty := v.ty,
                               align := (v.ty.alignOf? (← get).tags).getD 8, loc := floc }
          return (TStmt.compound
            ([.declLocal rid (some (.mk false [.store 0 v none]))] ++ restores ++
            [TStmt.return_ (some (mkExpr (.var (.local rid)) v.ty floc))]), fs)
        | none => return (TStmt.compound (restores ++ [TStmt.return_ none]), fs)
      else
        return (TStmt.return_ e2, fs)
    | .break_ =>
      let scopes := roundScopesOf (fs.takeWhile (·.isScope))
      if scopes.isEmpty then
        return (s, fs)
      else
        let restores ← roundRestores scopes floc
        return (TStmt.compound (restores ++ [TStmt.break_]), fs)
    | .continue_ =>
      let scopes := roundScopesOf (fs.takeWhile (·.isScope))
      if scopes.isEmpty then
        return (s, fs)
      else
        let restores ← roundRestores scopes floc
        return (TStmt.compound (restores ++ [TStmt.continue_]), fs)
    | .goto_ l =>
      if roundActive fs then
        let restores ← roundRestores (roundScopesOf fs) floc
        return (TStmt.compound (restores ++ [TStmt.goto_ l]), fs)
      else
        return (s, fs)
    | _ => return (s, fs)

/-- Rewrite an initializer's stores under the rounding-mode scopes. -/
partial def roundFixInit (fs : List RoundFrame) (i : TInit) : SemaM TInit := do
  match i with
  | .mk zf items =>
    let items2 ← items.mapM (fun it =>
      match it with
      | .store off e bf => do return .store off (← roundFixExpr fs e) bf
      | other => return other)
    return .mk zf items2

end

/-- Lower the rounding-mode scope markers of a checked function body (C23 §7.6.2):
    every scope marker becomes the save/set sequence of the scope, every compound end,
    `return`, `goto`, `break` and `continue` restores the modes of the scopes it leaves,
    and calls that are not executed in the constant mode are wrapped in the dynamic-mode
    window. -/
private partial def lowerRoundScopes (floc : SrcLoc) (s : TStmt) : SemaM TStmt := do
  let (s2, _) ← roundFixStmt [] floc s
  return s2

/-! ## Function definitions (§6.9.1) -/

mutual
/-- §6.8.6.1p1 helper: walk a checked statement, collecting for every `goto` and label the
    snapshot of the enclosing blocks — innermost-first `(block id, count of variably
    modified declarations seen so far in that block)` pairs. `nid` allocates block ids;
    the updated snapshot is threaded through statement sequences. -/
private partial def vlaWalkItems (isVM : Nat → Bool) :
    List TStmt → List (Nat × Nat) → Nat →
    Nat × List (Nat × Nat) × List (String × List (Nat × Nat)) × List (String × List (Nat × Nat))
  | [], vm, nid => (nid, vm, [], [])
  | it :: rest, vm, nid =>
    let (n1, vm1, j1, l1) := vlaWalkStmt isVM it vm nid
    let (n2, vm2, j2, l2) := vlaWalkItems isVM rest vm1 n1
    (n2, vm2, j1 ++ j2, l1 ++ l2)

private partial def vlaWalkStmt (isVM : Nat → Bool) :
    TStmt → List (Nat × Nat) → Nat →
    Nat × List (Nat × Nat) × List (String × List (Nat × Nat)) × List (String × List (Nat × Nat))
  | .declLocal id _, vm, nid =>
    let vm := match vm with
      | (i, c) :: tl => if isVM id then (i, c + 1) :: tl else vm
      | [] => vm
    (nid, vm, [], [])
  | .compound items, vm, nid =>
    let (n1, _, j, l) := vlaWalkItems isVM items ((nid, 0) :: vm) (nid + 1)
    (n1, vm, j, l)
  | .label nm b, vm, nid =>
    let (n1, vm1, j, l) := vlaWalkStmt isVM b vm nid
    (n1, vm1, j, (nm, vm) :: l)
  | .goto_ nm, vm, nid => (nid, vm, [(nm, vm)], [])
  | .if_ _ t e, vm, nid =>
    let (n1, vm1, j1, l1) := vlaWalkStmt isVM t vm nid
    let (n2, vm2, j2, l2) := match e with
      | some e => vlaWalkStmt isVM e vm1 n1
      | none => (n1, vm1, [], [])
    (n2, vm2, j1 ++ j2, l1 ++ l2)
  | .while_ _ b, vm, nid =>
    let (n1, vm1, j, l) := vlaWalkStmt isVM b vm nid
    (n1, vm1, j, l)
  | .doWhile b _, vm, nid =>
    let (n1, vm1, j, l) := vlaWalkStmt isVM b vm nid
    (nid, vm1, j, l)
  | .for_ init _ _ body, vm, nid =>
    let vm1 := (nid, 0) :: vm
    let (n1, _, j1, l1) := match init with
      | some (.compound items) => vlaWalkItems isVM items vm1 (nid + 1)
      | some other => vlaWalkStmt isVM other vm1 (nid + 1)
      | none => (nid + 1, vm1, [], [])
    let (n2, _, j2, l2) := vlaWalkStmt isVM body vm1 n1
    (n2, vm, j1 ++ j2, l1 ++ l2)
  | .switch_ _ b _ _, vm, nid =>
    let (n1, vm1, j, l) := vlaWalkStmt isVM b vm nid
    (n1, vm1, j, l)
  | .case_ _ b, vm, nid | .caseRange _ _ b, vm, nid =>
    let (n1, vm1, j, l) := vlaWalkStmt isVM b vm nid
    (n1, vm1, j, l)
  | .default_ b, vm, nid =>
    let (n1, vm1, j, l) := vlaWalkStmt isVM b vm nid
    (n1, vm1, j, l)
  | _, vm, nid => (nid, vm, [], [])
end

/-- §6.8.6.1p1: is the jump from snapshot `g` to snapshot `l` invalid? Snapshots are
    innermost-first `(block id, VM declaration count)` pairs. The jump enters the scope of
    a variably modified declaration iff some block of the label's chain has a nonzero
    count at the label while the goto's chain either does not contain that block or has
    seen fewer of its declarations (i.e. the declaration lies between the two points). -/
private def vlaJumpInvalid (g l : List (Nat × Nat)) : Bool :=
  l.any (fun p =>
    p.2 > 0 &&
    match g.find? (fun q => q.1 == p.1) with
    | some (_, cg) => cg < p.2
    | none => true)

/-- Shared tail of a function definition (prototype-style or K&R): the §6.9.1p5 parameter
    redeclaration check, `__func__` (§6.4.4.6p1), body checking, the §6.8.6.1p6 label check,
    `main`'s implicit `return 0` (§5.1.2.2.3p5) and the TU function entry. -/
private def finishFunctionDef (h : SemaHooks) (name : String) (fty : QType)
    (isStatic isInline isWeak noreturn : Bool) (pids : List Nat) (paramNames : List String)
    (prelude : List TStmt) (body : AST.Stmt) (retTyName : Option String := none)
    (loc : SrcLoc) : SemaM Unit := do
  -- §6.9.1p5: a parameter name shall not be redeclared in the function body (outermost
  -- declarations of the body only: inner blocks may shadow a parameter).
  match body with
  | .compound items _ =>
    for it in items do
      match it with
      | .decl (.normal _ _ inits _) =>
        for i in inits do
          if let some n := i.decl.name then
            if paramNames.contains n then
              semaFail i.decl.loc s!"parameter '{n}' redeclared in function body"
      | _ => pure ()
  | _ => pure ()
  -- `__func__` (§6.4.4.6p1): a static const char array holding the function name.
  let sym ← freshName s!"__func__.{name}"
  let elem : QType := .mk (.int .char) { const := true, volatile := false, restrict := false, atomic := false }
  let ty2 : QType := .mk (.array elem (.known (name.length + 1))) {}
  let mut bytes : Array UInt8 := (name.toList.map (fun c => c.toNat.toUInt8)).toArray
  bytes := bytes.push 0
  addGlobal { name := sym, ty := ty2, align := 1, isStatic := true, readOnly := true, loc := loc, init := some [.bytes bytes] }
  declareOrd "__func__" (.global sym ty2 .internal)
  let tbody ← h.stmt body
  -- AF-PRAGMA: lower the rounding-mode scope markers (C23 §7.6.2) while the function
  -- scope is still open (the pass allocates the saved-mode temporaries).
  let tbody ← lowerRoundScopes loc tbody
  popScope
  let f ← getFn loc
  -- Every goto target must be defined in the same function (§6.8.6.1p6).
  for (n, l) in f.labelsUsed do
    if !f.labelsDefined.contains n then semaFail l s!"use of undeclared label '{n}'"
  -- §6.8.6.1p1: a goto shall not jump into the scope of an identifier with variably
  -- modified type. Walk the checked body: `vm` holds, for each enclosing block
  -- (innermost first), the number of variably modified declarations seen so far in it;
  -- each goto and label records that snapshot, and a jump is invalid when the label's
  -- snapshot shows it entering a block that already contains such a declaration.
  let isVM := fun id : Nat =>
    match f.locals[id]? with
    | some l => l.vlaSize.isSome || hasVLADim l.ty.ty
    | none => false
  let (_, _, gotos, labels) := vlaWalkStmt isVM tbody [] 0
  for (n, g) in gotos do
    match labels.find? (fun p => p.1 == n) with
    | some (_, l) =>
      if vlaJumpInvalid g l then
        match f.labelsUsed.find? (fun p => p.1 == n) with
        | some (_, gl) => semaFail gl s!"jump into scope of identifier with variably modified type"
        | none => pure ()
    | none => pure ()
  -- K&R entry conversions (declLocal + assignment of the promoted slot to the
  -- declared-type body object) run before the body.
  let tbody := if prelude.isEmpty then tbody else .compound (prelude ++ [tbody])
  -- `main`: reaching the closing brace returns 0 (§5.1.2.2.3p5).
  let retk := intKindOf? (← get).tags f.retTy.ty
  let tbody := match retk with
    | some k => if name == "main" then .compound [tbody, .return_ (some (intConstOf 0 k loc))] else tbody
    | none => tbody
  let tf : TFunction := { name := name, ty := fty, params := pids, locals := f.locals, body := tbody,
                          isStatic := isStatic, isInline := isInline, isWeak := isWeak,
                          noreturn := noreturn, retTyName := retTyName, loc := loc }
  modify fun s => { s with funcs := s.funcs.push tf, fn := none }

/-- Check a function definition and append it to the TU. -/
def checkFunctionDef (h : SemaHooks) (specs : List AST.DeclSpec) (d : AST.Declarator) (body : AST.Stmt) (loc : SrcLoc) : SemaM Unit := do
  let (base, info) ← specsToType h specs loc
  let some name := d.name | semaFail loc "function definition without a name"
  let fty ← applyDerived h base d.derived d.loc
  let (ret, params, variadic) ← match fty.ty with
    | .func r ps v _ => pure (r, ps, v)
    | _ => semaFail loc "function definition does not declare a function"
  if info.constexpr then
    semaFail loc "constexpr cannot be applied to a function"
  checkFileRedecl name fty loc
  match (← get).fileSyms.get? name with
  | some (_, _, true, _) => semaFail loc s!"redefinition of '{name}'"
  | _ => pure ()
  let link := if info.storage == some .static then Linkage.internal else Linkage.external
  declareOrd name (.global name fty link)
  modify fun s => { s with fileSyms := s.fileSyms.insert name (fty, link, true, false), fn := some { name := name, retTy := ret, variadic := variadic } }
  pushScope
  let paramDecls := match d.derived.head? with
    | some (.func ps _ _) => ps
    | _ => []
  let mut pids : List Nat := []
  for (pd, pty) in paramDecls.zip params do
    let pname := pd.decl.name.getD ""
    -- C11 requires every parameter of a function *definition* to be named (§6.9.1p5);
    -- C23 allows unnamed parameters.
    if pd.decl.name.isNone && (← getOpts).preC23 then
      semaFail pd.decl.loc "parameter name omitted"
    -- the typedef name when the parameter is declared with exactly a typedef name (debug info)
    let ptyName : Option String := if pd.decl.derived.isEmpty then specTyName pd.specs else none
    let id ← newLocal { name := pname, ty := pty, align := (pty.alignOf? (← get).tags).getD 8, isParam := true, loc := pd.decl.loc, tyName := ptyName }
    if pname != "" then declareOrd pname (.local id pty)
    pids := pids ++ [id]
  -- A VLA parameter (`int a[n][m]`) decays to a pointer to its second dimension, but the
  -- parameter object still has the full variably-modified array type: record the runtime
  -- size (re-derived after all parameters are in scope, so size expressions can refer to
  -- any earlier parameter) on the parameter local, like a block-scope VLA.
  for ((pdecl, pty0), pid) in (paramDecls.zip params).zip pids do
    if let .pointer pt := pty0.ty then
      if hasVLADim pt.ty then
        let (pbase, _) ← specsToType h pdecl.specs pdecl.decl.loc
        -- Re-derive the parameter's type, dropping the outermost array dimension: the
        -- recorded size must be the *step* of the decayed pointer (the row size), not the
        -- full array product (`int a[n][m]` steps by `m * sizeof(int)`).
        let dsStep : List AST.Derived :=
          match pdecl.decl.derived with
          | .array _ _ _ _ :: tl => if tl.isEmpty then pdecl.decl.derived else tl
          | _ => pdecl.decl.derived
        let (_, pvlaSz) ← applyDerivedFull h pbase dsStep pdecl.decl.loc
        if let some sz := pvlaSz then
          modifyFn fun f => { f with locals := f.locals.set! pid { f.locals[pid]! with vlaSize := some sz } }
  finishFunctionDef h name fty (link == .internal) info.isInline
    (info.isInline && info.storage.isNone) info.noreturn pids
    (paramDecls.filterMap (fun pd => pd.decl.name)) []
    (retTyName := match d.derived with
      | [.func _ _ _] => specTyName specs
      | _ => none) body loc

/-- K&R function definition (C11 §6.9.1p5): `int f(a, b) int a; char *b; { ... }`. The
    identifier list of the declarator names the parameters; the declaration list before the
    body declares them (in C11 an undeclared parameter is an error). The declared parameter
    types undergo the default argument promotions to form the (unprototyped) function type;
    the parameter objects in the body keep their declared types. -/
def checkFunctionDefKR (h : SemaHooks) (specs : List AST.DeclSpec) (d : AST.Declarator)
    (krDecls : List AST.Decl) (body : AST.Stmt) (loc : SrcLoc) : SemaM Unit := do
  let (base, info) ← specsToType h specs loc
  let some name := d.name | semaFail loc "function definition without a name"
  -- the identifier list comes from the trailing `.funcOld` derivation
  let krNames := (d.derived.filterMap
    (fun dd => match dd with | .funcOld ns _ => some ns | _ => none)).head?.getD []
  -- return type: apply every derivation except the identifier list
  let retDerived := d.derived.filter (fun dd => match dd with | .funcOld _ _ => false | _ => true)
  let ret ← applyDerived h base retDerived d.loc
  -- parameter declarations
  let mut pdecls : List (String × QType × Option String × SrcLoc) := []
  for kd in krDecls do
    match kd with
    | .normal _ kspecs kinits kloc =>
      for i in kinits do
        let some n := i.decl.name | semaFail i.decl.loc "parameter declaration requires a name"
        let (baseT, _) ← specsToType h kspecs i.decl.loc
        let t0 ← applyDerived h baseT i.decl.derived i.decl.loc
        -- array and function parameters decay to pointers (§6.9.1p? as in prototypes)
        let pty : QType := match t0.ty with
          | .array e _ => (CType.pointer e).q
          | .func .. => (CType.pointer t0).q
          | _ => t0
        pdecls := pdecls ++ [(n, pty, if i.decl.derived.isEmpty then specTyName kspecs else none, i.decl.loc)]
    | _ => semaFail loc "invalid parameter declaration in K&R function definition"
  -- every identifier-list name must be declared, and vice versa (§6.9.1p6)
  for n in krNames do
    unless pdecls.any (fun p => p.1 == n) do
      semaFail loc s!"parameter '{n}' has no declaration in the declaration list"
  for d2 in pdecls do
    unless krNames.contains d2.1 do
      semaFail d2.2.2.2 s!"declaration for parameter '{d2.1}' but no such parameter in the identifier list"
  let mut seen : List String := []
  for (n, _, _, l2) in pdecls do
    if seen.contains n then semaFail l2 s!"duplicate parameter name '{n}'"
    seen := n :: seen
  -- the function type is unprototyped; each parameter contributes its
  -- default-argument-promoted type (§6.9.1p10)
  let tags := (← get).tags
  let params := pdecls.map (fun (_, t, _) => defaultArgPromoteTy tags t)
  let fty := (CType.func ret params false false).q
  if info.constexpr then
    semaFail loc "constexpr cannot be applied to a function"
  checkFileRedecl name fty loc
  match (← get).fileSyms.get? name with
  | some (_, _, true, _) => semaFail loc s!"redefinition of '{name}'"
  | _ => pure ()
  let link := if info.storage == some .static then Linkage.internal else Linkage.external
  declareOrd name (.global name fty link)
  modify fun s => { s with fileSyms := s.fileSyms.insert name (fty, link, true, false),
                           fn := some { name := name, retTy := ret, variadic := false } }
  pushScope
  let mut pids : List Nat := []
  let mut prelude : List TStmt := []
  for (nm, t, tyN, l2) in pdecls do
    let pt := defaultArgPromoteTy tags t
    -- the slot carries the promoted type (the parameter type of the unprototyped
    -- function type); when the promotion changed the declared type, the body object
    -- keeps the declared type and an entry conversion copies the slot into it
    -- (C11 6.9.1p10: the argument is converted as if by assignment to the declared type)
    let slot ← newLocal { name := nm, ty := pt, align := (pt.alignOf? tags).getD 8, isParam := true, loc := l2, tyName := tyN }
    if pt == t then
      declareOrd nm (.local slot pt)
    else
      let bid ← newLocal { name := nm, ty := t, align := (t.alignOf? tags).getD 8, loc := l2, tyName := tyN }
      declareOrd nm (.local bid t)
      let rhs ← h.convertAssign (TExpr.mk (.var (.local slot)) pt l2) t.unqual l2
      let lhs : TExpr := TExpr.mk (.var (.local bid)) t l2
      prelude := prelude ++ [.declLocal bid none,
        .expr (TExpr.mk (.assign lhs rhs) t.unqual l2)]
    pids := pids ++ [slot]
  finishFunctionDef h name fty (link == .internal) info.isInline
    (info.isInline && info.storage.isNone) info.noreturn pids (pdecls.map (·.1)) prelude
    (retTyName := if retDerived.isEmpty then specTyName specs else none) body loc

/-! ## Translation unit (§6.9) -/

/-- One external declaration (phase 2: `Sema.Main.analyzeDiags` wraps each call in `recover`). -/
def analyzeExternal (h : SemaHooks) (ed : AST.ExternalDecl) : SemaM Unit := do
  match ed with
  | .funcDef _ specs d body loc => checkFunctionDef h specs d body loc
  | .funcDefKR _ specs d krDecls body loc => checkFunctionDefKR h specs d krDecls body loc
  | .decl d => let _ ← h.declaration d
  | .asm text _ => modify fun s => { s with toplevelAsm := s.toplevelAsm.push text }

/-- End of the translation unit: tentative definitions (§6.9.2). -/
def finishTU : SemaM Unit := do
  -- Tentative definitions (§6.9.2): file-scope objects declared but never defined
  -- get zero-initialised storage at the end of the translation unit.
  let st ← get
  for (n, (ty, link, defined, tentative)) in st.fileSyms.toList do
    if !defined && tentative && !ty.ty.isFunction then
      -- a `_Alignas` tentative definition already emitted its placeholder global
      -- (with the requested alignment) at declaration time; only the rest is added here
      unless st.globals.any (fun g => g.name == n) do
        -- debug info (MAN120): the typedef name when the declared type is exactly a
        -- typedef name; matched against the recorded typedefs (best effort, first match)
        let tyN := (st.typedefs.find? (fun p => p.2 == ty)).map (fun p => p.1)
        addGlobal { name := n, ty := ty, align := (ty.alignOf? st.tags).getD 1, init := none,
                    isStatic := link == .internal, tyName := tyN }

/-- Analyze all external declarations of a translation unit. -/
def analyzeTU (h : SemaHooks) (tu : AST.TranslationUnit) : SemaM Unit := do
  for ed in tu.decls do analyzeExternal h ed
  finishTU

end C23.Sema
