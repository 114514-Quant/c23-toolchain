/-
  Tests.Unit.PPIf — unit test group "ppif". #if expression evaluation vectors (§6.10.2).
  OWNER: see tasks_manifest.json (Wave 1 writes the vectors; Wave 2 implementations must pass them).

  Every case feeds the expression text through `Lex.ppTokenize` and `C23.PP.evalIfValue` /
  `evalIfExpr` — no macros and no `defined`/`__has_*` (the directive layer replaces those before
  evaluation). Signed results are compared as intmax_t (64-bit pattern, unsigned = false),
  unsigned results as uintmax_t (unsigned = true). Error cases (division/remainder by zero,
  signed overflow of `/` or `%`, syntax errors) expect `none`.
-/
import C23.Test.Unit
import C23.PP.IfExpr
import C23.Lex.PPTok

namespace Tests.Unit.PPIf
open C23 C23.Lex C23.PP C23.Test

/-- Evaluate a `#if` expression given as text to its full value (`none` on any error). -/
def val (src : String) : Option PPValue :=
  match Lex.ppTokenize "t.c" src with
  | .ok ts => match evalIfValue ts with
    | .ok v => some v
    | .error _ => none
  | .error _ => none

/-- Signed intmax_t result. -/
def sgn (src : String) (n : Int) : Bool :=
  val src == some { bits := BitVec.ofInt 64 n, unsigned := false }

/-- Unsigned uintmax_t result. -/
def uns (src : String) (n : Nat) : Bool :=
  val src == some { bits := BitVec.ofNat 64 n, unsigned := true }

/-- Evaluate a controlling expression to its truth value (`none` on any error). -/
def ev (src : String) : Option Bool :=
  match Lex.ppTokenize "t.c" src with
  | .ok ts => match evalIfExpr ts with
    | .ok b => some b
    | .error _ => none
  | .error _ => none

