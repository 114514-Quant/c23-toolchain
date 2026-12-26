/-
  C23.Sema.Lint — warnings computed on the typed TU (phase 2, ELEC-500; docs/PHASE2.md §Diagnostics).
  Runs after a successful analysis (no errors). Each warning goes through `opts.warn.diag? flag` so
  `-W…`/`-w`/`-Werror` apply. Implemented here (all on `TAST`):
  * -Wunused-variable / -Wunused-but-set-variable / -Wunused-parameter / -Wunused-but-set-parameter
  * -Wunused-function (static, unreferenced) / -Wunused-label / -Wunused-value
  * -Wreturn-type, -Wimplicit-fallthrough (uses `TStmt.marker .fallthrough`)
* -Wsign-compare, -Wdiv-by-zero, -Wshift-count-overflow / -Wshift-count-negative (constant operands)
  * -Woverflow (signed constant arithmetic), -Wreturn-local-addr (address of an automatic
    local returned, directly or through a simple local pointer)
  * -Wuninitialized / -Wmaybe-uninitialized live in `Sema.Lint.Uninit` (task PH2-WARN-UNINIT);
    `lintTU` merges its output in source order
  Diagnostics are returned in source order.

  OWNER: task PH2-WARN-LINT.
-/
import C23.Core.TAST
import C23.Core.LangOpts
import C23.Sema.Types
import C23.Sema.Stmt
import C23.Sema.LintFlow
import C23.Sema.Lint.Uninit

namespace C23.Sema
open C23.TAST

/- Message texts follow GCC (ASCII quotes). -/

/-- A printable C name of an integer kind (for -Wsign-compare messages). -/
def lintKindName : IntKind → String
  | .bool => "_Bool"
  | .char => "char"
  | .schar => "signed char"
  | .uchar => "unsigned char"
  | .short => "short"
  | .ushort => "unsigned short"
  | .int => "int"
  | .uint => "unsigned int"
  | .long => "long"
  | .ulong => "unsigned long"
  | .llong => "long long"
  | .ullong => "unsigned long long"
  | .bitInt _ w => s!"_BitInt({w})"

/-- Usage counts of one local variable. -/
structure Usage where
  reads : Nat := 0
  writes : Nat := 0
  deriving Inhabited

/-- Per-local usage table plus address-taken flags and referenced global names. -/
structure USt where
  tab : Array Usage := #[]
  addrTaken : Array Bool := #[]
  globals : List String := []

/-- Record one read of local `id`. -/
def USt.read (s : USt) (id : Nat) : USt :=
  if id < s.tab.size then
    { s with tab := s.tab.modify id (fun u => { u with reads := u.reads + 1 }) }
  else s

/-- Record one write of local `id`. -/
def USt.write (s : USt) (id : Nat) : USt :=
  if id < s.tab.size then
    { s with tab := s.tab.modify id (fun u => { u with writes := u.writes + 1 }) }
  else s

/-- Record a reference to global `name`. -/
def USt.refGlobal (s : USt) (name : String) : USt :=
  if s.globals.contains name then s else { s with globals := name :: s.globals }

/-- Record the use of one variable reference: locals count as reads, globals as
    function/object references. -/
def lintUseVar (s : USt) (r : SymRef) : USt :=
  match r with
  | .local id => s.read id
  | .global name => s.refGlobal name

mutual
/-- Usage walk over one expression. `used` is false at statement roots, where the
    value of the expression is discarded. -/
