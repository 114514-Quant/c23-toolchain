/-
  Tests.Unit.Impl.W2_SCONST — implementer-owned unit tests of task W2-SCONST (group "impl-w2-sconst").
  Focused tests of `Sema.evalInt?`, `Sema.evalStatic?`, `Sema.evalAddr?` and the byte
  encoders in `C23/Sema/ConstEval.lean`.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_SCONST
open C23 C23.Test C23.TAST

/-! ## Helpers -/

private def qInt (k : IntKind) : QType := QType.mk (.int k) {}
private def qFloat (k : FloatKind) : QType := QType.mk (.float k) {}
private def qPtr (t : QType) : QType := QType.mk (.pointer t) {}
private def ic (v : Int) (k : IntKind) : TExpr := TExpr.mk (.intConst v) (qInt k) {}
private def cst (k : CastKind) (e : TExpr) (ty : QType) : TExpr := TExpr.mk (.cast k e) ty {}
private def bop (op : BinOp) (a b : TExpr) (k : IntKind) : TExpr :=
  TExpr.mk (.binary op a b) (qInt k) {}
private def uop (op : UnOp) (e : TExpr) (k : IntKind) : TExpr :=
  TExpr.mk (.unary op e) (qInt k) {}
private def cop (op : CmpOp) (a b : TExpr) : TExpr :=
  TExpr.mk (.cmp op a b) (qInt .int) {}
private def lgAnd (a b : TExpr) : TExpr := TExpr.mk (.logAnd a b) (qInt .int) {}
private def cnd (c t e : TExpr) : TExpr := TExpr.mk (.cond c t e) (qInt .int) {}
private def gvar (s : String) : TExpr := TExpr.mk (.var (.global s)) (qInt .int) {}

private def ev (name : String) (e : TExpr) (expected : Option Int) : Case :=
  eq name (fun _ => Sema.evalInt? e) expected

private def evalStatic (e : TExpr) : Option (List DataItem) :=
  Sema.evalStatic? #[{ kind := .enum, name := some "E", enumUnderlying := some .int }] e

private def st (name : String) (e : TExpr) (expected : Option (List DataItem)) : Case :=
  eq name (fun _ => evalStatic e) expected

