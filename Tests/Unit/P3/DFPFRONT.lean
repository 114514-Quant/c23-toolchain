/-
  Tests.Unit.P3.DFPFRONT — unit tests of task PH3-DFP-FRONT (U3/D1: `_Decimal32/64/128` in the
  front end, conversions, constants and the psABI; group "p3-dfp-front", ELEC-500, FIX-P2-MAN99).
  Covers: type predicates and layout (§6.2.5p13), conversion rank (§6.3.1.8), the decimal
  usual arithmetic conversions (`usualArithDec?`), literal recognition and BID encoding
  (`C23.Lex.Literal.Decimal`), compile-time folding (`evalDecBits?`) and the psABI layout
  (`aggInfoOf`: `_Decimal128` = SSE+SSEUP, one XMM register).
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.P3.DFPFRONT
open C23 C23.Test C23.Sema C23.TAST C23.IR C23.Lex.Literal.Decimal

/-! ## Helpers -/

private def qDec (k : DecKind) : QType := QType.mk (.decimal k) {}
private def qInt (k : IntKind) : QType := QType.mk (.int k) {}

/-- A decimal constant expression of kind `k` with BID pattern `bits`. -/
private def dE (k : DecKind) (bits : Nat) : TExpr :=
  TExpr.mk (.decConst k bits) (qDec k) {}

/-- An integer constant expression. -/
private def iE (v : Int) : TExpr :=
  TExpr.mk (.intConst v) (qInt .int) {}

/-- `int → decimal` conversion of an integer constant. -/
private def i2d (k : DecKind) (v : Int) : TExpr :=
  TExpr.mk (.cast .intToFloat (iE v)) (qDec k) {}

/-- Unary minus on a decimal expression. -/
private def dNeg (e : TExpr) : TExpr :=
  TExpr.mk (.unary .neg e) e.ty {}