partial def lintUsageExpr (used : Bool) (s : USt) : TExpr → USt :=
  fun e =>
  match e.kind with
  | .var r => lintUseVar s r
  | .intConst _ | .floatConst _ | .strLit _ => s
  | .unary _ a => lintUsageExpr used s a
  | .binary _ a b => lintUsageExpr used (lintUsageExpr used s a) b
  | .cmp _ a b => lintUsageExpr used (lintUsageExpr used s a) b
  | .logAnd a b | .logOr a b => lintUsageExpr used (lintUsageExpr used s a) b
  | .comma a b => lintUsageExpr used (lintUsageExpr false s a) b
  | .assign lhs rhs =>
      -- The stored value is always consumed, so every read inside the RHS
      -- counts (`p->ridx = reglevel++` reads `reglevel` even though the
      -- assignment itself is a statement root).
      let s := lintUsageExpr true s rhs
      match lhs.kind with
      | .var r =>
          match r with
          | .local id =>
              -- An assignment whose value is consumed (condition, argument, ...)
              -- counts as a use of the assigned variable.
              let s := s.write id
              if used then s.read id else s
          | .global name => s.refGlobal name
      | _ => lintUsageExpr true s lhs
  | .compoundAssign _ lhs rhs _ _ =>
      let s := lintUsageExpr true s rhs
      match lhs.kind with
      | .var (.local id) =>
          let s := s.write id
          if used then s.read id else s
      | _ => lintUsageExpr true s lhs
  | .incDec _ _ a _ =>
      match a.kind with
      | .var (.local id) =>
          let s := s.write id
          if used then s.read id else s
      | _ => lintUsageExpr true s a
  | .cast k a =>
      if k == .toVoid then lintUsageExpr true s a else lintUsageExpr used s a
  | .cond c t e2 =>
      let s := lintUsageExpr used s c
      let s := lintUsageExpr used s t
      lintUsageExpr used s e2
  | .call f args =>
      let s := lintUsageExpr true s f
      args.foldl (fun acc a => lintUsageExpr used acc a) s
  | .builtin _ args => args.foldl (fun acc a => lintUsageExpr used acc a) s
  | .vaArg ap => lintUsageExpr true s ap
  | .addrOf a =>
      match a.kind with
      | .var (.local id) =>
          let s := if id < s.addrTaken.size
            then { s with addrTaken := s.addrTaken.modify id (fun _b => true) } else s
          s
      | _ => lintUsageExpr true s a
  | .deref a => lintUsageExpr true s a
  | .member a _ _ => lintUsageExpr true s a
  | .ptrAdd p i _ _ vla =>
      let s := lintUsageExpr true s p
      let s := lintUsageExpr used s i
      match vla with | some v => lintUsageExpr used s v | none => s
  | .ptrDiff a b _ vla =>
      let s := lintUsageExpr true (lintUsageExpr used s a) b
      match vla with | some v => lintUsageExpr used s v | none => s
  | .compoundLit obj init =>
      -- The unnamed object is set by its initializer (a write of the object) and
      -- read wherever the literal's value is consumed; the initializer stores are
      -- reads of the user expressions they store (PH3-WARN-TEMP).
      let s := match init with
        | .mk _ items => items.foldl (fun acc it =>
            match it with
            | .store _ e _ => lintUsageExpr true acc e
            | _ => acc) s
      match obj with
      | .local id =>
          let s := s.write id
          if used then s.read id else s
      | _ => s
  | .stmtExpr body res =>
      -- GNU statement expression / lowered `__builtin_is*` quiet comparisons: the
      -- body's declarations and their initializer stores count (reads of the stored
      -- expressions), the result is used iff the statement expression is.
      let s := body.foldl (fun acc t => lintUsageStmt false acc t) s
      match res with | some r => lintUsageExpr used s r | none => s
  | _ => s

/-- Usage walk over one statement. `used` is false at statement roots. -/
partial def lintUsageStmt (used : Bool) (s : USt) : TStmt → USt :=
  fun st =>
  match st with
  | .expr e => lintUsageExpr used s e
  | .declLocal _ init =>
      match init with
      | some i =>
          match i with
          | .mk _ items =>
              items.foldl (fun acc it =>
                match it with
                | .store _ e _ => lintUsageExpr true acc e
                | _ => acc) s
      | none => s
  | .compound items => items.foldl (fun acc it => lintUsageStmt used acc it) s
  | .if_ c t (some e) =>
      let s := lintUsageExpr true s c
      let s := lintUsageStmt used s t
      lintUsageStmt used s e
  | .if_ c t none =>
      let s := lintUsageExpr true s c
      lintUsageStmt used s t
  | .while_ c body =>
      let s := lintUsageExpr true s c
      lintUsageStmt used s body
  | .doWhile body c =>
      let s := lintUsageStmt used s body
      lintUsageExpr true s c
  | .for_ init cond step body =>
      let s := match init with | some x => lintUsageStmt used s x | none => s
      let s := match cond with | some c => lintUsageExpr true s c | none => s
      let s := match step with | some x => lintUsageExpr false s x | none => s
      lintUsageStmt used s body
  | .switch_ e body _ _ =>
      let s := lintUsageExpr true s e
      lintUsageStmt used s body
  | .label _ b | .case_ _ b | .caseRange _ _ b | .default_ b => lintUsageStmt used s b
  | .return_ e =>
      match e with
      | some r => lintUsageExpr true s r
      | none => s
  | _ => s
