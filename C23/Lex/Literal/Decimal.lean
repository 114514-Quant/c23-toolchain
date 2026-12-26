import C23.Core.Types

/-
C23/Lex/Literal/Decimal.lean

Decimal floating constants (C23 6.4.4.2): recognition of the `df`/`dd`/`dl`
suffix spellings, exact decimal parsing, one round-to-nearest-even, and
IEEE 754-2008 binary-integer-decimal (BID) encoding for `_Decimal32`,
`_Decimal64` and `_Decimal128`.

Everything here is pure exact integer arithmetic: coefficients are `Nat`,
decimal exponents are `Int`, and the only powers of ten ever formed are
bounded by the literal's own digit count or by the format's precision.
The BID layout mirrors the C runtime in `libc/src/dfp/dfp_common.c`
(GCC x86-64 libbid), so the patterns produced here are bit-identical to
the object representations GCC emits for the same literals.
-/

namespace C23.Lex.Literal.Decimal

/-! ## The three decimal interchange formats -/

/-- The three C23 decimal floating types. -/
inductive Fmt where
  /-- `_Decimal32`, suffix `df`/`DF`. -/
  | df
  /-- `_Decimal64`, suffix `dd`/`DD`. -/
  | dd
  /-- `_Decimal128`, suffix `dl`/`DL`. -/
  | dl

/-- Storage width in bits. -/
def Fmt.width : Fmt → Nat
  | .df => 32
  | .dd => 64
  | .dl => 128

/-- Precision `p`: significant digits carried by the format. -/
def Fmt.prec : Fmt → Nat
  | .df => 7
  | .dd => 16
  | .dl => 34

/-- Exponent bias. -/
def Fmt.bias : Fmt → Nat
  | .df => 101
  | .dd => 384 + 14
  | .dl => 6144 + 32

/-- Largest adjusted exponent (IEEE 754 `emax`). -/
def Fmt.emax : Fmt → Nat
  | .df => 96
  | .dd => 384
  | .dl => 6144

/-- Width of the exponent field, including its two marker bits. -/
def Fmt.ebits : Fmt → Nat
  | .df => 8
  | .dd => 10
  | .dl => 14

/-- Bit position of the exponent field of a zero (the small encoding is
    `E <<< shift + m`, so this is also where the coefficient field ends). -/
def Fmt.shift : Fmt → Nat
  | .df => 23
  | .dd => 53
  | .dl => 113

/-- Largest quantum exponent of the format. -/
def Fmt.top : Fmt → Nat := fun f => f.emax - (f.prec - 1)

/-- The implicit leading bit of the large-coefficient encoding. -/
def Fmt.implicit : Fmt → Nat := fun f => 2 ^ f.shift

/-! ## Encoding -/

/-- Number of decimal digits of a natural number. -/
def ndig (n : Nat) : Nat := (Nat.toDigits 10 n).length

/-- The sign bit of a full-width pattern. -/
def signBit (f : Fmt) (sign : Bool) : Nat :=
  if sign then 2 ^ (f.width - 1) else 0

/-- BID pattern of an infinity (the overflow result). -/
def packInf (f : Fmt) (sign : Bool) : Nat :=
  signBit f sign |||
    (if f.width = 32 then (0x78000000 : Nat)
     else if f.width = 64 then (0x7800000000000000 : Nat)
     else (0x78000000000000000000000000000000 : Nat))

/-- BID pattern of a zero with quantum exponent `e`, clamped to the
    format's exponent range. -/
def packZero (f : Fmt) (sign : Bool) (e : Int) : Nat :=
  let e := min (max e (-(f.bias : Int))) (f.top : Int)
  signBit f sign ||| (((e + (f.bias : Int)).toNat) <<< f.shift)

/-- Scale a canonical coefficient/exponent pair until the exponent field
    fits the small encoding: its top two bits must not read `11`, which
    marks the large encoding.  Mirrors the runtime's scaling loop. -/
