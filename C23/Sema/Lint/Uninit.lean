/- # -Wuninitialized / -Wmaybe-uninitialized

Flow-based check for reads of automatic scalars that were never assigned.

GCC wording / classification (gcc 13):

* a use on every path of a variable that is *never* assigned anywhere:
  `'x' is used uninitialized [-Wuninitialized]`
* a use on some paths of a variable that is assigned somewhere:
  `'x' may be used uninitialized [-Wmaybe-uninitialized]`

The analysis is a conservative "definitely initialized" must-analysis over the
typed AST: at every control join a variable counts as initialized only when it
is initialized on *all* incoming paths.  Loops are modelled by their first
iteration (the body is walked once with the state at the loop condition), which
is exactly the conservative choice for `while (c)` and `for (...)` bodies that
may not run at all; `do { } while (c)` bodies always run once.  `goto` is
handled with a small fixpoint: forward gotos contribute their state to the
target label immediately, backward gotos converge over a few re-walks.

Anything the analysis cannot see through disables reporting for the variable
involved (false negatives are preferred over false positives):

* address taken (`&x`, directly or as an asm operand),
* `volatile` / `_Atomic` qualified,
* non-scalars (arrays, structs, unions - partial assignment is invisible),
* VLAs (runtime-sized),
* function parameters (initialized by the caller).

Each variable is reported at most once (the first offending read).
-/

import C23.Core.TAST
import C23.Core.LangOpts

namespace C23.Sema

open C23.TAST

/-! ## Dataflow state

`init[i]`   : `local i` is definitely initialized on *every* path to this point.
`warned[i]` : `local i` has already been reported (report once per variable).
`live`      : `false` marks unreachable code (after `return`/`goto`/`break`);
              dead code emits no warnings and its state does not flow on.
`brk`       : accumulated `break` snapshots of the innermost breakable, so the
              construct's exit can join them with its own exit path.
`gotos`     : per-label meet of the states of the `goto`s seen so far (used at
              the matching labels; see `uRunFn` for the fixpoint).
-/

abbrev GotoMap := Array (String × Array Bool × Array Bool)

structure UCtx where
  /-- Warning options of the enclosing `lintTU` run. -/
  opts : LangOpts
  /-- The function's locals, indexed by local id. -/
  locals : Array LocalVar
  /-- `tracked[i]`: `local i` is a reportable automatic scalar. -/
  tracked : Array Bool

structure BrkSt where
  init : Array Bool
  assigned : Array Bool
  consts : Array (Option Int) := #[]
  warned : Array Bool
  diags : Array Diag
  deriving Inhabited

structure UninitSt where
  init : Array Bool
  assigned : Array Bool
  consts : Array (Option Int) := #[]
  warned : Array Bool
  diags : Array Diag := #[]
  live : Bool := true
  brk : Option BrkSt := none
  gotos : GotoMap := #[]
  deriving Inhabited

/-! ## Array helpers -/

def uAndArr (a b : Array Bool) : Array Bool := (a.zip b).map (fun p => p.1 && p.2)

def uOrArr (a b : Array Bool) : Array Bool := (a.zip b).map (fun p => p.1 || p.2)

/-- The initializer's item list (`TInit` is a single-constructor inductive). -/
def uInitItems (ini : TInit) : List InitItem := match ini with | .mk _ items => items

/-- Drop duplicate diagnostics (threaded prefixes reappear at joins). -/
def uDedupDiags (ds : Array Diag) : Array Diag :=
  ds.foldl (fun acc d => if acc.contains d then acc else acc.push d) #[]

/-! ## Goto map -/

def uGotoFind (g : GotoMap) (l : String) : Option (Array Bool × Array Bool) :=
  match g.findIdx? (fun e => e.1 == l) with
  | some i =>
    some ((g[i]!).2.1, (g[i]!).2.2)
  | none => none