end

/-- -Wunused-variable / -Wunused-but-set-variable / -Wunused-parameter /
    -Wunused-but-set-parameter diagnostics of one function. -/
def lintUnusedLocals (opts : LangOpts) (f : TFunction) (s : USt) : Array Diag :=
  (List.range f.locals.size).foldl (fun k i =>
    let v := f.locals[i]!
    let u := s.tab[i]!
    -- Compiler-generated objects (synthetic names starting with `.`: compound
    -- literal objects `.Lcl`, `_Atomic` temporaries `.Latomic`, …) are never
    -- reported as unused — the user cannot remove them (PH3-WARN-TEMP).
    if v.name.startsWith "." then k
    else if s.addrTaken[i]! || v.maybeUnused then k
    else if v.isParam then
      if f.name == "main" then k
      else if u.reads > 0 then k
      else if u.writes > 0 then
        match opts.warn.diag? "unused-but-set-parameter" v.loc
            s!"parameter '{v.name}' set but not used" with
        | some d => k.push d
        | none => k
      else
        match opts.warn.diag? "unused-parameter" v.loc s!"unused parameter '{v.name}'" with
        | some d => k.push d
        | none => k
    else if u.reads > 0 then k
    else if u.writes > 0 then
      match opts.warn.diag? "unused-but-set-variable" v.loc
          s!"variable '{v.name}' set but not used" with
      | some d => k.push d
      | none => k
    else
      match opts.warn.diag? "unused-variable" v.loc s!"unused variable '{v.name}'" with
      | some d => k.push d
      | none => k) #[]

/-- Run the usage walk over one function body. -/
def lintUsageFunc (f : TFunction) : USt :=
  let n := f.locals.size
  lintUsageStmt false
    { tab := mkArray n ({} : Usage),
      addrTaken := mkArray n false, globals := [] } f.body

/-- All global names referenced from function bodies, global initializers and aliases. -/
def lintGlobalRefs (tu : TUnit) : List String :=
  let fromFuncs := tu.funcs.foldl (fun acc f => (lintUsageFunc f).globals ++ acc) []
  let fromInits := tu.globals.foldl (fun acc g =>
    match g.init with
    | some items => items.foldl (fun a it =>
        match it with
        | .addr sym _ _ => if a.contains sym then a else sym :: a
        | _ => a) acc
    | none => acc) []
  let fromAliases := tu.aliases.map (fun a => a.2)
  fromFuncs ++ fromInits ++ fromAliases

/-- -Wunused-function: static functions that are never referenced. -/
def lintUnusedFunctions (opts : LangOpts) (tu : TUnit) (refs : List String) : Array Diag :=
  tu.funcs.foldl (fun k f =>
    if f.isStatic && !f.isUsed && !f.maybeUnused && !f.isInline &&
        !f.isConstructor && !f.isDestructor && f.name != "main" &&
        !refs.contains f.name then
      match opts.warn.diag? "unused-function" f.loc s!"'{f.name}' defined but not used" with
      | some d => k.push d
      | none => k
    else k) #[]

/-! ## -Wunused-value, -Wparentheses, -Wsign-compare, -Wdiv-by-zero, -Wshift-count-* -/

/-- Does evaluating `e` have any effect (store, call, volatile access)?  A
    void-typed expression always does: it can only arise from a cast to void,
    a void call, or a `?:`/comma whose arms are all void — gcc treats those as
    having an effect for -Wunused-value. -/
partial def lintHasEffect : TExpr → Bool :=
  fun e =>
  if e.ty.ty matches .void then true
  else
    match e.kind with
    | .assign _ _ | .compoundAssign _ _ _ _ _ | .incDec _ _ _ _ => true
    | .call _ _ | .builtin _ _ | .vaArg _ | .stmtExpr _ _ => true
    | .comma a b => lintHasEffect a || lintHasEffect b
    | .cast k a => if k == .toVoid then true else lintHasEffect a
    | .logAnd a _ | .logOr a _ => lintHasEffect a
    | _ => false

/-- Strip conversions that do not change an integer value. -/
partial def lintStripInt (e : TExpr) : TExpr :=
  match e.kind with
  | .cast k inner =>
      if k == .lvalueToRvalue || k == .intToInt || k == .noop then lintStripInt inner else e
  | _ => e