def scaleStep (f : Fmt) : Nat → Nat → Int → (Nat × Int)
  | 0, m, e => (m, e)
  | fuel+1, m, e =>
      if (e + (f.bias : Int)) ≥ (((3 <<< (f.ebits - 2) : Nat) : Int)) ∧
          m < 10 ^ (f.prec - 1) then
        scaleStep f fuel (m * 10) (e - 1)
      else (m, e)

/-- Pack a canonical coefficient `m` (0 = zero, else `10^(p-1) ≤ m < 10^p`)
    with quantum exponent `e` into the BID pattern.  Coefficients that
    reach the implicit-bit threshold use the large encoding, exactly as
    the runtime's `dfp_pack*` does. -/
def pack (f : Fmt) (sign : Bool) (m : Nat) (e : Int) : Nat :=
  let (m, e) := scaleStep f (f.prec + 1) m e
  let E := (e + (f.bias : Int)).toNat
  match f with
  | .df =>
      if m < (1 <<< 23) then
        signBit f sign ||| ((E <<< 23) ||| m)
      else
        signBit f sign ||| ((0x60000000 : Nat) ||| ((E <<< 21) ||| (m - (1 <<< 23))))
  | .dd =>
      if m < (1 <<< 53) then
        signBit f sign ||| ((E <<< 53) ||| m)
      else
        signBit f sign ||| ((3 <<< 61) ||| ((E <<< 51) ||| (m - (2 ^ 53))))
  | .dl =>
      if m < (2 ^ 113) then
        signBit f sign ||| ((E <<< 113) ||| m)
      else
        -- Unreachable for real coefficients (`10^34 < 2^113`), kept for
        -- symmetry with the runtime's large-coefficient path.
        signBit f sign ||| ((3 <<< 125) ||| ((E <<< 111) ||| (m - (2 ^ 113))))

/-! ## Rounding -/

/-- A BID pattern plus the IEEE 754 condition flags raised by rounding. -/
structure Encoded where
  /-- Full-width bit pattern (for `_Decimal128` all 128 bits). -/
  bits : Nat
  /-- The rounded value differs from the literal's exact value. -/
  inexact : Bool
  /-- The value is tiny and inexact (IEEE underflow). -/
  underflow : Bool
  /-- The value exceeds the largest finite number: `bits` is an infinity. -/
  overflow : Bool

/-- Round `sign · coeff · 10^exp` to format `f` with one
    round-to-nearest-even and encode.  A power of ten is only formed when
    its exponent is bounded by the coefficient's own digit count, so an
    external exponent like `-999999999` can never make the compiler
    compute `10^k` for huge `k`. -/
def roundCoeff (f : Fmt) (sign : Bool) (coeff : Nat) (exp : Int) : Encoded :=
  if coeff = 0 then
    ⟨packZero f sign exp, false, false, false⟩
  else
    let adj := exp + (ndig coeff : Int) - 1
    if adj - ((f.prec : Int) - 1) > (f.emax : Int) then
      ⟨packInf f sign, true, false, true⟩
    else
      let p := f.prec
      let emin := -(f.bias : Int)
      let et := max exp (max (adj - ((p : Int) - 1)) emin)
      let (q, et, inx) :=
        if et - exp > (ndig coeff : Int) then
          -- 10^k would dwarf the coefficient: the value rounds to zero.
          (0, et, true)
        else if et > exp then
          let pk := 10 ^ (et - exp).toNat
          let rem := coeff % pk
          let q0 := coeff / pk
          let half := pk / 2
          if rem > half ∨ (rem = half ∧ q0 % 2 = 1) then
            let q1 := q0 + 1
            if q1 = 10 ^ p then (10 ^ (p - 1), et + 1, true) else (q1, et, true)
          else (q0, et, rem != 0)
        else (coeff, et, false)
      if q = 0 then
        ⟨packZero f sign et, true, true, false⟩
      else
        let adj2 := et + (ndig q : Int) - 1
        if adj2 > (f.emax : Int) then
          ⟨packInf f sign, true, false, true⟩
        else
          ⟨pack f sign q et, inx,
            if inx ∧ adj2 < 1 - (f.emax : Int) then true else false, false⟩

