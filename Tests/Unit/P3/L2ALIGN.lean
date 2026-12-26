/-
  Tests.Unit.P3.L2ALIGN — unit tests of task PH3-L2-TYPEDEF-ALIGN (typedef aligned attribute) (group "p3-l2align", ELEC-500).

  Pure vectors over the alignment contract introduced by the task kit (FIX-P2-MAN88):
  `Quals.align` (a typedef `__attribute__((aligned(N)))` requirement recorded in the
  qualifiers), `QType.alignOf?` (natural alignment raised to the recorded requirement),
  `Quals.cvrEq` (alignment is not part of qualifier equality for compatibility) and
  `Sema.compatible` / `Sema.composite` (a typedef with `aligned(N)` stays compatible with
  the plain type; the composite keeps the strictest alignment).
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.P3.L2ALIGN
open C23 C23.TAST C23.Test

private def tags : TagTable := TagTable.initial

/-- `int` with no qualifiers. -/
private def plainInt : QType := QType.mk (.int .int) {}
/-- `int` carrying a typedef `aligned(8)` requirement. -/
private def intA8 : QType := QType.mk (.int .int) { align := some 8 }
/-- `int` carrying a typedef `aligned(16)` requirement. -/
private def intA16 : QType := QType.mk (.int .int) { align := some 16 }
/-- `char` carrying a typedef `aligned(16)` requirement. -/
private def charA16 : QType := QType.mk (.int .char) { align := some 16 }
/-- `const int` carrying a typedef `aligned(8)` requirement. -/
private def constIntA8 : QType := QType.mk (.int .int) { const := true, align := some 8 }
/-- pointer to `int` carrying `aligned(16)`. -/
private def ptrA16 : QType := QType.mk (.pointer plainInt) { align := some 16 }
/-- array `int[3]` of `aligned(8)` elements. -/
private def arrA8 : QType := QType.mk (.array intA8 (.known 3)) {}

private def al (name : String) (t : QType) (expected : Option Nat) : Case :=
  eq name (fun _ => t.alignOf? tags) expected

private def cmp (name : String) (a b : QType) (expected : Bool) : Case :=
  eq name (fun _ => Sema.compatible tags a b) expected

private def uni (name : String) (a b : Quals) (expected : Quals) : Case :=
  eq name (fun _ => a.union b) expected

private def comp (name : String) (a b : QType) (expected : QType) : Case :=
  eq name (fun _ => Sema.composite tags a b) expected

/- ## Sema pipeline: attribute-argument constant expressions and validation

The `aligned(N)` argument of a typedef is a general constant expression
(`sizeof(type-name)`, `_Alignof(type-name)`, casts, conditionals) and is validated
individually: a non-constant argument, a negative value or a value that is not a power
of 2 is rejected (GCC semantics); `aligned(0)` is accepted and ignored. -/

/- ## Sema pipeline helpers (parse + analyze a source snippet) -/

private def toks (src : String) : CResult (Array Token) := do
  Lex.convertTokens (← Lex.ppTokenize "t.c" src)

private def sema (src : String) : CResult (TUnit × Array Diag) := do
  let tu ← Parse.parseTranslationUnit (← toks src)
  Sema.analyze tu

private def semaU (src : String) : CResult TUnit := do
  let (u, _) ← sema src
  pure u

/-- `__alignof__` of the first global of `src` (a `T g;` object of the typedef). -/
private def galign (src : String) : CResult (Option Nat) := do
  let u ← semaU src
  match u.globals.head? with
  | some g => pure (g.ty.alignOf? u.tags)
  | none => pure none

/-- `src` must analyze without errors. -/
private def accCase (name : String) (src : String) : Case :=
  check name (fun _ => (sema src).toBool)

/-- `src` must be rejected with a diagnostic containing `sub`. -/
private def rejCase (name : String) (src : String) (sub : String) : Case :=
  check name (fun _ => match sema src with
    | .error d => (d.msg.splitOn sub).length > 1
    | .ok _ => false)

private def gcase (name : String) (src : String) (expected : Option Nat) : Case :=
  check name (fun _ => match galign src with
    | .ok v => v == expected
    | .error _ => false)

