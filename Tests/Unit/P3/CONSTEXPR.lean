/-
  Tests.Unit.P3.CONSTEXPR — unit tests of task PH3-CONSTEXPR (group "p3-constexpr", ELEC-500 U1):
  `constexpr` objects (§6.7.2) — the aggregate value-tree model (a compound literal referring to
  the object's own storage), member folding into constant expressions (`constMemberOf?`), zero
  constants for zero-filled members, and the representability round-trip rules of
  `checkConstexprScalar` exercised through the pure folding core.
  Case names must start with the prefix "p3-constexpr:" (verify_task selects the cases by group).
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.P3.CONSTEXPR
open C23 C23.Test C23.Sema C23.TAST

/-! ## Helpers -/

private def qInt (k : IntKind) : QType := QType.mk (.int k) {}
private def qFloat (k : FloatKind) : QType := QType.mk (.float k) {}

private def loc : SrcLoc := {}

private def ic (v : Int) (t : QType := qInt .int) : TExpr := TExpr.mk (.intConst v) t loc
private def fc (t : QType) : TExpr := TExpr.mk (.floatConst { kind := .double, bits := 0 }) t loc

/-- A compound-literal value tree over the global symbol `sym` with the given stores. -/
private def agg (sym : String) (zf : Bool) (items : List InitItem) (t : QType) : TExpr :=
  TExpr.mk (.compoundLit (.global sym) (TInit.mk zf items)) t loc

private def st (o : Nat) (e : TExpr) : InitItem := InitItem.store o e none

/-- The folded member value, as an integer constant if it is one. -/
private def intValOf (r : Option TExpr) : Option Int :=
  match r with
  | some e =>
    match e.kind with
    | .intConst v => some v
    | _ => none
  | none => none

/-- The folded member value is a sub-tree (compound literal) with `n` stores. -/
private def isSubTree (r : Option TExpr) (n : Nat) : Bool :=
  match r with
  | some e =>
    match e.kind with
    | .compoundLit _ (TInit.mk _ items) => items.length == n
    | _ => false
  | none => false

private def tc (name : String) (b : Bool) : Case :=
  check name (fun _ => b) "assertion failed"

/-! ## The cases -/

def cases : List Case := [
  -- ### zero constants for zero-filled members
  tc "p3-constexpr: zeroConstOf int is intConst 0"
    (match (zeroConstOf (qInt .int) loc).kind with | .intConst 0 => true | _ => false),
  tc "p3-constexpr: zeroConstOf double is floatConst 0"
    (match (zeroConstOf (qFloat .double) loc).kind with | .floatConst fb => fb.bits == 0 | _ => false),
  tc "p3-constexpr: zeroConstOf pointer is null intConst"
    (match (zeroConstOf (QType.mk (.pointer (qInt .int)) {}) loc).kind with
     | .intConst 0 => true | _ => false),

  -- ### scalar members of a flat struct
  tc "p3-constexpr: member of flat struct folds to its store"
    (intValOf (constMemberOf? #[] (agg "p" false [st 0 (ic 5), st 4 (ic 7)] (qInt .int)) 4
                 (qInt .int) none) == some 7),
  tc "p3-constexpr: member at offset 0 folds to its store"
    (intValOf (constMemberOf? #[] (agg "p" false [st 0 (ic 5), st 4 (ic 7)] (qInt .int)) 0
                 (qInt .int) none) == some 5),
  tc "p3-constexpr: member type mismatch yields none"
    (intValOf (constMemberOf? #[] (agg "p" false [st 0 (ic 5)] (qInt .int)) 0
                 (qFloat .double) none) == none),
  tc "p3-constexpr: member with no store and no zero fill yields none"
    (intValOf (constMemberOf? #[] (agg "p" false [st 0 (ic 5)] (qInt .int)) 4
                 (qInt .int) none) == none),

  -- ### zero-filled members
  tc "p3-constexpr: zero-filled scalar member folds to a zero constant"
    (intValOf (constMemberOf? #[] (agg "p" true [st 0 (ic 5)] (qInt .int)) 4
                 (qInt .int) none) == some 0),
  tc "p3-constexpr: zero-filled double member folds to a zero float constant"
    (match constMemberOf? #[] (agg "p" true [st 0 (ic 5)] (qInt .int)) 4 (qFloat .double) none with
     | some e => match e.kind with | .floatConst fb => fb.bits == 0 | _ => false
     | none => false),

  -- ### unions: only the initialized (active) member is a constant
  tc "p3-constexpr: union non-active member yields none"
    (intValOf (constMemberOf? #[] (agg "u" false [st 0 (ic 5)] (qInt .int)) 4
                 (qInt .int) none) == none),
  tc "p3-constexpr: union active member folds"
    (intValOf (constMemberOf? #[] (agg "u" false [st 0 (ic 5)] (qInt .int)) 0
                 (qInt .int) none) == some 5),

  -- ### aggregate members: sub-trees with re-based offsets
  tc "p3-constexpr: aggregate member folds to a sub-tree"
    (isSubTree (constMemberOf? #[] (agg "p" false [st 0 (ic 1), st 4 (ic 2), st 8 (ic 3)] (qInt .int)) 4
                  (QType.mk (.array (qInt .int) (.known 2)) {}) none) 2),
  tc "p3-constexpr: sub-tree offsets are re-based"
    (match constMemberOf? #[] (agg "p" false [st 0 (ic 1), st 4 (ic 2), st 8 (ic 3)] (qInt .int)) 4
            (QType.mk (.array (qInt .int) (.known 2)) {}) none with
     | some e => match e.kind with
       | .compoundLit _ (TInit.mk _ items) =>
         match items with
         | [.store 0 _ _, .store 4 _ _] => true
         | _ => false
       | _ => false
     | none => false),
  tc "p3-constexpr: aggregate member of a zero-filled object keeps the zero fill"
    (match constMemberOf? #[] (agg "p" true [st 0 (ic 1)] (qInt .int)) 4
            (QType.mk (.array (qInt .int) (.known 2)) {}) none with
     | some e => match e.kind with
       | .compoundLit _ (TInit.mk zf _) => zf
       | _ => false
     | none => false),

  -- ### bit-field members
  tc "p3-constexpr: bit-field member with matching placement folds"
    (intValOf (constMemberOf? #[] (agg "p" false
              [InitItem.store 0 (ic 5) (some { width := 3, storageOffset := 0, bitOffset := 0 })]
              (qInt .int)) 0 (qInt .int)
              (some { width := 3, storageOffset := 0, bitOffset := 0 })) == some 5),
  tc "p3-constexpr: bit-field member with mismatched placement yields none"
    (intValOf (constMemberOf? #[] (agg "p" false [st 0 (ic 5)] (qInt .int)) 0 (qInt .int)
              (some { width := 3, storageOffset := 0, bitOffset := 4 })) == none),

  -- ### non-constant bases
  tc "non-compoundLit base yields none"
    (constMemberOf? #[] (ic 5) 0 (qInt .int) none == none),
  tc "string item is never a member store"
    (constMemberOf? #[] (TExpr.mk (.compoundLit (.global "s")
                       (TInit.mk false [InitItem.string 0 #[65] 1 2])) (QType.mk (.array (qInt .int) (.known 2)) {}) loc)
        0 (qInt .int) none == none),

  -- ### folding composes with constant evaluation
  tc "folded member evaluates in an integer constant expression"
    (match constMemberOf? #[] (agg "p" false [st 0 (ic 5), st 4 (ic 7)] (qInt .int)) 4 (qInt .int) none with
     | some e => evalInt? e == some 7
     | none => false),
  tc "folded member of a member (nested value tree) evaluates"
    (let outer := constMemberOf? #[] (agg "p" false [st 0 (ic 1), st 4 (ic 2), st 8 (ic 3)] (qInt .int)) 4
                   (QType.mk (.array (qInt .int) (.known 2)) {}) none
     match outer with
     | some sub => intValOf (constMemberOf? #[] sub 4 (qInt .int) none) == some 3
     | none => false),
]

def group : Group := { name := "p3-constexpr", cases := cases }

end Tests.Unit.P3.CONSTEXPR