/-- Record one more `goto` to `l`: meet of the goto-path states. -/
def uGotoMeet (g : GotoMap) (l : String) (ini ev : Array Bool) : GotoMap :=
  match g.findIdx? (fun e => e.1 == l) with
  | none => g.push (l, ini, ev)
  | some i =>
    let e := g[i]!
    g.set! i (e.1, uAndArr e.2.1 ini, uOrArr e.2.2 ev)

/-- Join two maps (one per incoming control path). -/
def gotoJoin (a b : GotoMap) : GotoMap :=
  b.foldl (fun acc e => uGotoMeet acc e.1 e.2.1 e.2.2) a

def uGotoEq (a b : GotoMap) : Bool :=
  a.size == b.size &&
    (a.zip b).all (fun p => p.1.1 == p.2.1 && p.1.2.1 == p.2.2.1 && p.1.2.2 == p.2.2.2)

/-! ## State joins -/

/-- Agree-join of constant-value arrays: keep a value only when both paths
    know the same one. -/
def uAgreeArr (a b : Array (Option Int)) : Array (Option Int) :=
  (a.zip b).map (fun p => if p.1 == p.2 then p.1 else none)

def uJoinBrk (a b : Option BrkSt) : Option BrkSt :=
  match a, b with
  | some x, some y =>
    some { init := uAndArr x.init y.init
           assigned := uOrArr x.assigned y.assigned
           consts := uAgreeArr x.consts y.consts
           warned := uOrArr x.warned y.warned
           diags := uDedupDiags (x.diags ++ y.diags) }
  | some x, none => some x
  | none, some x => some x
  | none, none => none

def uGetConst (consts : Array (Option Int)) (id : Nat) : Option Int :=
  if id < consts.size then consts[id]! else none

def uSetConst (consts : Array (Option Int)) (id : Nat) (v : Option Int) :
    Array (Option Int) :=
  if id < consts.size then consts.set! id v else consts

/-- A `break` snapshot, back as a live state for the construct's exit join. -/
def uBrkToSt (b : BrkSt) : UninitSt :=
  { init := b.init, assigned := b.assigned, consts := b.consts,
    warned := b.warned, diags := b.diags }

def uDeadSt (st : UninitSt) : UninitSt := { st with live := false }