/-! ## Lexical recognition -/

private structure Body where
  coeff : Nat
  frac : Nat
  exp : Int

private def digVal (c : Char) : Nat := c.toNat - '0'.toNat

/-- Scan a run of decimal digits, allowing `'` separators between digits
    only.  Returns the digits' value, their count and the unconsumed
    input; `none` on a misplaced separator. -/
private def scanDigits (cs : List Char) (val n : Nat) (prev : Bool) :
    Option (Nat × Nat × List Char) :=
  match cs with
  | [] => some (val, n, [])
  | c :: rest =>
      if c.isDigit then scanDigits rest (10 * val + digVal c) (n + 1) true
      else if c == '\'' then
        if !prev then none
        else
          match rest with
          | d :: rest2 =>
              if d.isDigit then scanDigits rest2 (10 * val + digVal d) (n + 1) true
              else none
          | [] => none
      else some (val, n, c :: rest)
termination_by cs

/-- Parse the exponent tail after `e`/`E`: an optional sign and a
    nonempty digit run that must exhaust the input. -/
private def expTail (sgn : Int) (cs : List Char) (co fr : Nat) : Option Body :=
  match cs with
  | '+' :: rest => expTail 1 rest co fr
  | '-' :: rest => expTail (-1) rest co fr
  | _ =>
      match scanDigits cs 0 0 false with
      | some (v, n, []) => if n = 0 then none else some ⟨co, fr, sgn * (v : Int)⟩
      | _ => none
termination_by cs

/-- Parse a decimal digit sequence: digits with an optional period and an
    optional exponent.  Either a period or an exponent is mandatory. -/
private def parseBody (ts : List Char) : Option Body :=
  match scanDigits ts 0 0 false with
  | none => none
  | some (iv, inn, rest) =>
      match rest with
      | '.' :: rest2 =>
          match scanDigits rest2 0 0 false with
          | some (fv, fn, rest3) =>
              if inn + fn = 0 then none
              else
                let co := iv * 10 ^ fn + fv
                match rest3 with
                | [] => some ⟨co, fn, 0⟩
                | 'e' :: rest4 => expTail 1 rest4 co fn
                | 'E' :: rest4 => expTail 1 rest4 co fn
                | _ => none
          | none => none
      | _ =>
          -- No period: an exponent part is mandatory.
          match rest with
          | 'e' :: rest4 => expTail 1 rest4 iv 0
          | 'E' :: rest4 => expTail 1 rest4 iv 0
          | _ => none

/-- The two-letter decimal suffix.  `some none` = a mixed-case spelling
    (always illegal); `some (some f)` = a legal suffix for format `f`. -/
private def suffixFmt (cs : List Char) : Option (Option Fmt) :=
  match cs with
  | [c1, c2] =>
      if c1 == 'd' && c2 == 'f' then some (some .df)
      else if c1 == 'D' && c2 == 'F' then some (some .df)
      else if c1 == 'd' && c2 == 'd' then some (some .dd)
      else if c1 == 'D' && c2 == 'D' then some (some .dd)
      else if c1 == 'd' && c2 == 'l' then some (some .dl)
      else if c1 == 'D' && c2 == 'L' then some (some .dl)
      else if (c1 == 'd' || c1 == 'D') &&
          (c2 == 'f' || c2 == 'F' || c2 == 'd' || c2 == 'D' ||
           c2 == 'l' || c2 == 'L') then
        some none
      else none
  | _ => none