def pipeCases : List Case := [
    -- ### general constant-expression arguments
    gcase "aligned(sizeof(long)) is 8"
      "typedef int T __attribute__((aligned(sizeof(long)))); T g;" (some 8),
    gcase "aligned(_Alignof(long)) is 8"
      "typedef int T __attribute__((aligned(_Alignof(long)))); T g;" (some 8),
    gcase "aligned((int)8) is 8"
      "typedef int T __attribute__((aligned((int)8))); T g;" (some 8),
    gcase "aligned(1 ? 16 : 8) is 16"
      "typedef int T __attribute__((aligned(1 ? 16 : 8))); T g;" (some 16),
    gcase "aligned(2 * 8) is 16"
      "typedef int T __attribute__((aligned(2 * 8))); T g;" (some 16),
    -- ### aligned(0) is accepted and ignored (GCC warns)
    accCase "aligned(0) is accepted and ignored"
      "typedef int T __attribute__((aligned(0))); T g;",
    -- ### invalid requirements are rejected, never silently dropped or masked
    rejCase "aligned(-1) is rejected" "typedef int T __attribute__((aligned(-1)));"
      "requested alignment is negative",
    rejCase "aligned(3) is rejected" "typedef int T __attribute__((aligned(3)));"
      "requested alignment is not a power of 2",
    rejCase "aligned(3), aligned(8) rejects the 3"
      "typedef int T __attribute__((aligned(3), aligned(8)));"
      "requested alignment is not a power of 2",
    rejCase "non-constant argument is rejected"
      "typedef int T __attribute__((aligned(x))); extern int x;"
      "requested alignment is not an integer constant",
    rejCase "undeclared argument is rejected"
      "typedef int T __attribute__((aligned(no_such_name)));"
      "requested alignment is not an integer constant",
  ]

def cases : List Case := [
    -- ### alignOf?: the recorded requirement raises the natural alignment
    al "plain int keeps its natural alignment" plainInt (some 4),
    al "int with aligned(8) aligns to 8" intA8 (some 8),
    al "char with aligned(16) aligns to 16" charA16 (some 16),
    al "pointer with aligned(16) aligns to 16" (QType.mk (.pointer plainInt) { align := some 16 }) (some 16),
    al "aligned(2) cannot lower int below 4" (plainInt.withQuals { align := some 2 }) (some 4),
    al "const int with aligned(8) aligns to 8" constIntA8 (some 8),
    -- ### alignOf?: arrays recurse into the (qualified) element type
    al "array of aligned(8) elements aligns to 8" arrA8 (some 8),
    al "array of plain int keeps 4" (QType.mk (.array plainInt (.known 3)) {}) (some 4),
    -- ### cvrEq: alignment is not part of qualifier equality
    eq "cvrEq ignores align" (fun _ => ({ const := true, align := some 8 } : Quals).cvrEq { const := true }) true,
    eq "cvrEq still sees const" (fun _ => ({ align := some 8 } : Quals).cvrEq { const := true }) false,
    eq "cvrEq both none" (fun _ => ({} : Quals).cvrEq { align := some 16 }) true,
    -- ### union: the strictest requirement wins
    uni "union keeps the max align" { align := some 8 } { align := some 16 } { align := some 16 },
    uni "union keeps a present align" { align := some 8 } {} { align := some 8 },
    uni "union merges const and align" { const := true, align := some 8 } { volatile := true } { const := true, volatile := true, align := some 8 },
    -- composite: compatible types with different align requirements compose
    comp "composite of int and aligned(8) int keeps the requirement" plainInt intA8 intA8,
    comp "composite of aligned(8) and aligned(16) keeps 16" intA8 intA16 intA16,
    -- ### compatible: a typedef with aligned(N) stays compatible with the plain type
    cmp "aligned(8) int is compatible with int" intA8 plainInt true,
    cmp "aligned(8) int is compatible with aligned(16) int" intA8 intA16 true,
    cmp "const int is not compatible with int" constIntA8 plainInt false,
    cmp "pointer vs int incompatible" ptrA16 plainInt false
  ]

def group : Group := { name := "p3-l2align", cases := cases ++ pipeCases }

end Tests.Unit.P3.L2ALIGN