/-- `decimal` → `decimal` width conversion. -/
private def d2d (k' : DecKind) (e : TExpr) : TExpr :=
  TExpr.mk (.cast .floatToFloat e) (qDec k') {}

/-- Binary decimal arithmetic. -/
private def dBin (op : TAST.BinOp) (a b : TExpr) : TExpr :=
  TExpr.mk (.binary op a b) a.ty {}

/-- Lex a decimal floating constant token. -/
private def lex (t : String) : Option DecConst := lexDecFloat t

/-- Bits of a lexed decimal floating constant token. -/
private def bits (t : String) : Option Nat := (lexDecFloat t).map (·.bits)

/-- Compile-time folded BID bits of a decimal expression. -/
private def decBits (e : TExpr) : Option Nat := evalDecBits? e

def cases : List Case := [
  -- ### type predicates (§6.2.5p13)
  check "p3-dfp-front: isDecimal d32/d64/d128" (fun _ =>
    CType.isDecimal (.decimal .d32) && CType.isDecimal (.decimal .d64) && CType.isDecimal (.decimal .d128)),
  check "p3-dfp-front: isDecimal false for double" (fun _ =>
    !CType.isDecimal (.float .double)),
  check "decimal is NOT standard floating" (fun _ =>
    !CType.isFloating (.decimal .d64)),
  check "decimal is arithmetic" (fun _ =>
    CType.isArithmetic (.decimal .d128)),
  check "decimal is scalar" (fun _ =>
    CType.isScalar (.decimal .d32)),

  -- ### layout (psABI: _Decimal32/64/128 = 4/8/16 bytes)
  check "sizeof _Decimal32 = 4" (fun _ => DecKind.d32.size == 4),
  check "sizeof _Decimal64 = 8" (fun _ => DecKind.d64.size == 8),
  check "sizeof _Decimal128 = 16" (fun _ => DecKind.d128.size == 16),
  check "align == size for all decimal widths" (fun _ =>
    DecKind.d32.align == 4 && DecKind.d64.align == 8 && DecKind.d128.align == 16),

  -- ### usual arithmetic conversions (§6.3.1.8 via usualArithDec?)
  check "UAC d32+d64 → d64" (fun _ =>
    usualArithDec? (.decimal .d32) (.decimal .d64) == some (.decimal .d64)),
  check "UAC d64+d32 → d64" (fun _ =>
    usualArithDec? (.decimal .d64) (.decimal .d32) == some (.decimal .d64)),
  check "UAC d32+d128 → d128" (fun _ =>
    usualArithDec? (.decimal .d32) (.decimal .d128) == some (.decimal .d128)),
  check "UAC d64+d64 → d64" (fun _ =>
    usualArithDec? (.decimal .d64) (.decimal .d64) == some (.decimal .d64)),
  check "UAC d64+int → d64" (fun _ =>
    usualArithDec? (.decimal .d64) (.int .int) == some (.decimal .d64)),
  check "UAC int+d32 → d32" (fun _ =>
    usualArithDec? (.int .long) (.decimal .d32) == some (.decimal .d32)),
  check "UAC d64+double is a constraint violation" (fun _ =>
    usualArithDec? (.decimal .d64) (.float .double) == none),
  check "UAC d32+float _Complex is a constraint violation" (fun _ =>
    usualArithDec? (.decimal .d32) (.complex .float) == none),

  -- ### decimal literal recognition and BID encoding (verified against GCC 13 BID)
  eq "1.5dd encodes 0x31A000000000000F" (fun _ => bits "1.5dd") (some 0x31A000000000000F),
  eq "1.0df encodes 0x3200000A" (fun _ => bits "1.0df") (some 0x3200000A),
  eq "4.0dd keeps the written scale (40e-1)" (fun _ => bits "4.0dd") (some 0x31A0000000000028),
  eq "1.0dl encodes the canonical 128-bit 1.0" (fun _ => bits "1.0dl")
    (some 0x303E000000000000000000000000000A),
  eq "2.0dl encodes lo=0x14 hi=0x303E…" (fun _ => bits "2.0dl")
    (some 0x303E0000000000000000000000000014),
  eq "1.5df encodes 0x3200000F" (fun _ => bits "1.5df") (some 0x3200000F),
  eq "uppercase suffixes accepted" (fun _ => bits "1.5DD" == bits "1.5dd" && bits "1.5DF" == bits "1.5df") true,
  check "mixed-case suffix rejected" (fun _ => (lex "1.5Df").isNone),
  check "plain 1.5 is not a decimal constant" (fun _ => (lex "1.5").isNone),
  eq "1.5dd is exact" (fun _ => (lex "1.5dd").map (·.inexact)) (some false),
  eq "17-digit d64 literal is inexact" (fun _ => (lex "1.00000000000000001dd").map (·.inexact)) (some true),
  eq "_Decimal32 overflow at 1e97df" (fun _ => (lex "1e97df").map (·.overflow)) (some true),

  -- ### decimal negation is a sign-bit flip (exact, signed zeros included)
  eq "negate flips the sign bit" (fun _ => negate .dd 0x31A000000000000F) 0xB1A000000000000F,
  eq "negate is an involution" (fun _ => negate .dd (negate .dd 0x31A0000000000014)) 0x31A0000000000014,

  -- ### compile-time folding (evalDecBits?): same bits as the runtime helpers
  eq "fold: -1.5dd" (fun _ => decBits (dNeg (dE .d64 0x31A000000000000F))) (some 0xB1A000000000000F),
  eq "1.5dd + 2.5dd folds to 40e-1" (fun _ =>
    decBits (dBin .add (dE .d64 0x31A000000000000F) (dE .d64 0x31A0000000000019))) (some 0x31A0000000000028),
  eq "1.5dd * 2.0dd folds to 300e-2" (fun _ =>
    decBits (dBin .mul (dE .d64 0x31A000000000000F) (dE .d64 0x31A0000000000014))) (some 0x318000000000012C),
  eq "3.0dd / 2.0dd folds to 1.5dd" (fun _ =>
    decBits (dBin .div (dE .d64 0x31A000000000001E) (dE .d64 0x31A0000000000014)) == some 0x31A000000000000F) true,
  eq "int literal 5 converts to 5e0dd" (fun _ => decBits (i2d .d64 5)) (some 0x31C0000000000005),
  eq "d64 → d32 width conversion keeps the value" (fun _ =>
    decBits (d2d .d32 (dE .d64 0x31A000000000000F)) == bits "1.5df") true,

  -- ### psABI layout (FIX-P2-MAN99): _Decimal128 = SSE+SSEUP, one XMM register
  check "aggInfo _Decimal32: one f32 leaf" (fun _ =>
    let i := aggInfoOfX #[] (.decimal .d32)
    i.size == 4 && i.scalars == [(0, .f32)] && !i.sse128),
  check "aggInfo _Decimal64: one f64 leaf" (fun _ =>
    let i := aggInfoOfX #[] (.decimal .d64)
    i.size == 8 && i.scalars == [(0, .f64)] && !i.sse128),
  check "aggInfo _Decimal128: 16 bytes, two f64 leaves, sse128" (fun _ =>
    let i := aggInfoOfX #[] (.decimal .d128)
    i.size == 16 && i.align == 16 && i.scalars == [(0, .f64), (8, .f64)] && i.sse128)
]

def group : Group := { name := "p3-dfp-front", cases := cases }

end Tests.Unit.P3.DFPFRONT