/-- What the lexer learns about one pp-number token. -/
inductive DecFloat where
  /-- Not a decimal floating constant (other literal rules apply). -/
  | notDec
  /-- Looks like one but is malformed: bad `'` separator, mixed-case
      suffix, no period and no exponent, trailing junk, ... -/
  | invalid
  /-- A valid decimal floating constant: format, raw coefficient as
      written (separators removed) and decimal exponent, so the value is
      `coeff · 10^exp`. -/
  | ok (fmt : Fmt) (coeff : Nat) (exp : Int)

/-- Recognise a decimal floating constant token. -/
def recognize (tok : String) : DecFloat :=
  let cs := tok.data
  if cs.length < 3 then .notDec
  else
    match suffixFmt (cs.drop (cs.length - 2)) with
    | none => .notDec
    | some none => .invalid
    | some (some f) =>
        match parseBody (cs.take (cs.length - 2)) with
        | some b => .ok f b.coeff (b.exp - b.frac)
        | none => .invalid

/-- A fully encoded decimal floating constant, as the lexer consumes it. -/
structure DecConst where
  fmt : Fmt
  /-- Raw coefficient as written (separators removed). -/
  coeff : Nat
  /-- Decimal exponent: the value is `coeff · 10^exp`. -/
  exp : Int
  /-- BID pattern after one round-to-nearest-even. -/
  bits : Nat
  inexact : Bool
  underflow : Bool
  overflow : Bool

/-- Recognise and encode a decimal floating constant token; `none` when
    the token is not a decimal floating constant or is malformed (see
    `recognize`). -/
def lexDecFloat (tok : String) : Option DecConst :=
  match recognize tok with
  | .ok f c e =>
      let r := roundCoeff f false c e
      some ⟨f, c, e, r.bits, r.inexact, r.underflow, r.overflow⟩
  | _ => none

/-- Flip the sign bit of a pattern (decimal negation is exact, signed
    zeros included). -/
def negate (f : Fmt) (bits : Nat) : Nat := bits ^^^ (2 ^ (f.width - 1))


/-! ## Decoding and exact compile-time arithmetic

Static initializers of decimal floating type must be constant expressions, so
the compiler evaluates decimal arithmetic itself: decode the BID operands back
to sign/coefficient/exponent, do the operation exactly on `Nat` coefficients
and round once with `roundCoeff`.  This mirrors what the runtime does at
execution time, so a folded initializer and the same expression at run time
produce the same bits.
-/

/-- The format of a compiler decimal type kind. -/
def fmtOfKind : DecKind → Fmt
  | .d32 => .df
  | .d64 => .dd
  | .d128 => .dl

/-- Decode a BID pattern into `(sign, coefficient, quantum exponent)`.  Special
    values (infinities, NaNs) decode as coefficient `0` with the sign kept —
    compile-time arithmetic never produces them from finite operands. -/
def decode (f : Fmt) (bits : Nat) : Nat × Nat × Int :=
  let sign := (bits >>> (f.width - 1)) % 2
  let top5 := (bits >>> (f.width - 6)) % 32
  if top5 ≥ 30 then
    (sign, 0, 0)
  else if (bits >>> (f.width - 3)) % 4 = 3 then
    -- large encoding: the coefficient carries an implicit leading 1
    let e : Int := (((bits >>> (f.shift - 2)) % (2 ^ f.ebits : Nat) : Nat) : Int) - (f.bias : Int)
    (sign, (bits % (2 ^ f.shift)) + 2 ^ f.shift, e)
  else
    let e : Int := (((bits >>> f.shift) % (2 ^ f.ebits : Nat) : Nat) : Int) - (f.bias : Int)
    (sign, bits % (2 ^ f.shift), e)

/-- The exact value `sign · coeff · 10^exp` rounded and encoded in `f`. -/
def encVal (f : Fmt) (sign : Bool) (coeff : Nat) (exp : Int) : Encoded :=
  roundCoeff f sign coeff exp

/-- Exact sum of two finite decimal values (signs may differ: this is also the
    subtraction path), rounded once to `f`. -/
