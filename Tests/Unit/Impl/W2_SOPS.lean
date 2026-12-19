/-
  Tests.Unit.Impl.W2_SOPS — implementer-owned unit tests of task W2-SOPS (group "impl-w2-sops").
  Focused tests of `C23.Sema.ExprOps`: `checkBinary` (usual arithmetic conversions, shifts,
  pointer arithmetic/comparison), `convertAssign` (§6.5.17.2) and `convertCast` (§6.5.4).
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_SOPS
open C23 C23.Test C23.Sema C23.TAST

/-! ## Helpers -/

private def qInt (k : IntKind) : QType := QType.mk (.int k) {}
private def qFloat (k : FloatKind) : QType := QType.mk (.float k) {}
private def qPtr (t : QType) : QType := QType.mk (.pointer t) {}
private def qCInt : QType := QType.mk (.int .int) { const := true }
private def qPtrDiff : QType := QType.mk (.int .long) {}
private def qVoid : QType := QType.mk .void {}
private def qStruct (n : TagId) : QType := QType.mk (.struct n) {}

private def iE (k : IntKind) (v : Int) : TExpr := TExpr.mk (.intConst v) (qInt k) {}
private def fE (k : FloatKind) : TExpr := TExpr.mk (.floatConst { kind := k, bits := 0 }) (qFloat k) {}
private def vE (t : QType) (s : String) : TExpr := TExpr.mk (.var (.global s)) t {}

private def hooks : SemaHooks := SemaHooks.exhausted
private def loc : SrcLoc := {}

/-- Run a `SemaM TExpr` action with an empty initial state; keep the value or the diagnostic. -/
private def runE (m : SemaM TExpr) : Except Diag TExpr :=
  match m.run {} with | .ok (e, _) => .ok e | .error d => .error d

private def okE (m : SemaM TExpr) (t : QType) : Bool :=
  match runE m with | .ok e => e.ty == t | .error _ => false

private def isCast (m : SemaM TExpr) (k : CastKind) : Bool :=
  match runE m with
  | .ok e => match e.kind with | .cast kk _ => kk == k | _ => false
  | .error _ => false

private def isBin (m : SemaM TExpr) (op : BinOp) : Bool :=
  match runE m with
  | .ok e => match e.kind with | .binary oo _ _ => oo == op | _ => false
  | .error _ => false

private def fails (m : SemaM TExpr) : Bool :=
  match runE m with | .ok _ => false | .error _ => true

/-- The action succeeds and yields exactly expression `e` (unchanged, no conversion). -/
private def isSame (m : SemaM TExpr) (e : TExpr) : Bool :=
  match runE m with | .ok r => r == e | .error _ => false

private def tc (name : String) (b : Bool) : Case :=
  check name (fun _ => b) "assertion failed"

-- frequently used operand expressions
private def pI : TExpr := vE (qPtr (qInt .int)) "pi"   -- int *
private def pC : TExpr := vE (qPtr qCInt) "pci"        -- const int *
private def pD : TExpr := vE (qPtr (qFloat .double)) "pd"  -- double *