def cases : List Case := [
  -- division/remainder truncate toward zero (§6.5.5)
  ev "sconst: div trunc toward zero" (bop .div (ic (-7) .int) (ic 2 .int) .int) (some (-3)),
  ev "sconst: div neg neg" (bop .div (ic (-7) .int) (ic (-2) .int) .int) (some 3),
  ev "sconst: div pos neg" (bop .div (ic 7 .int) (ic (-2) .int) .int) (some (-3)),
  ev "sconst: mod sign of dividend" (bop .mod (ic 7 .int) (ic (-2) .int) .int) (some 1),
  ev "sconst: mod neg dividend" (bop .mod (ic (-7) .int) (ic 2 .int) .int) (some (-1)),
  ev "sconst: div by zero" (bop .div (ic 1 .int) (ic 0 .int) .int) none,
  ev "sconst: mod by zero" (bop .mod (ic 1 .int) (ic 0 .int) .int) none,
  ev "sconst: intmin div -1" (bop .div (ic (-2147483648) .int) (ic (-1) .int) .int) none,
  ev "sconst: intmin mod -1" (bop .mod (ic (-2147483648) .int) (ic (-1) .int) .int) none,
  -- shifts
  ev "sconst: shl wraps" (bop .shl (ic 1 .int) (ic 31 .int) .int) (some (-2147483648)),
  ev "sconst: shr logical on uint" (bop .shr (ic (-16) .uint) (ic 4 .uint) .uint) (some 268435455),
  ev "sconst: shr arithmetic on int" (bop .shr (ic (-16) .int) (ic 4 .int) .int) (some (-1)),
  ev "sconst: shl count = width" (bop .shl (ic 1 .int) (ic 32 .int) .int) none,
  ev "sconst: shr negative count" (bop .shr (ic 16 .int) (ic (-1) .int) .int) none,
  -- bit operations on negative values (two's complement)
  ev "sconst: bitAnd neg" (bop .bitAnd (ic (-6) .int) (ic 3 .int) .int) (some 2),
  ev "sconst: bitOr neg" (bop .bitOr (ic (-6) .int) (ic 3 .int) .int) (some (-5)),
  ev "sconst: bitXor neg" (bop .bitXor (ic (-6) .int) (ic (-3) .int) .int) (some 7),
  -- unary on unsigned wraps
  ev "sconst: neg uint wraps" (uop .neg (ic 5 .uint) .uint) (some 4294967291),
  ev "sconst: bitNot uint" (uop .bitNot (ic 0 .uint) .uint) (some 4294967295),
  -- comparisons of unsigned values compare magnitudes (both in range)
  ev "sconst: cmp uint magnitudes" (cop .lt (ic 4294967295 .uint) (ic 1 .uint)) (some 0),
  -- conditional picks branches; nested arithmetic
  ev "sconst: cond picks then" (cnd (cop .lt (ic 2 .int) (ic 3 .int))
    (bop .mul (ic 6 .int) (ic 7 .int) .int) (ic 0 .int)) (some 42),
  -- short-circuit: rhs need not be constant
  ev "sconst: logAnd short circuit" (lgAnd (ic 0 .int) (gvar "x")) (some 0),
  -- non-constant operands
  ev "sconst: var not const" (gvar "x") none,
  -- float constant is not an integer constant expression
  ev "sconst: float not int"
    (TExpr.mk (.floatConst { kind := .double, bits := 0 }) (qFloat .double) {}) none,

  -- ### evalStatic?: static data bytes (little-endian)
  st "sconst: static int bytes" (ic 305419896 .int)
    (some [.bytes #[0x78, 0x56, 0x34, 0x12]]),
  st "sconst: static int negative" (ic (-1) .int)
    (some [.bytes #[255, 255, 255, 255]]),
  st "sconst: static llong bytes" (ic (-2) .llong)
    (some [.bytes #[254, 255, 255, 255, 255, 255, 255, 255]]),
  st "sconst: static bool byte" (ic 1 .bool) (some [.bytes #[1]]),
  st "sconst: static enum bytes"
    (TExpr.mk (.intConst 3) (QType.mk (.enum 0) {}) {})
    (some [.bytes #[3, 0, 0, 0]]),
  st "sconst: static float bytes"
    (TExpr.mk (.floatConst { kind := .float, bits := 1069547520 }) (qFloat .float) {})
    (some [.bytes #[0, 0, 192, 63]]),
  -- ### evalStatic?: address constants
  st "sconst: static addr of global"
    (TExpr.mk (.addrOf (gvar "g")) (qPtr (qInt .int)) {})
    (some [.addr "g" 0 8]),
  st "sconst: static addr plus offset"
    (TExpr.mk (.ptrAdd (TExpr.mk (.addrOf (gvar "g")) (qPtr (qInt .int)) {})
        (ic 16 .long) false (some 4) none) (qPtr (qInt .int)) {})
    (some [.addr "g" 64 8]),
  st "sconst: static string decay"
    (cst .arrayDecay (TExpr.mk (.strLit "s0") (QType.mk (.array (qInt .char) (.known 4)) {}) {})
      (qPtr (qInt .char)))
    (some [.addr "s0" 0 8]),
  st "sconst: static function designator"
    (cst .funcDecay (gvar "f") (qPtr (QType.mk (.func (qInt .int) [] false true) {})))
    (some [.addr "f" 0 8]),
  st "sconst: static null pointer"
    (cst .nullToPtr (ic 0 .int) (qPtr (qInt .int)))
    (some [.zero 8]),
  st "sconst: static nonconst rejected" (gvar "x") none
]

def group : Group := { name := "impl-w2-sconst", cases := cases }

end Tests.Unit.Impl.W2_SCONST
