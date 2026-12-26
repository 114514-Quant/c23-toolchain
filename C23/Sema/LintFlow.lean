/-
  C23.Sema.LintFlow — control-flow analyses of the TAST lint pass
  (phase 2, ELEC-500; docs/PHASE2.md §Diagnostics).

  Pure functions over the typed AST, used by `Sema.Lint.lintTU`:
  * `lintFallsThrough` — can control reach the end of a statement?
  * `lintSwitchDiags`  — -Wimplicit-fallthrough: a case that reaches the next case label
    without `break`/`return`/… and without a `TStmt.marker .fallthrough` statement.
  * `lintUnusedLabels` — -Wunused-label: a label no `goto` jumps to.
    read on a path where it is not definitely assigned; conservative, no false alarms).

  OWNER: agent PH2-WARN-LINT (ELEC-503).
-/
import C23.Core.TAST
import C23.Core.LangOpts

namespace C23.Sema
open C23.TAST

/-! ## Small expression helpers -/

/-- Strip conversions that do not change the value a warning looks at
    (integer conversions, no-op and lvalue-to-rvalue casts). -/
partial def lintStripConv (e : TExpr) : TExpr :=
  match e with
  | .mk (.cast k inner) _ _ =>
      if k == .intToInt || k == .noop || k == .lvalueToRvalue || k == .funcDecay
          || k == .arrayDecay then lintStripConv inner else e
  | _ => e

/-- Strip the `toBool` conversion of a controlling expression. -/
partial def lintStripBool (e : TExpr) : TExpr :=
  match e with
  | .mk (.cast _ inner) _ _ => lintStripBool inner
  | _ => e

/-- Is the (already converted) controlling expression the constant true? -/
def lintConstTrue (e : TExpr) : Bool :=
  match lintStripBool e with
  | .mk (.intConst v) _ _ => v != 0
  | _ => false

/-- Is the controlling expression the constant false? -/
def lintConstFalse (e : TExpr) : Bool :=
  match lintStripBool e with
  | .mk (.intConst v) _ _ => v == 0
  | _ => false

/-- The standard-library functions that never return (C23 7.31.1, POSIX). -/
def lintStdNoreturn : List String :=
  ["abort", "exit", "_Exit", "_exit", "quick_exit", "longjmp", "siglongjmp",
   "pthread_exit", "thrd_exit"]

/-- Is `e` a call of a function that cannot return (a `noreturn` function of this TU,
    a standard `noreturn` library function, `__builtin_unreachable` or
    `__builtin_trap`)? -/
def lintNoreturnCall (noreturns : List String) (e : TExpr) : Bool :=
  match e.kind with
  | .builtin b _ => b == .unreachable || b == .trap
  | .call f _ =>
      match (lintStripConv f).kind with
      | .var (.global name) => noreturns.contains name || lintStdNoreturn.contains name
      | _ => false
  | _ => false

/-! ## Statement locations -/

/-- Best-effort source location of a statement (statements carry no location of their
    own; the first expression inside is used). -/
partial def lintStmtLoc (locals : Array LocalVar) : TStmt → SrcLoc
  | .expr e => e.loc
  | .declLocal id _ => match locals[id]? with
    | some v => v.loc
    | none => {}
  | .if_ c _ _ => c.loc
  | .while_ c _ => c.loc
  | .doWhile _ c => c.loc
  | .for_ _ (some c) _ _ => c.loc
  | .switch_ e _ _ _ => e.loc
  | .return_ (some e) => e.loc
  | .label _ b => lintStmtLoc locals b
  | .case_ _ b | .caseRange _ _ b => lintStmtLoc locals b
  | .default_ b => lintStmtLoc locals b
  | .marker (.srcLoc l) => l
  | _ => {}

/-! ## Fall-through analysis -/

/-- Can control reach a `break` of the loop whose body this statement is in?
    Breaks inside a nested loop or switch bind to that construct and do not
    count; constant conditions prune unreachable arms. -/
partial def lintCanBreak : TStmt → Bool
  | .break_ => true
  | .return_ _ | .goto_ _ | .continue_ => false
  | .compound items => items.any lintCanBreak
  | .label _ b | .case_ _ b | .caseRange _ _ b | .default_ b => lintCanBreak b
  | .if_ c t (some e) =>
      if lintConstTrue c then lintCanBreak t
      else if lintConstFalse c then lintCanBreak e
      else lintCanBreak t || lintCanBreak e
  | .if_ c t none => if lintConstFalse c then false else lintCanBreak t
  -- a break lexically inside a nested loop or switch binds to that construct
  | .while_ _ _ | .doWhile _ _ | .for_ _ _ _ _ | .switch_ _ _ _ _ => false
  | _ => false

/-- Can control reach the end of `s` (fall through to whatever follows)?
    `noreturns` lists the names of functions with the `noreturn` attribute. -/