/-- Join two incoming control paths.  Only live paths contribute `init` /
`assigned` (a dead path's state must not leak into the classification);
`warned` and the diagnostics are unioned from both. -/
def uJoinSt (a b : UninitSt) : UninitSt :=
  let ini := if a.live && b.live then uAndArr a.init b.init
             else if a.live then a.init else if b.live then b.init else a.init
  let asg := if a.live && b.live then uOrArr a.assigned b.assigned
             else if a.live then a.assigned else if b.live then b.assigned else a.assigned
  let cst := if a.live && b.live then uAgreeArr a.consts b.consts
             else if a.live then a.consts else if b.live then b.consts else #[]
  { init := ini
    assigned := asg
    consts := cst
    warned := uOrArr a.warned b.warned
    diags := uDedupDiags (a.diags ++ b.diags)
    live := a.live || b.live
    brk := uJoinBrk a.brk b.brk
    gotos := gotoJoin a.gotos b.gotos }

/-! ## Pre-pass: mark locals whose address is taken / that asm touches

`uPreS`/`uPreE` walk every expression of the function once and set the flag of
every local that appears as the direct operand of `&` (or anywhere inside an
`asm` operand).  Those locals are never reported. -/

inductive PreMode where
  | plain
  | asmUse
  deriving DecidableEq

mutual
partial def uPreS (s : TStmt) (acc : Array Bool) : Array Bool :=
  match s with
  | .expr e => uPreE .plain e acc
  | .declLocal _ ini => match ini with | some i => uPreInit i acc | none => acc
  | .compound b => b.foldl (fun acc s2 => uPreS s2 acc) acc
  | .if_ c t e =>
    let a1 := uPreE .plain c acc
    let a2 := uPreS t a1
    match e with | some s2 => uPreS s2 a2 | none => a2
  | .while_ c b => uPreS b (uPreE .plain c acc)
  | .doWhile b c => uPreE .plain c (uPreS b acc)
  | .for_ i c stp b =>
    let a1 := match i with | some s => uPreS s acc | none => acc
    let a2 := match c with | some e => uPreE .plain e a1 | none => a1
    let a3 := match stp with | some e => uPreE .plain e a2 | none => a2
    uPreS b a3
  | .switch_ e b _ _ => uPreS b (uPreE .plain e acc)
  | .case_ _ b | .caseRange _ _ b => uPreS b acc
  | .default_ b => uPreS b acc
  | .return_ e => match e with | some x => uPreE .plain x acc | none => acc
  | .label _ b => uPreS b acc
  | .asm a =>
    let a1 := a.outputs.foldl (fun acc o => uPreE .asmUse o.e acc) acc
    a.inputs.foldl (fun acc o => uPreE .asmUse o.e acc) a1
  | _ => acc

partial def uPreInit (ini : TInit) (acc : Array Bool) : Array Bool :=
  (uInitItems ini).foldl (fun acc it => uPreItem it acc) acc

partial def uPreItem (it : InitItem) (acc : Array Bool) : Array Bool :=
  match it with
  | .store _ e _ => uPreE .plain e acc
  | _ => acc

partial def uPreE (m : PreMode) (e : TExpr) (acc : Array Bool) : Array Bool :=
  match e.kind with
  | .var sym =>
    match sym with
    | .local id => match m with | .asmUse => acc.set! id true | .plain => acc
    | .global _ => acc
  | .addrOf a =>
    -- Only a *direct* `&var` takes the variable's address; `&arr[i]` or
    -- `&*p` do not make `i` / `p` address-taken.
    match a.kind with
    | .var (.local id) => acc.set! id true
    | _ => uPreE .plain a acc
  | .unary _ a => uPreE m a acc
  | .deref a => uPreE m a acc
  | .cast _ a => uPreE m a acc
  | .member a _ _ => uPreE m a acc
    | .binary _ a b => uPreE m b (uPreE m a acc)
  | .cmp _ a b => uPreE m b (uPreE m a acc)
  | .assign l r => uPreE m r (uPreE m l acc)
  | .compoundAssign _ l r _ _ => uPreE m r (uPreE m l acc)
  | .incDec _ _ a _ => uPreE m a acc
  | .cond c t e => uPreE m e (uPreE m t (uPreE m c acc))
  | .logAnd a b => uPreE m b (uPreE m a acc)
  | .logOr a b => uPreE m b (uPreE m a acc)
  | .comma a b => uPreE m b (uPreE m a acc)
  | .call f args => args.foldl (fun acc x => uPreE m x acc) (uPreE m f acc)
  | .builtin _ args => args.foldl (fun acc x => uPreE m x acc) acc
  | .compoundLit _ ini => uPreInit ini acc
  | .stmtExpr body res =>
    let a1 := body.foldl (fun acc s => uPreS s acc) acc
    match res with | some r => uPreE m r a1 | none => a1
  | .vlaSizeof a => uPreE m a acc
  | .vaArg a => uPreE m a acc
  | .ptrAdd a b _ _ v =>
    let a1 := uPreE m b (uPreE m a acc)
    match v with | some x => uPreE m x a1 | none => a1
  | .ptrDiff a b _ v =>
    let a1 := uPreE m b (uPreE m a acc)
    match v with | some x => uPreE m x a1 | none => a1
  | _ => acc

end

/-! ## Main walk -/

/-- Truth of a compile-time constant condition (`none` = not constant). Casts
    are unwrapped (`(int)1`). -/
def uConstCond (c : TExpr) : Option Bool :=
  match c with
  | .mk (.intConst v) _ _ => some (v != 0)
  | .mk (.cast _ a) _ _ => uConstCond a
  | _ => none

/-- `uConstCond` for a `for` condition: a missing condition is always true. -/
def uConstOpt (c : Option TExpr) : Option Bool :=
  match c with
  | none => some true
  | some e => uConstCond e

/-- Integer value of an expression when every leaf is known: integer literals,
    locals with a known constant value, value conversions, and a wraparound-free
    subset of arithmetic — non-negative operands, results kept below 2^31,
    subtraction only when it cannot go negative — so that folded `sizeof`-based
    bounds like `((int)(16 * sizeof(void *) * sizeof(double)))` are known too. -/
def uConstVal (consts : Array (Option Int)) : TExpr → Option Int
  | .mk (.intConst v) _ _ => some v
  | .mk (.cast _ a) _ _ => uConstVal consts a
  | .mk (.var (.local id)) _ _ => uGetConst consts id
  | .mk (.binary op a b) _ _ =>
      match uConstVal consts a, uConstVal consts b with
      | some x, some y =>
          if x >= 0 && y >= 0 then
            match op with
            | .mul => let r := x * y; if r < 2147483648 then some r else none
            | .add => let r := x + y; if r < 2147483648 then some r else none
            | .sub => if x >= y then some (x - y) else none
            | _ => none
          else none
      | _, _ => none
  | _ => none

/-- Truth of a comparison of two known values.  Ordered comparisons are folded
    only for non-negative values (an unsigned operand could wrap); equality is
    always exact. -/
def uCmpFold (op : CmpOp) (x y : Int) : Option Bool :=
  if x >= 0 && y >= 0 then
    some (match op with
      | .lt => x < y | .gt => x > y | .le => x <= y | .ge => x >= y
      | .eq => x == y | .ne => x != y)
  else if op == .eq then some (x == y)
  else if op == .ne then some (x != y)
  else none

/-- Truth of a compile-time constant condition, with locals of known constant
    value taken into account (`while (i < LUAL_BUFFERSIZE && (c = getc()) ..)`
    with `int i = 0;`: the first conjunct folds, so the assignment guarded by
    the rest is definite on every path). -/
def uCondVal (consts : Array (Option Int)) : TExpr → Option Bool
  | .mk (.intConst v) _ _ => some (v != 0)
  | .mk (.cast _ a) _ _ => uCondVal consts a
  | .mk (.cmp op a b) _ _ =>
      match uConstVal consts a, uConstVal consts b with
      | some x, some y => uCmpFold op x y
      | _, _ => none
  | .mk (.unary .logNot a) _ _ => (uCondVal consts a).map (fun v => !v)
  | .mk (.logAnd a b) _ _ =>
      match uCondVal consts a with
      | some false => some false
      | some true => uCondVal consts b
      | none => none
  | .mk (.logOr a b) _ _ =>
      match uCondVal consts a with
      | some true => some true
      | some false => uCondVal consts b
      | none => none
  | _ => none

/-- `uCondVal` for a `for` condition: a missing condition is always true. -/
def uCondOptVal (consts : Array (Option Int)) (c : Option TExpr) : Option Bool :=
  match c with
  | none => some true
  | some e => uCondVal consts e

/-- Report a read of `local id` (once per variable). -/
def uCheckRead (ctx : UCtx) (e : TExpr) (id : Nat) (st : UninitSt) : UninitSt :=
  if !st.live || !(ctx.tracked[id]!) || st.init[id]! || st.warned[id]! then st
  else
    let name := ctx.locals[id]!.name
    let flag := if st.assigned[id]! then "maybe-uninitialized" else "uninitialized"
    let msg := if st.assigned[id]! then
      s!"'{name}' may be used uninitialized" else s!"'{name}' is used uninitialized"
    match ctx.opts.warn.diag? flag e.loc msg with
    | none => st
    | some d => { st with diags := st.diags.push d, warned := st.warned.set! id true }

mutual

/-- Walk a condition expression, returning the state after it on *all* paths
    together with the state on the path where it holds true.  Assignments
    guarded by the condition itself (`if ((p = get()) && ok)`,
    `while ((c = next()) != EOF)`) are definite on the true path even though
    they are lost by the all-paths join. -/
partial def uWalkCond (ctx : UCtx) (e : TExpr) : UninitSt → UninitSt × UninitSt :=
  fun st =>
  match e.kind with
  -- Controlling expressions are wrapped in a to-bool conversion (`checkCond`);
  -- strip value conversions so the guard structure underneath is visible.
  | .cast _ a => uWalkCond ctx a st
  | .logAnd a b =>
      match uCondVal st.consts a with
      | some true => uWalkCond ctx b st
      | some false => (st, { st with live := false })
      | none =>
        let (aAfter, aTrue) := uWalkCond ctx a st
        let (bAfter, bTrue) := uWalkCond ctx b aTrue
        (uJoinSt aAfter bAfter, bTrue)
  | .logOr a b =>
      match uCondVal st.consts a with
      | some true => (st, st)
      | some false => uWalkCond ctx b st
      | none =>
        let (aAfter, aTrue) := uWalkCond ctx a st
        let (bAfter, bTrue) := uWalkCond ctx b aAfter
        (uJoinSt aAfter bAfter, uJoinSt aTrue bTrue)
  | .unary .logNot a =>
      -- `!a`: the true path of the negation is the false path of `a`
      let (aAfter, aTrue) := uWalkCond ctx a st
      (uJoinSt aAfter aTrue, aAfter)
  | .cond c t e =>
      -- A conditional used as a guard holds only through an arm whose value is
      -- true, so assignments in such arms are definite on the true path
      -- (`x ? (n = v, 1) : 0`, as produced by `tonumberns`-style macros).
      let dAfter := uWalkE ctx t (uWalkCond ctx c st).2
      let (eAfter, eTrue) := uWalkCond ctx e (uWalkCond ctx c st).1
      let after := uJoinSt dAfter eAfter
      let tCan := match uConstCond t with | some false => false | _ => true
      let eCan := match uConstCond e with | some false => false | _ => true
      let trueSt :=
        match tCan, eCan with
        | true, true => uJoinSt dAfter eTrue
        | true, false => dAfter
        | false, true => eTrue
        | false, false => after
      (after, trueSt)
  | _ =>
      let st1 := uWalkE ctx e st
      (st1, st1)

/-- Walk a statement, updating the dataflow state. -/
partial def uWalkS (ctx : UCtx) (s : TStmt) (st : UninitSt) : UninitSt :=
  match s with
  | .expr e => uWalkE ctx e st
  | .null => st
  | .declLocal id ini =>
    let st1 := match ini with | some i => uWalkInit ctx i st | none => st
    let st2 := match ctx.locals[id]!.vlaSize with
      | some sz => uWalkE ctx sz st1
      | none => st1
    -- Only a declaration *with* an initializer makes the object definitely
    -- initialized; a bare `int x;` leaves it unassigned (that is the whole
    -- point of this pass).
    let st3 := match ini with
      | some _ => { st2 with init := st2.init.set! id true, assigned := st2.assigned.set! id true }
      | none => st2
    -- constant propagation: a single constant initializer gives the local a
    -- known value (`int i = 0;`)
    let cv := match ini with
      | some i => match uInitItems i with
        | [.store _ e _] => uConstVal st3.consts e
        | _ => none
      | none => none
    { st3 with consts := uSetConst st3.consts id cv }
  | .compound b => b.foldl (fun acc s2 => uWalkS ctx s2 acc) st
  | .if_ c t e =>
    let (cAfter, cTrue) := uWalkCond ctx c st
    match uCondVal st.consts c with
    | some true =>
      -- the else branch (if any) is unreachable: walk it dead so it warns nothing
      let _ := match e with | some s2 => uWalkS ctx s2 { cAfter with live := false } | none => cAfter
      uWalkS ctx t cTrue
    | some false =>
      let _ := uWalkS ctx t { cAfter with live := false }
      match e with | some s2 => uWalkS ctx s2 cAfter | none => cAfter
    | none =>
      let a := uWalkS ctx t cTrue
      let b := match e with | some s2 => uWalkS ctx s2 cAfter | none => cAfter
      uJoinSt a b
  | .while_ c b =>
    let (cAfter, cTrue) := uWalkCond ctx c st
    match uCondVal st.consts c with
    | some false => { cAfter with brk := st.brk }  -- body never runs
    | some true =>
      -- body always runs; the loop is left only through a `break`
      let sb := uWalkS ctx b { cTrue with brk := none }
      match sb.brk with
      | none => { sb with live := false, brk := st.brk }  -- infinite loop
      | some bk => { uBrkToSt bk with gotos := sb.gotos, brk := st.brk }
    | none =>
      let sb := uWalkS ctx b { cTrue with brk := none }
      -- exit paths: the condition false on the first iteration (`cAfter`), the
      -- condition false after any number of iterations (the after-body state),
      -- and the `break`s.
      let e1 := uJoinSt cAfter sb
      let exit := match sb.brk with
        | none => e1
        | some bk => uJoinSt e1 { uBrkToSt bk with gotos := sb.gotos }
      { exit with brk := st.brk }
  | .doWhile b c =>
    let sb := uWalkS ctx b { st with brk := none }
    let st1 := uWalkE ctx c sb
    let exit := match sb.brk with
      | none => st1
      | some bk => uJoinSt st1 { uBrkToSt bk with gotos := sb.gotos }
    { exit with brk := st.brk }
  | .for_ i c stp b =>
    let st1 := match i with | some s => uWalkS ctx s st | none => st
    let (cAfter, cTrue) := match c with
      | some e => uWalkCond ctx e st1
      | none => (st1, st1)
    match uCondOptVal st1.consts c with
    | some false => { cAfter with brk := st.brk }  -- body never runs
    | some true =>
      -- body always runs at least once; the loop is left only through a `break`
      let sb := uWalkS ctx b { cTrue with brk := none }
      let sb2 := match stp with | some e => uWalkE ctx e sb | none => sb
      match sb.brk with
      | none => { sb2 with live := false, brk := st.brk }  -- infinite loop
      | some g => { uBrkToSt g with gotos := sb2.gotos, brk := st.brk }
    | none =>
      let sb := uWalkS ctx b { cTrue with brk := none }
      let sb2 := match stp with | some e => uWalkE ctx e sb | none => sb
      let e1 := uJoinSt cAfter sb2
      let exit := match sb.brk with
        | none => e1
        | some bk => uJoinSt e1 { uBrkToSt bk with gotos := sb2.gotos }
      { exit with brk := st.brk }
  | .switch_ e b _ hasDef =>
    let st1 := uWalkE ctx e st
    let sb := uWalkSwitch ctx b { st1 with brk := none }
    let sb2 := match sb.brk with
      | none => sb
      | some bk => uJoinSt sb (uBrkToSt bk)
    let sb3 :=
      if hasDef then sb2
      else { sb2 with init := uAndArr st1.init sb2.init, live := true }
    { sb3 with brk := st.brk }
  | .case_ _ b | .caseRange _ _ b => uWalkCase ctx b st st
  | .default_ b => uWalkCase ctx b st st
  | .break_ =>
    -- Record the state at the `break` (the enclosing loop/switch joins these at
    -- its exit) and stop the flow.  A `break` with no enclosing construct is
    -- rejected by Sema; recording it is harmless.
    let bk : BrkSt :=
      { init := st.init, assigned := st.assigned, consts := st.consts,
        warned := st.warned, diags := st.diags }
    { st with brk := uJoinBrk st.brk (some bk), live := false }
  | .continue_ => uDeadSt st
  | .return_ e =>
    let st1 := match e with | some x => uWalkE ctx x st | none => st
    uDeadSt st1
  | .goto_ l =>
    if st.live then
      { st with gotos := uGotoMeet st.gotos l st.init st.assigned, live := false }
    else st
  | .label l b =>
    let st1 :=
      match uGotoFind st.gotos l with
      | some (gi, ge) =>
        { st with
            init := if st.live then uAndArr st.init gi else gi
            assigned := if st.live then uOrArr st.assigned ge else ge
            consts := #[]  -- a goto entry point: all constant values unknown
            live := true }
      | none => st
    uWalkS ctx b st1
  | .asm _ => st
  | .marker _ => st

/-- One `case`/`default` arm of a switch body: a `case`/`default` label is an
entry point (its state is joined with the switch entry, since control can jump
to it directly); the statements after it flow sequentially. -/
partial def uWalkCase (ctx : UCtx) (s : TStmt) (entry st : UninitSt) : UninitSt :=
  match s with
  | .case_ _ b | .caseRange _ _ b => uWalkCase ctx b entry (uJoinSt st entry)
  | .default_ b => uWalkCase ctx b entry (uJoinSt st entry)
  | .compound items => items.foldl (fun acc it => uWalkCase ctx it entry acc) st
  | other => uWalkS ctx other st

/-- Walk a switch body: a compound of `case_` arms in fall-through order. -/
partial def uWalkSwitch (ctx : UCtx) (b : TStmt) (entry : UninitSt) : UninitSt :=
  match b with
  | .compound items => items.foldl (fun acc it => uWalkCase ctx it entry acc) entry
  | other => uWalkCase ctx other entry entry

partial def uWalkInit (ctx : UCtx) (ini : TInit) (st : UninitSt) : UninitSt :=
  (uInitItems ini).foldl (fun st it => uWalkItem ctx it st) st

partial def uWalkItem (ctx : UCtx) (it : InitItem) (st : UninitSt) : UninitSt :=
  match it with
  | .store _ e _ => uWalkE ctx e st
  | _ => st

partial def uWalkAssignBase (ctx : UCtx) (e : TExpr) (val : Option Int) (st : UninitSt) : UninitSt :=
  match e.kind with
  | .var (.local id) =>
    { st with
        init := st.init.set! id true
        assigned := st.assigned.set! id true
        consts := uSetConst st.consts id val }
  | .var (.global _) => st
  | .deref a => uWalkE ctx a st
  | .member a _ _ => uWalkAssignBase ctx a val st
    | _ => uWalkE ctx e st

partial def uWalkE (ctx : UCtx) (e : TExpr) (st : UninitSt) : UninitSt :=
  match e.kind with
  | .intConst _ => st
  | .floatConst _ => st
  | .decConst _ _ => st
  | .strLit _ => st
  | .var sym =>
    match sym with
    | .local id => uCheckRead ctx e id st
    | .global _ => st
  | .unary _ a => uWalkE ctx a st
  | .deref a => uWalkE ctx a st
  | .addrOf a =>
    let st1 := uWalkE ctx a st
    -- taking an address invalidates the constant-value tracking
    match a.kind with
    | .var (.local id) => { st1 with consts := uSetConst st1.consts id none }
    | _ => st1
  | .cast _ a => uWalkE ctx a st
  | .member a _ _ => uWalkE ctx a st
    | .comma a b => uWalkE ctx b (uWalkE ctx a st)
  | .binary _ a b => uWalkE ctx b (uWalkE ctx a st)
  | .cmp _ a b => uWalkE ctx b (uWalkE ctx a st)
  | .ptrAdd a b _ _ v =>
    let st1 := uWalkE ctx b (uWalkE ctx a st)
    match v with | some x => uWalkE ctx x st1 | none => st1
  | .ptrDiff a b _ v =>
    let st1 := uWalkE ctx b (uWalkE ctx a st)
    match v with | some x => uWalkE ctx x st1 | none => st1
  | .logAnd a b =>
    let (aAfter, aTrue) := uWalkCond ctx a st
    let (bAfter, _) := uWalkCond ctx b aTrue
    uJoinSt aAfter bAfter
  | .logOr a b =>
    let (aAfter, aTrue) := uWalkCond ctx a st
    let (bAfter, _) := uWalkCond ctx b aAfter
    uJoinSt aAfter bAfter
  | .cond c t e =>
    let (cAfter, cTrue) := uWalkCond ctx c st
    match uCondVal st.consts c with
    | some true => uWalkE ctx t cTrue
    | some false => uWalkE ctx e cAfter
    | none => uJoinSt (uWalkE ctx t cTrue) (uWalkE ctx e cAfter)
  | .assign lhs rhs =>
    let st1 := uWalkE ctx rhs st
    uWalkAssignBase ctx lhs (uConstVal st.consts rhs) st1
  | .compoundAssign _ lhs rhs _ _ =>
    let st1 := uWalkE ctx rhs st
    uWalkAssignBase ctx lhs none st1
  | .incDec _ _ a _ => uWalkAssignBase ctx a none st
  | .compoundLit _ ini => uWalkInit ctx ini st
  | .stmtExpr body res =>
    let st1 := body.foldl (fun acc s => uWalkS ctx s acc) st
    match res with | some r => uWalkE ctx r st1 | none => st1
  | .call f args => args.foldl (fun acc x => uWalkE ctx x acc) (uWalkE ctx f st)
  | .builtin _ args => args.foldl (fun acc x => uWalkE ctx x acc) st
  | .vlaSizeof a => uWalkE ctx a st
  | .vaArg a => uWalkE ctx a st

end

/-! ## Driver -/

partial def uCountLabels (s : TStmt) : Nat :=
  1 + match s with
  | .compound b => b.foldl (fun acc it => acc + uCountLabels it) 0
  | .declLocal _ ini => match ini with | some i => countInitL i | none => 0
  | .if_ _ t e => uCountLabels t + (match e with | some x => uCountLabels x | none => 0)
  | _ => 0
where
  countInitL (ini : TInit) : Nat := (uInitItems ini).foldl (fun acc it => acc + countItemL it) 0
  countItemL (it : InitItem) : Nat :=
    match it with | .store _ e _ => countExprL e | _ => 0
  countExprL (e : TExpr) : Nat :=
    1 + match e.kind with
    | .stmtExpr body res =>
      body.foldl (fun acc s => acc + uCountLabels s) 0 +
        (match res with | some r => countExprL r | none => 0)
    | _ => 0

/-- One walk of the function body with goto map seed `g`. -/
partial def uRunFn (ctx : UCtx) (f : TFunction) (g : GotoMap) : GotoMap × UninitSt :=
  let n := ctx.locals.size
  let mk := Array.mkArray n false
  let st0 : UninitSt :=
    { init := mk, assigned := mk, warned := mk, consts := Array.mkArray n none, gotos := g }
  let st1 := uWalkS ctx f.body st0
  (st1.gotos, st1)

/-- Walk until the goto map is stable (backward gotos converge). -/
partial def uRunFix (ctx : UCtx) (f : TFunction) (fuel : Nat) (g : GotoMap) : UninitSt :=
  let (g', st) := uRunFn ctx f g
  if fuel == 0 || uGotoEq g' g then st else uRunFix ctx f (fuel - 1) g'

def uLintFunc (opts : LangOpts) (f : TFunction) : Array Diag :=
  let n := f.locals.size
  let pre := uPreS f.body (Array.mkArray n false)
  let tracked := (pre.zip f.locals).map (fun p =>
    let v := p.2
    !v.isParam && v.ty.ty.isScalar && !v.ty.quals.volatile && !v.ty.quals.atomic &&
      v.vlaSize.isNone && !p.1)
  let ctx : UCtx := { opts := opts, locals := f.locals, tracked := tracked }
  (uRunFix ctx f (Nat.min (2 * uCountLabels f.body + 4) 40) #[]).diags

/-- Entry point called from `lintTU` (task PH2-WARN-LINT). -/
def lintUninit (opts : LangOpts) (tu : TUnit) : Array Diag :=
  tu.funcs.foldl (fun acc f => acc ++ uLintFunc opts f) #[]

end C23.Sema