/-- The integer value of a constant expression, if any.  Beyond plain integer
    constants this folds unary `-` (so `1 << -1` sees the negative count) and
    the exact arithmetic of known constants (`+ - *` and non-negative `/ %`),
    which is what makes parenthesised / negated / mixed constant arithmetic
    reachable for the shift-count, overflow and sign-compare checks.  Shifts
    are not folded (C23 signed left shift wraps modulo 2^N, so the
    mathematical value would be wrong); division and remainder are folded
    only for a non-negative dividend and positive divisor, where C truncation
    agrees with the mathematical value and the zero-divisor check on the
    operands is unaffected. -/
partial def lintConstInt (e : TExpr) : Option Int :=
  match (lintStripInt e).kind with
  | .intConst v => some v
  | .unary .neg a => (lintConstInt a).map (fun v => -v)
  | .binary op a b =>
      match lintConstInt a, lintConstInt b with
      | some x, some y =>
          match op with
          | .add => some (x + y)
          | .sub => some (x - y)
          | .mul => some (x * y)
          | .div => if 0 <= x && 0 < y then some (x / y) else none
          | .mod => if 0 <= x && 0 < y then some (x % y) else none
          | _ => none
      | _, _ => none
  | _ => none

/-- The integer kind of an expression, without the integer promotion. -/
def lintIntKindRaw (tags : TagTable) (e : TExpr) : Option IntKind :=
  intKindOf? tags e.ty.ty

/-- The promoted integer kind of an expression, if it has one. -/
def lintIntKind (tags : TagTable) (e : TExpr) : Option IntKind :=
  match intKindOf? tags e.ty.ty with
  | some k => some (integerPromote k)
  | none => none

/-- Strip conversions that do not change a value at all (lvalue reads, no-ops). -/
partial def lintStripVal (e : TExpr) : TExpr :=
  match e.kind with
  | .cast k inner =>
      if k == .lvalueToRvalue || k == .noop then lintStripVal inner else e
  | _ => e

/-- The operand of a comparison as written in the source.  An implicit
    conversion node carries its operand's source location (`mkCast`), while an
    explicit cast carries the location of the written type-name, so a conversion
    whose location differs from its operand's is a source-level cast: the
    operand's written type is the cast target. -/
partial def writtenOp (e : TExpr) : TExpr :=
  let e0 := lintStripVal e
  match e0.kind with
  | .cast .intToInt inner =>
      if e0.loc == (lintStripVal inner).loc then writtenOp (lintStripVal inner) else e0
  | _ => e0

/-- State of the expression-diagnostic walk.  `addrLocals` holds the ids of pointer
    locals whose current value is the address of an automatic local object
    (for -Wreturn-local-addr through a simple local pointer). -/
structure ESt where
  opts : LangOpts
  tags : TagTable
  locals : Array LocalVar
  addrLocals : List Nat := []
  diags : Array Diag := #[]

/-- Push one diagnostic if its flag is enabled. -/
def lintPush (st : ESt) (flag : String) (loc : SrcLoc) (msg : String) : ESt :=
  match st.opts.warn.diag? flag loc msg with
  | some d => { st with diags := st.diags.push d }
  | none => st

/-- Is `e` known to be non-negative?  Non-negative constants and values of
    unsigned types narrower than int (their integer promotion is non-negative). -/
def lintKnownNonNeg (tags : TagTable) (e : TExpr) : Bool :=
  (match lintConstInt e with
   | some v => 0 <= v
   | none => false) ||
  (match intKindOf? tags e.ty.ty with
   | some k => !k.isSigned && k.rank < IntKind.int.rank
   | none => false)

/-- -Wsign-compare on one comparison node. -/
def lintSignCompare (st : ESt) (e : TExpr) : ESt :=
  match e.kind with
  | .cmp _ a b =>
      let a' := writtenOp a
      let b' := writtenOp b
      match lintIntKind st.tags a', lintIntKind st.tags b' with
      | some ka, some kb =>
          if ka.isSigned == kb.isSigned then st
          -- a signed common type (the signed operand strictly wider): the
          -- comparison is exact, no value converts to unsigned
          else if (uacInt ka kb).isSigned then st
          else
            let ok :=
              if ka.isSigned then
                lintKnownNonNeg st.tags a' ||
                (match lintConstInt b' with
                 | some v => ka.minVal <= v && v <= ka.maxVal
                 | none => false)
              else
                lintKnownNonNeg st.tags b' ||
                (match lintConstInt a' with
                 | some v => kb.minVal <= v && v <= kb.maxVal
                 | none => false)
            if ok then st
            else lintPush st "sign-compare" e.loc
              s!"comparison of '{lintKindName ka}' and '{lintKindName kb}'"
      | _, _ => st
  | _ => st