def cases : List Case := [
  -- ### checkBinary: usual arithmetic conversions (§6.3.1.8)
  tc "sops: int+int" (okE (checkBinary hooks .add (iE .int 1) (iE .int 2) loc) (qInt .int)),
  tc "sops: uint+int→uint" (okE (checkBinary hooks .add (iE .uint 1) (iE .int 2) loc) (qInt .uint)),
  tc "sops: int+double→double" (okE (checkBinary hooks .add (iE .int 1) (fE .double) loc) (qFloat .double)),
  tc "sops: float+double→double" (okE (checkBinary hooks .add (fE .float) (fE .double) loc) (qFloat .double)),
  tc "sops: rel→int" (okE (checkBinary hooks .lt (iE .int 1) (iE .int 2) loc) (qInt .int)),
  tc "sops: shl promotes" (okE (checkBinary hooks .shl (iE .char 1) (iE .char 2) loc) (qInt .int)),
  tc "sops: mod float fails" (fails (checkBinary hooks .mod (fE .double) (fE .double) loc)),
  -- pointer arithmetic (§6.5.6)
  tc "sops: p+i" (okE (checkBinary hooks .add pI (iE .long 4) loc) (qPtr (qInt .int))),
  tc "sops: p-p" (okE (checkBinary hooks .sub pI (vE (qPtr (qInt .int)) "pi2") loc) (qPtrDiff)),
  tc "sops: p+p fails" (fails (checkBinary hooks .add pI (vE (qPtr (qInt .int)) "pi2") loc)),
  -- pointer comparison (§6.5.8/9)
  tc "sops: p==q" (okE (checkBinary hooks .eq pI (vE (qPtr (qInt .int)) "pi2") loc) (qInt .int)),
  tc "sops: p==0" (okE (checkBinary hooks .eq pI (iE .int 0) loc) (qInt .int)),
  tc "sops: p==double* ok" (okE (checkBinary hooks .eq pI pD loc) (qInt .int)),
  -- ### convertAssign (§6.5.17.2)
  tc "asg: int→long" (isCast (convertAssign hooks (iE .int 1) (qInt .long) loc) .intToInt),
  tc "asg: same type noop" (isSame (convertAssign hooks (iE .int 1) (qInt .int) loc) (iE .int 1)),
  tc "asg: int→double" (isCast (convertAssign hooks (iE .int 1) (qFloat .double) loc) .intToFloat),
  tc "asg: double→int" (isCast (convertAssign hooks (fE .double) (qInt .int) loc) .floatToInt),
  tc "asg: double→float" (isCast (convertAssign hooks (fE .double) (qFloat .float) loc) .floatToFloat),
  tc "asg: int*→const int*" (okE (convertAssign hooks pI (qPtr qCInt) loc) (qPtr qCInt)),
  tc "asg: const int*→int* is a -Wdiscarded-qualifiers warning, not an error (FIX-P2-MAN55)"
    (!fails (convertAssign hooks pC (qPtr (qInt .int)) loc)),
  tc "asg: int*→double* fails" (fails (convertAssign hooks pI (qPtr (qFloat .double)) loc)),
  tc "asg: int*→void*" (okE (convertAssign (hooks) pI (qPtr (qInt .int)) loc) (qPtr (qInt .int))),
  tc "asg: 0→int*" (isCast (convertAssign hooks (iE .int 0) (qPtr (qInt .int)) loc) .nullToPtr),
  tc "asg: int→int* fails" (fails (convertAssign hooks (iE .int 1) (qPtr (qInt .int)) loc)),
  -- ### convertCast (§6.5.4)
  tc "cast: int→double" (isCast (convertCast hooks (iE .int 1) (qFloat .double) loc) .intToFloat),
  tc "cast: double→int" (isCast (convertCast hooks (fE .double) (qInt .int) loc) .floatToInt),
  tc "cast: int→char" (isCast (convertCast hooks (iE .int 1) (qInt .char) loc) .intToInt),
  tc "cast: int→int*" (isCast (convertCast hooks (iE .int 1) (qPtr (qInt .int)) loc) .intToPtr),
  tc "cast: int*→long" (isCast (convertCast hooks pI (qInt .long) loc) .ptrToInt),
  tc "cast: int*→double*" (isCast (convertCast hooks pI (qPtr (qFloat .double)) loc) .ptrToPtr),
  tc "cast: to void" (isCast (convertCast hooks (iE .int 1) (qVoid) loc) .toVoid),
  tc "cast: struct→int fails" (fails (convertCast hooks (vE (qStruct 0) "s") (qInt .int) loc))
]

def group : Group := { name := "impl-w2-sops", cases := cases }

end Tests.Unit.Impl.W2_SOPS
