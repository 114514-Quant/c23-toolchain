/-
  C23.Lex.Literal.Round — exact rounding of a FloatConst (mant * base^exp, base 10 or 2) to
  IEEE-754 binary32 / binary64 and x87 80-bit extended precision.

  The value is kept as an exact rational num/den (Nat is arbitrary precision); rounding is
  round-to-nearest, ties-to-even. Overflow yields the +inf pattern of the target format,
  underflow yields +0. Subnormals are exact multiples of the smallest quantum.

  OWNER: task W2-LIT.
-/
import C23.Core.Token

namespace C23.Lex.Literal.Round

/-- The exact value `f.mant * base^f.exp` as a positive rational (num, den). -/
def toRat (f : FloatConst) : Nat × Nat :=
  let base := if f.base2 then 2 else 10
  if f.exp ≥ 0 then (f.mant * base ^ f.exp.toNat, 1)
  else (f.mant, base ^ (-f.exp).toNat)

/-- floor(log2(num/den)) for num > 0, den > 0.
    For a ≥ b the answer is log2 a - log2 b or one less; we shift num up when num < den so the
    integer comparison `num' ≥ den <<< cand` decides. -/
def floorLog2 (num den : Nat) : Int :=
  let k := if num ≥ den then 0 else den.log2 + 1
  let num' := num <<< k
  let cand := num'.log2 - den.log2
  if num' ≥ (den <<< cand) then (cand : Int) - k else (cand : Int) - k - 1

/-- Round a/b to the nearest integer, ties to even (a ≥ 0, b > 0). -/
def roundHalfEven (a b : Nat) : Nat :=
  let q := a / b
  let r2 := (a % b) * 2
  if r2 < b then q else if r2 > b then q + 1 else if q % 2 == 0 then q else q + 1

/-- Outcome of rounding to a binary format. -/
inductive Res where
  /-- Overflowed the finite range: +inf. -/
  | inf
  /-- Rounded to zero (or was zero): +0. -/
  | zero
  /-- Normal number: `q` is the p-bit significand INCLUDING the hidden/integer bit,
      `e2` its true binary exponent (value = q * 2^(e2 - (p-1))). -/
  | normal (q : Nat) (e2 : Int)
  /-- Subnormal: value = q * 2^(emin - (p-1)) with q < 2^(p-1); exponent field is 0. -/
  | subnormal (q : Nat)

/-- Round `f` to precision p, normal exponent range [emin, emax] (true, unbiased exponents). -/
def roundGen (p : Nat) (emin emax : Int) (f : FloatConst) : Res :=
  if f.mant == 0 then .zero
  else
    let (num, den) := toRat f
    let n := floorLog2 num den
    -- The ulp of the result: p significant bits at binade n, or the subnormal quantum.
    let ue := if n - (p - 1 : Int) ≥ emin - (p - 1 : Int) then n - (p - 1 : Int) else emin - (p - 1 : Int)
    -- v / 2^ue as an exact fraction a/b.
    let (a, b) := if ue ≥ 0 then (num, den * 2 ^ ue.toNat) else (num * 2 ^ (-ue).toNat, den)
    let q := roundHalfEven a b
    if q == 0 then .zero
    else
      let bl := q.log2 + 1
      if bl == p + 1 then
        -- rounded up to exactly 2^p: renormalise to significand 2^(p-1), exponent +1.
        let e2 := ue + 1 + (p - 1 : Int)
        if e2 > emax then .inf else .normal (q / 2) e2
      else
        let e2 := ue + (bl : Int) - 1
        if e2 > emax then .inf
        else if e2 ≥ emin then .normal q e2
        else .subnormal q

end C23.Lex.Literal.Round