/-- -Wdiv-by-zero / -Wshift-count-* on one binary node. -/
def lintBinDiags (st : ESt) (e : TExpr) : ESt :=
  match e.kind with
  | .binary op a b =>
      let st :=
        if op == .div || op == .mod then
          match lintConstInt b with
          | some 0 =>
              if lintIntKind st.tags b matches some _ then
                lintPush st "div-by-zero" e.loc "division by zero"
              else st
          | _ => st
        else st
      if op == .shl || op == .shr then
        match lintConstInt b with
        | some v =>
            match lintIntKind st.tags a with
            | some k =>
                if v < 0 then lintPush st "shift-count-negative" e.loc "shift count is negative"
                else if v >= k.width then
                  lintPush st "shift-count-overflow" e.loc "shift count >= width of type"
                else st
            | none => st
        | none => st
      else st
  | _ => st

/-! ## -Woverflow, -Wreturn-local-addr -/

/-- -Woverflow on one arithmetic node: the mathematical result of signed constant
    arithmetic must be representable in the (signed) result type; unsigned
    arithmetic wraps and never warns. -/
def lintOverflow (st : ESt) (e : TExpr) : ESt :=
  match e.kind with
  | .binary op a b =>
      if op == .add || op == .sub || op == .mul then
        match lintConstInt a, lintConstInt b, intKindOf? st.tags e.ty.ty with
        | some x, some y, some k =>
            -- unsigned arithmetic wraps (defined behaviour) and never warns
            if !k.isSigned then st
            -- operands of the common type are in range (a truncated wider constant
            -- would already have lost its mathematical value)
            else if x < k.minVal || k.maxVal < x || y < k.minVal || k.maxVal < y then st
            else
              let r := if op == .add then x + y else if op == .sub then x - y else x * y
              if r < k.minVal || k.maxVal < r then
                lintPush st "overflow" e.loc "integer overflow in expression"
              else st
        | _, _, _ => st
      else st
  | .unary .neg a =>
      match lintConstInt a, intKindOf? st.tags e.ty.ty with
      | some v, some k =>
          if k.isSigned && k.minVal ≤ v && v ≤ k.maxVal && (-v < k.minVal || k.maxVal < -v) then
            lintPush st "overflow" e.loc "integer overflow in expression"
          else st
      | _, _ => st
  | _ => st

mutual
/-- Is `e` a reference to an automatic (non-parameter) local object of the enclosing
    function: the variable itself or a member/array element of it? -/
partial def lintAutoLocalRef (st : ESt) : TExpr → Bool
  | .mk (.var (.local id)) _ _ =>
      match st.locals[id]? with
      | some v => !v.isParam
      | none => false
  | .mk (.member base _ _) _ _ => lintAutoLocalRef st base
  | .mk (.deref inner) _ _ => lintAutoLocalPtr st inner
  | _ => false

/-- Is the value of `e` the address of an automatic local object (of the function
    being linted)? -/
partial def lintAutoLocalPtr (st : ESt) : TExpr → Bool
  | .mk (.cast k inner) _ _ =>
      if k == .arrayDecay then
        -- the decayed array itself: automatic unless it is a parameter
        match inner with
        | .mk (.var (.local id)) _ _ =>
            match st.locals[id]? with
            | some v => !v.isParam
            | none => false
        | _ => lintAutoLocalRef st inner
      else (k == .lvalueToRvalue || k == .noop) && lintAutoLocalPtr st inner
  | .mk (.var (.local id)) _ _ => st.addrLocals.contains id
  | .mk (.ptrAdd p _ _ _ _) _ _ => lintAutoLocalPtr st p
  | .mk (.addrOf inner) _ _ => lintAutoLocalRef st inner
  | _ => false
end

/-- -Wparentheses: an assignment used as a condition. -/
def lintCondAssign (st : ESt) (loc : SrcLoc) (c : TExpr) : ESt :=
  match (lintStripBool c).kind with
  | .assign _ _ => lintPush st "parentheses" loc
      "suggest parentheses around assignment used as truth value"
  | _ => st

