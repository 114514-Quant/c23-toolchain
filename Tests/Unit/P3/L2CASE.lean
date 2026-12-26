/-
  Tests.Unit.P3.L2CASE — unit tests of task PH3-L2-CASERANGE (GNU case ranges) (group
  "p3-l2case", ELEC-500).  Covers: parsing `case lo ... hi:`, the TAST shape
  (`TStmt.caseRange lo hi` with wrapped endpoints, no expansion of large ranges), diagnostics
  (GNU-extension pedantic warning in strict ISO mode only, empty-range warning,
  duplicate/overlap rejection, non-constant endpoints, outside switch, `1...5` lexing), and
  end-to-end execution of range dispatch through the real pipeline (parse → sema → lower →
  IR interpreter): char ranges, negative ranges, huge ranges, unsigned ranges, mixed
  single/range/default with fallthrough.
  Case names must start with the prefix "p3-l2case:" (verify_task selects the cases by group).
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.P3.L2CASE
open C23 C23.TAST C23.Test

/-! ## Helpers -/

def toks (src : String) : CResult (Array Token) := do
  Lex.convertTokens (← Lex.ppTokenize "t.c" src)

/-- Full pipeline: parse + semantic analysis (with diagnostics). -/
def sema (src : String) : CResult (TUnit × Array Diag) := do
  let tu ← Parse.parseTranslationUnit (← toks src)
  Sema.analyze tu

/-- Full pipeline: parse + semantic analysis, diagnostics dropped. -/
def semaU (src : String) : CResult TUnit := do
  let (u, _) ← sema src
  pure u

/-- `src` must analyze without errors. -/
def acc (name : String) (src : String) : Case :=
  check name (fun _ => (sema src).toBool)

/-- `src` must be rejected with a diagnostic containing `sub`. -/
def rejCase (name : String) (src : String) (sub : String) : Case :=
  check name (fun _ => match sema src with
    | .error d => (d.msg.splitOn sub).length > 1
    | .ok _ => false)

/-- The typed body of the first function of `src`. -/
def fbody (src : String) : CResult TStmt := do
  let u ← semaU src
  match u.funcs.head? with
  | some f => pure f.body
  | none => throw { msg := "no function" }

/-- All GNU case ranges `(lo, hi)` of a typed body, in source order.  A `.caseRange` body is
    descended into (further labels of the same switch may follow it); nested `switch` bodies
    are entered too, so this helper collects every range of the function, not one switch's. -/
partial def rangesOf : TStmt → List (Int × Int)
  | .caseRange lo hi b => (lo, hi) :: rangesOf b
  | .compound items => items.flatMap rangesOf
  | .case_ _ b | .default_ b | .label _ b => rangesOf b
  | .if_ _ t e => rangesOf t ++ (match e with | some e => rangesOf e | none => [])
  | .while_ _ b | .doWhile b _ => rangesOf b
  | .for_ init _ _ b =>
    (match init with | some i => rangesOf i | none => []) ++ rangesOf b
  | .switch_ _ b _ _ => rangesOf b
  | _ => []

/-- Parse and analyse `src` with the driver options `args`; the diagnostics. -/
def diagsOf (src : String) (args : List String := []) : List Diag :=
  let opts : LangOpts := match C23.Driver.parseArgs args with
    | .ok o => o.lang
    | .error _ => {}
  match (do
    let pps ← C23.Lex.ppTokenizeWith opts "t.c" src
    let toks ← C23.Lex.convertTokens pps
    let (ast, pdiags) ← C23.Parse.parseTranslationUnitDiags toks opts
    if pdiags.any (·.isError) then pure pdiags
    else match C23.Sema.analyzeDiags ast opts "" with
      | .ok (_, sd) => pure (pdiags ++ sd)
      | .error e => pure (pdiags.push e)) with
  | .ok d => d.toList
  | .error e => [e]

/-- `src` produces a diagnostic whose message contains `sub`. -/
def hasMsg (sub : String) (src : String) (args : List String := []) : Bool :=
  (diagsOf src args).any (fun d => (d.msg.splitOn sub).length > 1)

/-- `src` produces no diagnostic at all. -/
def clean (src : String) (args : List String := []) : Bool :=
  (diagsOf src args).isEmpty

/-- Parse → sema → lower → run in the IR interpreter; the exit code of `main`. -/
def runSrc (src : String) : Except String Int :=
  match semaU src with
  | .error d => .error s!"sema: {d.msg}"
  | .ok tu =>
    match C23.IR.lowerTUWith tu with
    | .error d => .error s!"lower: {d.msg}"
    | .ok m =>
      match C23.IR.interpMain m 1000000 with
      | .ok r => .ok r.exitCode
      | .error e => .error e

/-- The lowered module of `src` (parse → sema → lower). -/
def lowerSrc (src : String) : Except String C23.IR.Module :=
  match semaU src with
  | .error d => .error s!"sema: {d.msg}"
  | .ok tu =>
    match C23.IR.lowerTUWith tu with
    | .ok m => .ok m
    | .error d => .error s!"lower: {d.msg}"