partial def lintFallsThrough (noreturns : List String) : TStmt → Bool
  | .return_ _ | .goto_ _ | .break_ | .continue_ => false
  | .compound items => items.all (lintFallsThrough noreturns)
  | .expr e => !lintNoreturnCall noreturns e
  | .if_ c t (some e) =>
      if lintConstTrue c then lintFallsThrough noreturns t
      else if lintConstFalse c then lintFallsThrough noreturns e
      else lintFallsThrough noreturns t || lintFallsThrough noreturns e
  | .if_ _ _ none => true
  | .while_ c body => if lintConstTrue c then lintCanBreak body else true
  | .doWhile body c => if lintConstTrue c then lintCanBreak body else true
  | .for_ _ c _ body =>
      match c with
      | some c => if lintConstTrue c then lintCanBreak body else true
      | none => lintCanBreak body
  | .label _ b => lintFallsThrough noreturns b
  | .case_ _ b | .caseRange _ _ b => lintFallsThrough noreturns b
  | .default_ b => lintFallsThrough noreturns b
  | .switch_ _ _ _ hasDefault => !hasDefault
  | _ => true

/-! ## Switch segments (for -Wimplicit-fallthrough) -/

/-- Flatten a statement for switch-segment analysis: compound statements disappear,
    every other statement (in particular `case`/`default`) stays an atom. -/
partial def lintFlat : TStmt → List TStmt
  | .compound items => items.flatMap lintFlat
  | other => [other]

/-- Split a flattened switch body into the statement list of each `case`/`default`
    segment.  Statements before the first case label form the first segment. -/
partial def lintSegs : List TStmt → List TStmt → List (List TStmt) → List (List TStmt)
  | [], cur, acc => (cur :: acc).reverse
  | s :: rest, cur, acc =>
    match s with
    | .case_ _ b | .caseRange _ _ b => lintSegs (lintFlat b ++ rest) [] (cur :: acc)
    | .default_ b => lintSegs (lintFlat b ++ rest) [] (cur :: acc)
    | other => lintSegs rest (cur ++ [other]) acc

/-- Does a switch segment reach its next case label (and is the fall-through not
    annotated with `[[fallthrough]];`)? -/
partial def lintSegFalls (noreturns : List String) : List TStmt → Bool
  | [] => true
  | s :: rest =>
    match s with
    | .marker .fallthrough => false
    | .marker _ => lintSegFalls noreturns rest
    -- a label (or a stray case) does not fall through by itself: its body decides.
    -- Splice the body in front of the rest instead of skipping the statement —
    -- skipping would report a fall-through when a segment ENDS in a label whose
    -- body exits (`lab: if (..) return; else goto out;`).
    | .label _ b | .case_ _ b | .caseRange _ _ b | .default_ b =>
      lintSegFalls noreturns (b :: rest)
    | other => lintFallsThrough noreturns other && lintSegFalls noreturns rest


/-! ## Generic statement/expression walker -/

/- Walk every statement of `s` (pre-order) and every expression, threading state `st`.
    `fs` is applied to each statement before its children are visited, `fe` to each
    expression before its children. -/
mutual
  partial def lintWalkStmt {σ : Type} (fs : TStmt → σ → σ) (fe : TExpr → σ → σ)
      (s : TStmt) (st : σ) : σ :=
    let st := fs s st
    match s with
    | .expr e => lintWalkExpr fs fe e st
    | .declLocal _ init => match init with
      | some i => lintWalkInit fs fe i st
      | none => st
    | .compound items => items.foldl (fun acc s => lintWalkStmt fs fe s acc) st
    | .if_ c t (some e) =>
        let st := lintWalkExpr fs fe c st
        let st := lintWalkStmt fs fe t st
        lintWalkStmt fs fe e st
    | .if_ c t none =>
        let st := lintWalkExpr fs fe c st
        lintWalkStmt fs fe t st
    | .while_ c body =>
        let st := lintWalkExpr fs fe c st
        lintWalkStmt fs fe body st
    | .doWhile body c =>
        let st := lintWalkStmt fs fe body st
        lintWalkExpr fs fe c st
    | .for_ init cond step body =>
        let st := match init with | some x => lintWalkStmt fs fe x st | none => st
        let st := match cond with | some x => lintWalkExpr fs fe x st | none => st
        let st := match step with | some x => lintWalkExpr fs fe x st | none => st
        lintWalkStmt fs fe body st
    | .switch_ e body _ _ =>
        let st := lintWalkExpr fs fe e st
        lintWalkStmt fs fe body st
    | .label _ b => lintWalkStmt fs fe b st
    | .case_ _ b | .caseRange _ _ b => lintWalkStmt fs fe b st
    | .default_ b => lintWalkStmt fs fe b st
    | .return_ e => match e with | some r => lintWalkExpr fs fe r st | none => st
    | _ => st

  partial def lintWalkExpr {σ : Type} (fs : TStmt → σ → σ) (fe : TExpr → σ → σ)
      (e : TExpr) (st : σ) : σ :=
    let st := fe e st
    match e.kind with
    | .intConst _ | .floatConst _ | .strLit _ | .var _ => st
    | .unary _ a => lintWalkExpr fs fe a st
    | .binary _ a b => lintWalkExpr fs fe b (lintWalkExpr fs fe a st)
    | .cmp _ a b => lintWalkExpr fs fe b (lintWalkExpr fs fe a st)
    | .logAnd a b | .logOr a b => lintWalkExpr fs fe b (lintWalkExpr fs fe a st)
    | .comma a b => lintWalkExpr fs fe b (lintWalkExpr fs fe a st)
    | .assign l r => lintWalkExpr fs fe r (lintWalkExpr fs fe l st)
    | .cond c t e =>
        let st := lintWalkExpr fs fe t (fe c st)
        lintWalkExpr fs fe e st
    | .call f args => args.foldl (fun acc a => lintWalkExpr fs fe a acc) (lintWalkExpr fs fe f st)
    | .builtin _ args => args.foldl (fun acc a => lintWalkExpr fs fe a acc) st
    | .cast _ a => lintWalkExpr fs fe a st
    | .addrOf a | .deref a => lintWalkExpr fs fe a st
    | .member a _ _ => lintWalkExpr fs fe a st
    | .ptrAdd p i _ _ vla =>
        let st := lintWalkExpr fs fe i (lintWalkExpr fs fe p st)
        match vla with | some v => lintWalkExpr fs fe v st | none => st
    | .ptrDiff a b _ vla =>
        let st := lintWalkExpr fs fe b (lintWalkExpr fs fe a st)
        match vla with | some v => lintWalkExpr fs fe v st | none => st
    | .compoundLit _ init => lintWalkInit fs fe init st
    | .stmtExpr body res =>
        let st := body.foldl (fun acc s => lintWalkStmt fs fe s acc) st
        match res with | some r => lintWalkExpr fs fe r st | none => st
    | _ => st

  partial def lintWalkInit {σ : Type} (_fs : TStmt → σ → σ) (fe : TExpr → σ → σ)
      (i : TInit) (st : σ) : σ :=
    match i with
    | .mk _ items => items.foldl (fun acc it =>
      match it with
      | .store _ e _ => fe e acc
      | _ => acc) st
