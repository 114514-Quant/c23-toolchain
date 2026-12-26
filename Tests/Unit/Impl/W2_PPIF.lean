/-
  Tests.Unit.Impl.W2_PPIF — implementer-owned unit tests of task W2-PPIF (group "impl-w2-ppif").
  Focused tests of the `#if` constant-expression evaluator: `ppBinOp` semantics (division/remainder
  by zero, signed overflow of `/`/`%`, unsigned contagion, wraparound, shift clamping, comparison
  results) and end-to-end evaluation through the tokenizer/parser.
-/
import C23
import C23.Test.Unit
import C23.PP.IfExpr
import C23.Lex.PPTok

namespace Tests.Unit.Impl.W2_PPIF
open C23 C23.Lex C23.PP C23.Test

/-- Signed intmax_t value. -/
def sv (n : Int) : PPValue := ⟨BitVec.ofInt 64 n, false⟩

/-- Unsigned uintmax_t value. -/
def uv (n : Nat) : PPValue := ⟨BitVec.ofNat 64 n, true⟩

/-- Evaluate a `#if` expression given as text to its full value (`none` on any error). -/
def val (src : String) : Option PPValue :=
  match Lex.ppTokenize "t.c" src with
  | .ok ts => match evalIfValue ts with
    | .ok v => some v
    | .error _ => none
  | .error _ => none

/-- Evaluate a controlling expression to its truth value (`none` on any error). -/
def ev (src : String) : Option Bool :=
  match Lex.ppTokenize "t.c" src with
  | .ok ts => match evalIfExpr ts with
    | .ok b => some b
    | .error _ => none
  | .error _ => none

def uintmax : Nat := 18446744073709551615

def group : Group := { name := "impl-w2-ppif", cases := cases }
where
  cases : List Case := [
    -- ppBinOp: division / remainder by zero is an error
    check "impl-ppif: div by zero" (fun _ => ppBinOp .div (sv 7) (sv 0) == none),
    check "impl-ppif: mod by zero" (fun _ => ppBinOp .mod (sv 7) (sv 0) == none),
    check "impl-ppif: udiv by zero" (fun _ => ppBinOp .div (uv 7) (uv 0) == none),
    -- ppBinOp: signed overflow of / and % (INTMIN / -1) is an error
    check "impl-ppif: div overflow" (fun _ => ppBinOp .div (sv (-9223372036854775808)) (sv (-1)) == none),
    check "impl mod overflow" (fun _ => ppBinOp .mod (sv (-9223372036854775808)) (sv (-1)) == none),
    -- ppBinOp: unsigned contagion and wraparound
    check "impl-ppif: uadd wrap" (fun _ => ppBinOp .add (uv uintmax) (uv 1) == some (uv 0)),
    check "impl-ppif: usub wrap" (fun _ => ppBinOp .sub (uv 0) (uv 1) == some (uv uintmax)),
    check "impl-ppif: umul wrap" (fun _ => ppBinOp .mul (uv (uintmax / 2 + 1)) (uv 2) == some (uv 0)),
    check "impl-ppif: udiv" (fun _ => ppBinOp .div (uv uintmax) (uv 3) == some (uv (uintmax / 3))),
    -- signed wraparound is defined two's-complement behaviour (no error)
    check "impl-ppif: sadd wrap" (fun _ => ppBinOp .add (sv 9223372036854775807) (sv 1) == some (sv (-9223372036854775808))),
    check "impl-ppif: smul wrap" (fun _ => ppBinOp .mul (sv 3037000500) (sv 3037000500) == some (sv 9223372037000250000)),
    -- comparisons
    check "impl-ppif: signed lt" (fun _ => ppBinOp .lt (sv (-1)) (sv 0) == some (sv 1)),
    check "impl-ppif: unsigned contagion lt" (fun _ => ppBinOp .lt (sv (-1)) (uv 0) == some (sv 0)),
    check "impl-ppif: eq unsigned" (fun _ => ppBinOp .eq (uv uintmax) (sv (-1)) == some (sv 1)),
    check "impl-ppif: logical and" (fun _ => ppBinOp .logAnd (sv 0) (sv 5) == some (sv 0)),
    check "impl-ppif: logical or" (fun _ => ppBinOp .logOr (sv 0) (sv 5) == some (sv 1)),
    -- comparisons and logical operators yield a signed result
    check "impl-ppif: cmp signed result" (fun _ => (ppBinOp .lt (uv 1) (uv 2)).map (·.unsigned) == some false),
    -- shift clamping: a count ≥ 64 is not UB here but folds to 0 (GCC constant folding)
    check "impl-ppif: shl clamp" (fun _ => ppBinOp .shl (sv 1) (sv 64) == some (sv 0)),
    check "impl-ppif: shr clamp" (fun _ => ppBinOp .shr (sv (-1)) (sv 64) == some (sv (-1))),
    -- parser: parseIntConst bases, suffixes, digit separators
    check "impl-ppif: const hex" (fun _ => parseIntConst "0x10" == some (sv 16)),
    check "impl-ppif: const unsigned suffix" (fun _ => parseIntConst "1u" == some (uv 1)),
    check "impl-ppif: const decimal above intmax is unsigned" (fun _ => parseIntConst "9223372036854775808" == some (uv 9223372036854775808)),
    check "impl-ppif: const digit separators" (fun _ => parseIntConst "1'000" == some (sv 1000)),
    check "impl-ppif: const wb suffix" (fun _ => parseIntConst "2wb" == some (sv 2)),
    check "impl-ppif: const too large wraps" (fun _ => parseIntConst "18446744073709551616" == some (uv 0)),
    -- end-to-end through the tokenizer
    check "impl-ppif: conditional" (fun _ => val "1 ? 2 : 3" == some (sv 2)),
    check "impl-ppif: conditional false" (fun _ => val "0 ? 2 : 3" == some (sv 3)),
    check "impl-ppif: precedence" (fun _ => val "1 && 0 || 1" == some (sv 1)),
    check "impl-ppif: true keyword" (fun _ => val "true == 1" == some (sv 1)),
    check "impl-ppif: false keyword" (fun _ => val "false == 0" == some (sv 1)),
    check "impl-ppif: bases" (fun _ => val "0x10 + 010 + 0b11" == some (sv 27)),
    check "impl-ppif: char const" (fun _ => val "'\\x41' * 2" == some (sv 130)),
    check "impl-ppif: div zero error" (fun _ => val "1 / 0" == none),
    check "impl-ppif: syntax error" (fun _ => val "1 +" == none),
    check "impl-ppif: ev true" (fun _ => ev "1 < 2" == some true),
    check "impl-ppif: ev false" (fun _ => ev "2 < 1" == some false)
  ]

end Tests.Unit.Impl.W2_PPIF