def cases : List Case := [
  -- arithmetic in intmax_t, `/` and `%` truncate toward zero
  check "ppif: add" (fun _ => sgn "1 + 2" 3),
  check "ppif: sub" (fun _ => sgn "5 - 2" 3),
  check "ppif: mul" (fun _ => sgn "2 * 3" 6),
  check "ppif: div" (fun _ => sgn "7 / 2" 3),
  check "ppif: mod" (fun _ => sgn "7 % 2" 1),
  check "ppif: div neg lhs" (fun _ => sgn "-7 / 2" (-3)),
  check "ppif: mod neg lhs" (fun _ => sgn "-7 % 2" (-1)),
  check "ppif: div neg rhs" (fun _ => sgn "7 / -2" (-3)),
  check "ppif: mod neg rhs" (fun _ => sgn "7 % -2" 1),
  check "ppif: div both neg" (fun _ => sgn "-7 / -2" 3),
  check "ppif: mod both neg" (fun _ => sgn "-7 % -2" (-1)),
  check "ppif: precedence mul over add" (fun _ => sgn "2 + 3 * 4" 14),
  check "ppif: parens" (fun _ => sgn "(2 + 3) * 4" 20),
  check "ppif: left assoc sub" (fun _ => sgn "10 - 2 - 3" 5),
  check "ppif: left assoc div" (fun _ => sgn "100 / 10 / 5" 2),
  -- shifts (lower precedence than +)
  check "ppif: shift precedence" (fun _ => sgn "1 << 2 + 1" 8),
  check "ppif: shl" (fun _ => sgn "1 << 3" 8),
  check "ppif: shr" (fun _ => sgn "8 >> 2" 2),
  check "ppif: shl 10" (fun _ => sgn "1 << 10" 1024),
  check "ppif: shl 31 fits intmax" (fun _ => sgn "1 << 31" 2147483648),
  check "ppif: shl 62" (fun _ => sgn "1 << 62" 4611686018427387904),
  check "ppif: shr neg arith" (fun _ => sgn "-1 >> 10" (-1)),
  check "ppif: shr neg 2" (fun _ => sgn "-16 >> 2" (-4)),
  check "ppif: shl 63 is INTMAX_MIN" (fun _ => sgn "1 << 63" (-9223372036854775808)),
  -- bitwise
  check "ppif: or" (fun _ => sgn "0xF0 | 0x0F" 255),
  check "ppif: xor" (fun _ => sgn "0xFF ^ 0x0F" 240),
  check "ppif: and" (fun _ => sgn "0xFF & 0x0F" 15),
  check "ppif: bitwise precedence" (fun _ => sgn "1 | 2 ^ 3 & 4" 3),
  check "ppif: and 2" (fun _ => sgn "6 & 3" 2),
  check "ppif: or 2" (fun _ => sgn "6 | 3" 7),
  check "ppif: xor 2" (fun _ => sgn "6 ^ 3" 5),
  check "ppif: complement 0" (fun _ => sgn "~0" (-1)),
  check "ppif: complement 5" (fun _ => sgn "~5" (-6)),
  check "ppif: complement 15" (fun _ => sgn "~0xF" (-16)),
  -- unary
  check "ppif: unary minus nested" (fun _ => sgn "-(-5)" 5),
  check "ppif: unary plus" (fun _ => sgn "+7" 7),
  check "ppif: unary minus precedence" (fun _ => sgn "- 5 + 2" (-3)),
  -- literals
  check "ppif: hex" (fun _ => sgn "0x10" 16),
  check "ppif: octal" (fun _ => sgn "010" 8),
  check "ppif: binary" (fun _ => sgn "0b1010" 10),
  check "ppif: INTMAX_MAX" (fun _ => sgn "9223372036854775807" 9223372036854775807),
  check "ppif: INTMAX_MIN comparison" (fun _ => sgn "(-9223372036854775807 - 1) < 0" 1),
  -- character constants have their int value
  check "ppif: char a" (fun _ => sgn "'a'" 97),
  check "ppif: char newline" (fun _ => sgn "'\\n'" 10),
  check "ppif: char nul" (fun _ => sgn "'\\0'" 0),
  check "ppif: char backslash" (fun _ => sgn "'\\\\'" 92),
  check "ppif: char quote" (fun _ => sgn "'\\''" 39),
  check "ppif: char hex" (fun _ => sgn "'\\x41'" 65),
  check "ppif: char range" (fun _ => sgn "'z' - 'a'" 25),
  check "ppif: char digit" (fun _ => sgn "'0'" 48),
  check "ppif: char equality" (fun _ => sgn "'a' == 'a'" 1),
  -- unsigned contagion (either operand unsigned ⇒ both uintmax_t)
  check "ppif: unsigned add" (fun _ => uns "1u + 2" 3),
  check "ppif: unsigned wrap" (fun _ => uns "0u - 1" 18446744073709551615),
  check "ppif: uintmax max" (fun _ => uns "18446744073709551615u" 18446744073709551615),
  check "ppif: unsigned hex max" (fun _ => uns "0xFFFFFFFFFFFFFFFFu" 18446744073709551615),
  check "ppif: 2^63 unsigned" (fun _ => uns "9223372036854775808u" 9223372036854775808),
  check "ppif: unsigned shift" (fun _ => uns "1u << 31" 2147483648),
  check "ppif: unsigned mod" (fun _ => uns "4u % 3u" 1),
  check "ppif: unsigned div" (fun _ => uns "2u / 3u" 0),
  check "ppif: signed vs unsigned equal" (fun _ => sgn "1u == 1" 1),
  check "ppif: signed compare" (fun _ => sgn "-1 < 0" 1),
  check "ppif: unsigned contagion lt" (fun _ => sgn "-1 < 0u" 0),
  check "ppif: unsigned huge gt 0" (fun _ => sgn "0u - 1 > 0" 1),
  check "ppif: unsigned wrap lt 0" (fun _ => sgn "1u - 2 < 0" 0),
  check "ppif: unsigned wrap lt 1" (fun _ => sgn "1u - 2 < 1" 0),
  check "ppif: unsigned wrap eq" (fun _ => sgn "-1 == 0u" 0),
  check "ppif: signed eq" (fun _ => sgn "-1 == -1" 1),
  check "ppif: unsigned wrap value" (fun _ => uns "-1 + 0u" 18446744073709551615),
  check "ppif: unsigned big gt" (fun _ => sgn "9223372036854775808u > 0" 1),
  -- relational / logical
  check "ppif: lt" (fun _ => sgn "1 < 2" 1),
  check "ppif: le" (fun _ => sgn "2 <= 2" 1),
  check "ppif: gt" (fun _ => sgn "3 > 4" 0),
  check "ppif: ge" (fun _ => sgn "4 >= 4" 1),
  check "ppif: eq" (fun _ => sgn "5 == 5" 1),
  check "ppif: ne" (fun _ => sgn "5 != 5" 0),
  check "ppif: rel eq precedence" (fun _ => sgn "1 < 2 == 1" 1),
  check "ppif: chained rel" (fun _ => sgn "3 > 2 > 1" 0),
  check "ppif: and truthy" (fun _ => sgn "1 && 2" 1),
  check "ppif: and false" (fun _ => sgn "0 && 1" 0),
  check "ppif: or false" (fun _ => sgn "0 || 0" 0),
  check "ppif: or truthy" (fun _ => sgn "2 || 0" 1),
  check "ppif: not 0" (fun _ => sgn "!0" 1),
  check "ppif: not 5" (fun _ => sgn "!5" 0),
  check "ppif: double not" (fun _ => sgn "!!7" 1),
  check "ppif: and or precedence" (fun _ => sgn "1 && 0 || 1" 1),
  -- ternary
  check "ppif: ternary true" (fun _ => sgn "1 ? 2 : 3" 2),
  check "ppif: ternary false" (fun _ => sgn "0 ? 2 : 3" 3),
  check "ppif: ternary nested" (fun _ => sgn "1 ? 0 ? 3 : 4 : 5" 4),
  check "ppif: ternary right assoc" (fun _ => sgn "0 ? 1 : 2 ? 3 : 4" 3),
  check "ppif: ternary in add" (fun _ => sgn "(1 ? 2 : 3) + 1" 3),
  -- identifiers: true = 1, false = 0, others = 0
  check "ppif: true is 1" (fun _ => sgn "true" 1),
  check "ppif: false is 0" (fun _ => sgn "false" 0),
  check "ppif: unknown id is 0" (fun _ => sgn "foo" 0),
  check "ppif: unknown id arith" (fun _ => sgn "foo + 1" 1),
  check "ppif: true plus false" (fun _ => sgn "true + false" 1),
  check "ppif: id eq 0" (fun _ => sgn "bar == 0" 1),
  check "ppif: true and not false" (fun _ => sgn "true && !false" 1),
  -- short circuit: unevaluated side must not raise
  check "ppif: short circuit and" (fun _ => val "0 && 1/0" == some { bits := BitVec.ofInt 64 0, unsigned := false }),
  check "ppif: short circuit or" (fun _ => val "1 || 1/0" == some { bits := BitVec.ofInt 64 1, unsigned := false }),
  check "ppif: short circuit or mod" (fun _ => val "1 || 0%0" == some { bits := BitVec.ofInt 64 1, unsigned := false }),
  check "ppif: short circuit mix" (fun _ => sgn "0 && 1%0 || 1" 1),
  -- errors
  check "ppif: div by zero" (fun _ => val "1/0" == none),
  check "ppif: mod by zero" (fun _ => val "1%0" == none),
  check "ppif: unsigned div by zero" (fun _ => val "1/0u" == none),
  check "ppif: zero div zero" (fun _ => val "0/0" == none),
  check "ppif: INTMAX_MIN div -1" (fun _ => val "(-9223372036854775807 - 1) / -1" == none),
  check "ppif: INTMAX_MIN mod -1" (fun _ => val "(-9223372036854775807 - 1) % -1" == none),
  check "ppif: trailing op" (fun _ => val "1 +" == none),
  check "ppif: unclosed paren" (fun _ => val "(1" == none),
  check "ppif: stray rparen" (fun _ => val ")" == none),
  check "ppif: two numbers" (fun _ => val "1 2" == none),
  check "ppif: lone operator" (fun _ => val "*" == none),
  check "ppif: empty expression" (fun _ => val "" == none),
  -- evalIfExpr boolean path
  check "ppif: bool true" (fun _ => ev "1" == some true),
  check "ppif: bool false" (fun _ => ev "0" == some false),
  check "ppif: bool zero expr" (fun _ => ev "2 - 2" == some false),
  check "ppif: bool or" (fun _ => ev "0 || 1" == some true),
  check "ppif: bool compare" (fun _ => ev "3 > 2" == some true),
  check "ppif: bool identifier" (fun _ => ev "foo" == some false),
  check "ppif: bool id eq zero" (fun _ => ev "bar == 0" == some true),
  check "ppif: bool true keyword" (fun _ => ev "true" == some true),
  check "ppif: bool false keyword" (fun _ => ev "false" == some false)
]

def group : Group := { name := "ppif", cases := cases }

end Tests.Unit.PPIf