end

/-! ## -Wimplicit-fallthrough -/

/-- -Wimplicit-fallthrough diagnostics of one switch body. -/
def lintSwitchSegs (noreturns : List String) (opts : LangOpts) (locals : Array LocalVar)
    (body : TStmt) (k : Array Diag) : Array Diag :=
  let segs := lintSegs (lintFlat body) [] []
  let n := segs.length
  (List.range n).foldl (fun k i =>
    if i == 0 || i + 1 >= n then k
    else
      let seg := segs[i]!
      if seg.isEmpty then k
      else if lintSegFalls noreturns seg then
        match segs[i + 1]! with
        | next :: _ =>
          match opts.warn.diag? "implicit-fallthrough" (lintStmtLoc locals next)
              "unannotated fall-through between switch labels" with
          | some d => k.push d
          | none => k
        | [] => k
      else k) k

/-- Walk a function body, reporting -Wimplicit-fallthrough for every switch case that
    reaches the next case label without `break`/`return`/`[[fallthrough]]`. -/
def lintSwitchDiags (noreturns : List String) (opts : LangOpts) (locals : Array LocalVar)
    (s : TStmt) (k : Array Diag) : Array Diag :=
  let fs : TStmt → Array Diag → Array Diag := fun st acc =>
    match st with
    | .switch_ _ body _ _ => lintSwitchSegs noreturns opts locals body acc
    | _ => acc
  lintWalkStmt fs (fun _ acc => acc) s k

/-! ## -Wunused-label -/

structure LabelSt where
  labels : List (String × SrcLoc) := []
  gotos : List String := []


/-- Labels defined in `s` (name, best-effort location) and the labels `goto` jumps to. -/
def lintLabelInfo (locals_ : Array LocalVar) (s : TStmt) : LabelSt :=
  let fs : TStmt → LabelSt → LabelSt := fun st acc =>
    match st with
    | .label name b => { acc with labels := (name, lintStmtLoc locals_ b) :: acc.labels }
    | .goto_ l => { acc with gotos := l :: acc.gotos }
    | _ => acc
  lintWalkStmt fs (fun _ acc => acc) s {}


/-- -Wunused-label diagnostics of one function body. -/
def lintUnusedLabels (opts : LangOpts) (locals : Array LocalVar) (s : TStmt) :
    Array Diag :=
  let info := lintLabelInfo locals s
  info.labels.foldl (fun k (name, loc) =>
    if info.gotos.contains name then k
    else match opts.warn.diag? "unused-label" loc s!"label '{name}' defined but not used" with
      | some d => k.push d
      | none => k) #[]

/-! ## -Wreturn-type -/

/-- -Wreturn-type: does the non-void function `f` fall off its end?  `main` is exempt
    (C23: returning from `main` is returning 0); a `noreturn` function is exempt. -/
def lintReturnDiags (noreturns : List String) (opts : LangOpts) (f : TFunction) :
    Array Diag :=
  if f.name == "main" || f.noreturn then #[]
  else if lintFallsThrough noreturns f.body then
    match f.ty.ty with
    | .func ret _ _ _ => if ret.ty == .void then #[] else
        match opts.warn.diag? "return-type" f.loc
            "control reaches end of non-void function" with
      | some d => #[d]
      | none => #[]
    | _ => #[]
  else #[]