/-- The per-expression diagnostic walk (runs on every expression node). -/
def lintExprDiag (st : ESt) (e : TExpr) : ESt :=
  let st := lintBinDiags (lintSignCompare st e) e
  let st := lintOverflow st e
  match e.kind with
  | .cond c _ _ => lintCondAssign st c.loc c
  | .assign lhs rhs =>
      -- track pointer locals that hold the address of an automatic local object
      match lhs.kind with
      | .var (.local id) =>
          if lintAutoLocalPtr st rhs then { st with addrLocals := id :: st.addrLocals }
          else { st with addrLocals := st.addrLocals.erase id }
      | _ => st
  | _ => st

/-- The generic initializer walk visits only the root of each store expression;
    this descends into the whole subtree so that nested constant arithmetic
    (parenthesised / negated / mixed) is checked too.  The root itself is
    skipped by identity: the generic walk visits it right after this hook. -/
def lintInitDiag (st : ESt) (root : TExpr) : ESt :=
  lintWalkExpr (fun _ acc => acc)
    (fun e acc => if e == root then acc else lintExprDiag acc e) root st

/-- The per-statement diagnostic walk: statement-level -Wunused-value,
    -Wparentheses on condition contexts, and -Wreturn-local-addr. -/
def lintStmtDiag (st : ESt) (s : TStmt) : ESt :=
  match s with
  | .expr e =>
      if lintHasEffect e then st
      else lintPush st "unused-value" (lintStmtLoc st.locals s) "statement with no effect"
  | .if_ c _ _ => lintCondAssign st c.loc c
  | .while_ c _ => lintCondAssign st c.loc c
  | .doWhile _ c => lintCondAssign st c.loc c
  | .for_ _ (some c) _ _ => lintCondAssign st c.loc c
  | .declLocal id init =>
      -- The generic walk visits only the root of each initializer store
      -- expression; descend into the whole subtree here so that nested
      -- constant arithmetic (parenthesised / negated / mixed) is checked too.
      -- The root itself is skipped: the generic walk visits it right after
      -- this statement hook.
      let st := match init with
        | some (.mk _ items) => items.foldl (fun acc it =>
            match it with
            | .store _ e _ => lintInitDiag acc e
            | _ => acc) st
        | none => st
      -- a pointer local initialized with the address of an automatic local object
      let marked := match init with
        | some (.mk _ items) => items.any (fun it =>
            match it with
            | .store _ e _ => lintAutoLocalPtr st e
            | _ => false)
        | _ => false
      if marked then { st with addrLocals := id :: st.addrLocals } else st
  | .return_ (some e) =>
      if lintAutoLocalPtr st e then
        lintPush st "return-local-addr" e.loc "function returns address of local variable"
      else st
  | _ => st

/-- Sort diagnostics by source position (stable). -/
def lintSorted (ds : Array Diag) : Array Diag :=
  let indexed : Array (Diag × Nat) :=
    ((List.range ds.size).map (fun i => (ds[i]!, i))).toArray
  let sorted := indexed.qsort (fun a b =>
    if a.1.loc.line != b.1.loc.line then a.1.loc.line < b.1.loc.line
    else if a.1.loc.col != b.1.loc.col then a.1.loc.col < b.1.loc.col
    else a.2 < b.2)
  sorted.map (fun p => p.1)

/-- Run all TAST-based warnings over one TU, in source order. -/
def lintTU (opts : LangOpts) (tu : TUnit) : Array Diag :=
  let noreturns := tu.funcs.filter (fun f => f.noreturn) |>.map (fun f => f.name)
  let refs := lintGlobalRefs tu
  let perFunc := tu.funcs.foldl (fun k f =>
    let st0 : ESt := { opts := opts, tags := tu.tags, locals := f.locals }
    let st := lintWalkStmt (fun x acc => lintStmtDiag acc x) (fun e acc => lintExprDiag acc e) f.body st0
    let usage := lintUsageFunc f
    k ++ lintUnusedLocals opts f usage
      ++ st.diags
      ++ lintSwitchDiags noreturns opts f.locals f.body #[]
      ++ lintUnusedLabels opts f.locals f.body
      ++ lintReturnDiags noreturns opts f
      ) #[]
  lintSorted (perFunc ++ lintUnusedFunctions opts tu refs ++ lintUninit opts tu)

end C23.Sema