def eqRun (name : String) (src : String) (expected : Int) : Case :=
  check name (fun _ => match runSrc src with | .ok r => r == expected | .error _ => false)
    (match runSrc src with
    | .ok r => s!"expected exit {expected}, got {r}"
    | .error e => s!"expected exit {expected}, error: {e}")

def SWITCH5 := "int f(int x) { switch (x) { case 1 ... 5: return 1; } return 0; }"

def cases : List Case := [
  -- ### parsing and TAST shape
  acc "p3-l2case: range accepted" SWITCH5,
  check "p3-l2case: TAST shape caseRange 1 5" (fun _ =>
    match fbody SWITCH5 with
    | .ok b => rangesOf b == [(1, 5)]
    | .error _ => false) "expected TStmt.caseRange 1 5",
  acc "p3-l2case: range with char constants" "int f(char c) { switch (c) { case 'a' ... 'z': return 1; } return 0; }",
  check "p3-l2case: char range wraps to 97 122" (fun _ =>
    match fbody "int f(char c) { switch (c) { case 'a' ... 'z': return 1; } return 0; }" with
    | .ok b => rangesOf b == [(97, 122)]
    | .error _ => false) "expected TStmt.caseRange 97 122",
  check "p3-l2case: negative range" (fun _ =>
    match fbody "int f(int x) { switch (x) { case -5 ... -2: return 1; } return 0; }" with
    | .ok b => rangesOf b == [(-5, -2)]
    | .error _ => false) "expected TStmt.caseRange (-5) (-2)",
  -- ### endpoint wrapping and empty ranges
  --! `case -1 ... 1:` on an unsigned switch: -1 wraps to UINT_MAX, so the range is empty
  check "p3-l2case: unsigned endpoints wrap" (fun _ =>
    match fbody "int f(unsigned x) { switch (x) { case -1 ... 1: return 1; } return 0; }" with
    | .ok b => rangesOf b == [(4294967295, 1)]
    | .error _ => false) "expected wrapped endpoints 4294967295 1",
  check "p3-l2case: empty range warns but is accepted" (fun _ =>
    hasMsg "empty range" "int f(unsigned x) { switch (x) { case -1 ... 1: return 1; } return 0; }" &&
    (sema "int f(unsigned x) { switch (x) { case -1 ... 1: return 1; } return 0; }").toBool)
    "expected an empty-range warning and acceptance",
  -- ### diagnostics
  check "p3-l2case: pedantic warns in strict ISO mode" (fun _ =>
    hasMsg "GNU extension" "int f(int x) { switch (x) { case 1 ... 5: return 1; } return 0; }"
      ["-std=c11", "-pedantic"]) "expected a pedantic GNU-extension warning",
  check "p3-l2case: pedantic-errors rejects in strict ISO mode" (fun _ =>
    ((diagsOf "int f(int x) { switch (x) { case 1 ... 5: return 1; } return 0; }"
      ["-std=c11", "-pedantic-errors"]).any (·.isError)))
    "expected an error under -pedantic-errors",
  check "p3-l2case: silent in GNU mode" (fun _ =>
    clean "int f(int x) { switch (x) { case 1 ... 5: return 1; } return 0; }" ["-std=gnu11"] &&
    clean "int f(int x) { switch (x) { case 1 ... 5: return 1; } return 0; }") "expected no diagnostics in GNU mode",
  check "p3-l2case: no pedantic warning without -pedantic" (fun _ =>
    clean "int f(int x) { switch (x) { case 1 ... 5: return 1; } return 0; }" ["-std=c11"])
    "expected no diagnostics in c11 without -pedantic",
  -- ### rejections
  rejCase "single case inside a range rejected" "int f(int x) { switch (x) { case 1 ... 5: return 1; case 3: return 2; } }" "duplicate",
  rejCase "range overlapping a single case rejected" "int f(int x) { switch (x) { case 3: return 1; case 1 ... 5: return 2; } }" "duplicate",
  rejCase "overlapping ranges rejected" "int f(int x) { switch (x) { case 1 ... 5: return 1; case 4 ... 9: return 2; } }" "duplicate",
  rejCase "non-constant endpoint rejected" "int f(int x, int y) { switch (x) { case y ... 5: return 1; } return 0; }" "constant",
  rejCase "case range outside switch rejected" "int f(void) { case 1 ... 2: return 0; }" "switch",
  -- `1...5` (no spaces) is one pp-number, like GCC: rejected as a bad constant
  check "1...5 without spaces is rejected" (fun _ =>
    (diagsOf "int f(void) { switch (0) { case 1...5: return 1; } return 0; }").any (·.isError))
    "expected a parse/classification error for the pp-number 1...5",
  -- ### execution through the real pipeline
  eqRun "char ranges dispatch" "int f(char c) { switch (c) { case 'a' ... 'z': return 1; case '0' ... '9': return 2; default: return 0; } }
int main(void) { return f('q') * 100 + f('7') * 10 + f('#'); }" 120,
  eqRun "huge and negative ranges dispatch" "int f(int x) { switch (x) { case -5 ... -2: return 1; case 0 ... 1000000: return 2; default: return 3; } }
int main(void) { return f(-3) + f(0) + f(1000000) + f(-1) + f(1000001); }" (1 + 2 + 2 + 3 + 3),
  eqRun "unsigned range dispatch" "int f(unsigned x) { switch (x) { case 0xFFFFFFFEu ... 0xFFFFFFFFu: return 1; case 1 ... 3: return 2; default: return 0; } }
int main(void) { return f(0xFFFFFFFFu) * 10 + f(2) + f(4); }" 12,
  eqRun "mixed singles, ranges and fallthrough" "int f(int x) { switch (x) { case 1: case 2 ... 4: return 1; case 5 ... 6: case 8: return 2; default: return 9; } }
int main(void) { return f(3) * 100 + f(6) * 10 + f(8); }" 122,
  eqRun "range body with break" "int f(int x) { int r = 7; switch (x) { case 1 ... 3: r = 1; break; default: r = 2; } return r; }
int main(void) { return f(2) * 10 + f(9); }" 12,
  -- ### consecutive ranges: both are collected and dispatchable
  check "consecutive ranges both collected" (fun _ =>
    match fbody "int f(int x) { switch (x) { case 1 ... 2: case 4 ... 6: return 3; default: return 0; } }" with
    | .ok b => rangesOf b == [(1, 2), (4, 6)]
    | .error _ => false) "expected rangesOf == [(1,2),(4,6)]",
  check "nested switch ranges stay its own" (fun _ =>
    (sema "int f(int x, int y) { switch (x) { case 1 ... 5: switch (y) { case 4 ... 9: break; default: break; } default: break; } return 0; }").toBool)
    "expected the inner switch's ranges not to overlap the outer ones",
  rejCase "consecutive overlapping ranges rejected" "int f(int x) { switch (x) { case 1 ... 2: return 1; case 2 ... 3: return 2; } }" "duplicate",
  -- ### empty ranges: warned, and still flagged as overlapping like GCC 13 (endpoint formula)
  check "empty range still warns" (fun _ =>
    hasMsg "empty range" "int f(int x) { switch (x) { case 5 ... 4: return 2; } return 0; }") "expected an empty-range warning",
  rejCase "real range before an empty range rejected" "int f(int x) { switch (x) { case 1 ... 6: return 1; case 5 ... 4: return 2; } }" "duplicate",
  rejCase "empty range before a real range rejected" "int f(int x) { switch (x) { case 5 ... 4: return 2; case 1 ... 6: return 1; } }" "duplicate",
  rejCase "single case duplicating an empty range rejected" "int f(int x) { switch (x) { case 5: return 1; case 5 ... 4: return 2; } }" "duplicate",
  -- a single case strictly below an empty range's lower bound is accepted (warn only),
  -- like GCC 13.3; both source orders
  acc "single case below an empty range accepted" "int f(int x) { switch (x) { case 4: return 1; case 5 ... 4: return 2; default: return 3; } }",
  acc "empty range before a lower single case accepted" "int f(int x) { switch (x) { case 5 ... 4: return 2; case 4: return 1; default: return 3; } }",
  -- a single case at the empty range's lower bound still conflicts, in both orders
  rejCase "empty range duplicating a single case rejected" "int f(int x) { switch (x) { case 5 ... 4: return 2; case 5: return 1; } }" "duplicate",
  -- point/real ranges against an empty range conflict by the lower-bound formula, both orders
  rejCase "point range vs empty range rejected" "int f(int x) { switch (x) { case 5 ... 5: return 1; case 5 ... 4: return 2; } }" "duplicate",
  rejCase "empty range vs point range rejected" "int f(int x) { switch (x) { case 5 ... 4: return 1; case 5 ... 5: return 2; } }" "duplicate",
  rejCase "real range vs empty range with higher lo rejected" "int f(int x) { switch (x) { case 1 ... 6: return 1; case 6 ... 3: return 2; } }" "duplicate",
  rejCase "empty range with higher lo vs real range rejected" "int f(int x) { switch (x) { case 6 ... 3: return 1; case 1 ... 6: return 2; } }" "duplicate",
  rejCase "wide real range vs empty range rejected" "int f(int x) { switch (x) { case 5 ... 6: return 1; case 6 ... 3: return 2; } }" "duplicate",
  rejCase "empty range vs wide real range rejected" "int f(int x) { switch (x) { case 5 ... 4: return 1; case 5 ... 6: return 2; } }" "duplicate",
  rejCase "empty ranges sharing a lower bound rejected" "int f(int x) { switch (x) { case 5 ... 4: return 1; case 5 ... 3: return 2; } }" "duplicate",
  -- statements after an empty range keep working; the preceding label falls through into it
  eqRun "empty range entered by fallthrough" "int f(int x) { switch (x) { case 4: x++; case 9 ... 8: return x; default: return 0; } }
int main(void) { return f(4) * 10 + f(3); }" 50
]

def group : Group := {
  name := "p3-l2case"
  cases := cases
}

end Tests.Unit.P3.L2CASE