def addVal (f : Fmt) (s1 : Bool) (m1 : Nat) (e1 : Int) (s2 : Bool) (m2 : Nat) (e2 : Int) : Encoded :=
  if m1 = 0 then roundCoeff f s2 m2 e2
  else if m2 = 0 then roundCoeff f s1 m1 e1
  else
    -- align both coefficients at the smaller quantum exponent
    let d := e1 - e2
    let (sa, ma, ea, sb, mb, eb) :=
      if d ≥ 0 then (s1, m1 * 10 ^ d.toNat, e1, s2, m2, e2)
      else (s1, m1, e1, s2, m2 * 10 ^ (-d).toNat, e2)
    let ea' := min ea eb
    if sa == sb then
      roundCoeff f sa (ma + mb) ea'
    else if ma ≥ mb then
      roundCoeff f sa (ma - mb) ea'
    else
      roundCoeff f sb (mb - ma) ea'

/-- Exact product of two finite decimal values, rounded once to `f`. -/
def mulVal (f : Fmt) (s1 : Bool) (m1 : Nat) (e1 : Int) (s2 : Bool) (m2 : Nat) (e2 : Int) : Encoded :=
  roundCoeff f (s1 != s2) (m1 * m2) (e1 + e2)

/-- Strip trailing zeros of `q · 10^e`, raising `e`, while `e < ideal` and
    `e < top` — the runtime's exact-quotient normalization (div_core).  The
    fuel bounds the loop by the coefficient's digit count. -/
private def stripToward (fuel : Nat) (q : Nat) (e : Int) (top : Int) (ideal : Int) :
    Nat × Int :=
  match fuel with
  | 0 => (q, e)
  | .succ fu =>
    if q > 0 && q % 10 = 0 && e < ideal && e < top then
      stripToward fu (q / 10) (e + 1) top ideal
    else (q, e)

/-- Exact quotient of two finite decimal values, rounded once to `f`: the
    quotient is formed with two guard digits and rounded to the format's
    precision (round-to-nearest-even, as `roundCoeff` does); an exact
    quotient keeps its trailing zeros stripped toward the ideal exponent. -/
def divVal (f : Fmt) (s1 : Bool) (m1 : Nat) (e1 : Int) (s2 : Bool) (m2 : Nat) (e2 : Int) : Encoded :=
  if m1 = 0 then roundCoeff f s1 0 (e1 - e2)
  else if m2 = 0 then
    -- division by zero: exact infinity (IEEE divideByZero, inexact clear)
    ⟨packInf f (s1 != s2), false, false, false⟩
  else
    let k : Int := ((f.prec + 2 : Int) + (ndig m2 : Int) - (ndig m1 : Int))
    let k := max k 0
    let scaled : Nat := m1 * 10 ^ k.toNat
    let q : Nat := scaled / m2
    let exp0 : Int := e1 - e2 - k
    -- exact quotient: rescale the coefficient so the trailing zeros can be
    -- stripped toward the ideal exponent `e1 - e2` (capped at `emax-(p-1)`),
    -- matching the runtime helpers, so a folded initializer and the same
    -- expression at run time produce the same bits
    if scaled % m2 = 0 then
      let (q', e') := stripToward (ndig q + 1) q exp0 ((f.emax : Int) - ((f.prec - 1 : Nat) : Int)) (e1 - e2)
      roundCoeff f (s1 != s2) q' e'
    else roundCoeff f (s1 != s2) q exp0

/-- The integer value of `sign · coeff · 10^exp` truncated toward zero. -/
def truncToInt (sign : Bool) (m : Nat) (e : Int) : Int :=
  let v : Int := if e ≥ 0 then (m : Int) * (10 ^ e.toNat : Int) else (m : Int) / (10 ^ (-e).toNat : Int)
  if sign then -v else v

end C23.Lex.Literal.Decimal
