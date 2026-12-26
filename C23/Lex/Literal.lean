/-
  C23.Lex.Literal — translation phases 5–7: classify pp-numbers into integer/floating constants
  (§6.4.4.1, §6.4.4.2), evaluate character constants (§6.4.4.4/§6.4.4.5) and string literals
  (§6.4.5), concatenate adjacent string literals (phase 6), recognise keywords; produce C tokens.
  Also: exact rounding of floating constants to binary32/binary64/x87-80 (C23.Lex.Literal.Round).

  OWNER: task W2-LIT; C11/C17 dialect diagnostics (binary constants, wb suffixes, u8 char
  constants) by PH2-STD-LEX. Implemented: all integer radices + digit separators + u/l/ll/wb suffixes,
  decimal & hex floating constants, round-to-nearest-even for the three binary formats,
  character constants (escapes, UCNs, u8/u/U/L prefixes, GCC-style multi-char constants),
  string literals (UTF-8/16/32 encodings, escapes, UCNs) and prefix-aware phase-6 concatenation.
-/
import C23.Core.Token
import C23.Lex.Utf8
import C23.Lex.Literal.Round

namespace C23.Lex

/-! ## Digit scanning (with `'` separators, §6.4.4.1/2) -/

private def digitVal (c : Char) : Option Nat :=
  let n := c.toNat
  if n ≥ 48 && n ≤ 57 then some (n - 48) else none

private def hexVal (c : Char) : Option Nat :=
  let n := c.toNat
  if n ≥ 48 && n ≤ 57 then some (n - 48)
  else if n ≥ 97 && n ≤ 102 then some (n - 87)
  else if n ≥ 65 && n ≤ 70 then some (n - 55)
  else none

private def octVal (c : Char) : Option Nat :=
  let n := c.toNat
  if n ≥ 48 && n ≤ 55 then some (n - 48) else none

private def binVal (c : Char) : Option Nat :=
  let n := c.toNat
  if n ≥ 48 && n ≤ 49 then some (n - 48) else none

/-- Scan digits (base `base`, value function `dval`), allowing `'` strictly between two digits.
    Returns (value, digit count, unconsumed chars); fails on a misplaced separator. -/
private def scanGo (dval : Char → Option Nat) (base : Nat) (acc : Nat) (cnt : Nat) :
    List Char → Option (Nat × Nat × List Char)
  | [] => some (acc, cnt, [])
  | c :: rest =>
    match dval c with
    | some d => scanGo dval base (acc * base + d) (cnt + 1) rest
    | none =>
      if c == '\'' then
        match rest with
        | c2 :: rest2 =>
          match dval c2 with
          | some d => scanGo dval base (acc * base + d) (cnt + 1) rest2
          | none => none
        | [] => none
      else some (acc, cnt, c :: rest)

/-- Scan a nonempty digit sequence; fails if there is no leading digit. -/
private def scanDigits (dval : Char → Option Nat) (base : Nat) (cs : List Char) :
    Option (Nat × Nat × List Char) :=
  match cs with
  | c :: rest =>
    match dval c with
    | some d => scanGo dval base d 1 rest
    | none => none
  | [] => none

/-- Scan a possibly-empty digit sequence; fails only on a misplaced separator. -/
private def scanDigitsOpt (dval : Char → Option Nat) (base : Nat) (cs : List Char) :
    Option (Nat × Nat × List Char) :=
  match cs with
  | c :: rest =>
    match dval c with
    | some d => scanGo dval base d 1 rest
    | none => if c == '\'' then none else some (0, 0, cs)
  | [] => some (0, 0, [])

/-! ## Integer constants (§6.4.4.1) -/

/-- The size part of an integer suffix: l/L, ll/LL (same case) or wb/WB. -/
private def sizeSuffix? (s : String) : Option IntSize :=
  match s with
  | "l" | "L" => some .long
  | "ll" | "LL" => some .llong
  | "wb" | "WB" => some .bitInt
  | _ => none

/-- Parse an integer-constant suffix into (unsigned?, size). Accepts u before/after the size part
    (any case combination), but `ll` and `wb` must be internally consistent in case. -/
private def parseIntSuffix (s : String) : Option (Bool × IntSize) :=
  match s with
  | "" => some (false, .none)
  | "u" | "U" => some (true, .none)
  | _ =>
    match sizeSuffix? s with
    | some sz => some (false, sz)
    | none =>
      if s.startsWith "u" || s.startsWith "U" then
        match sizeSuffix? (s.drop 1) with
        | some sz => some (true, sz)
        | none => none
      else if s.endsWith "u" || s.endsWith "U" then
        match sizeSuffix? (s.dropRight 1) with
        | some sz => some (true, sz)
        | none => none
      else none

private def finishInt (dec : Bool) (r : Option (Nat × Nat × List Char)) :
    Option (Nat × Bool × Bool × IntSize) :=
  match r with
  | none => none
  | some (v, _, rest) =>
    match parseIntSuffix (String.mk rest) with
    | none => none
    | some (u, sz) => some (v, dec, u, sz)

/-- Parse an integer constant pp-number: value, decimal?, `u` suffix?, size suffix.
    Supports decimal/octal/hex/binary (`0b`), digit separators `'`, suffixes u/U, l/L/ll/LL,
    wb/WB/uwb (any order of u and the size part per the grammar).
    Returns `none` if not an integer constant. -/
def parseIntLiteral (s : String) : Option (Nat × Bool × Bool × IntSize) :=
  match s.toList with
  | [] => none
  | '0' :: rest =>
    match rest with
    | 'x' :: r | 'X' :: r => finishInt false (scanDigits hexVal 16 r)
    | 'b' :: r | 'B' :: r => finishInt false (scanDigits binVal 2 r)
    | _ => finishInt false (scanDigits octVal 8 ('0' :: rest))
  | c :: _ =>
    if c.isDigit && c != '0' then finishInt true (scanDigits digitVal 10 s.toList)
    else none

/-! ## Floating constants (§6.4.4.2) -/

private def finishHexFloat (iv fv fcnt : Nat) (r2 : List Char) : Option FloatConst :=
  match r2 with
  | 'p' :: r | 'P' :: r =>
    let (neg, r1) := match r with
      | '+' :: t => (false, t)
      | '-' :: t => (true, t)
      | _ => (false, r)
    match scanDigits digitVal 10 r1 with
    | none => none
    | some (ev, _, r3) =>
      match r3 with
      | [] =>
        let pval : Int := if neg then -(ev : Int) else (ev : Int)
        some { mant := iv * (16 ^ fcnt) + fv, exp := pval - 4 * fcnt, base2 := true }
      | _ => none
  | _ => none

private def parseHexFloat (cs : List Char) : Option FloatConst :=
  match scanDigitsOpt hexVal 16 cs with
  | none => none
  | some (iv, icnt, r1) =>
    match r1 with
    | '.' :: r =>
      match scanDigitsOpt hexVal 16 r with
      | none => none
      | some (fv, fcnt, r2) =>
        if icnt + fcnt == 0 then none else finishHexFloat iv fv fcnt r2
    | _ =>
      if icnt == 0 then none else finishHexFloat iv 0 0 r1

/-- Parse `e|E sign? digit-sequence` at the end of a decimal float.
    Returns (exponent value, exponent-was-present); `none` = malformed or leftover garbage. -/
private def parseDecExp (cs : List Char) : Option (Int × Bool) :=
  match cs with
  | 'e' :: r | 'E' :: r =>
    let (neg, r1) := match r with
      | '+' :: t => (false, t)
      | '-' :: t => (true, t)
      | _ => (false, r)
    match scanDigits digitVal 10 r1 with
    | none => none
    | some (ev, _, r3) =>
      match r3 with
      | [] => some ((if neg then -(ev : Int) else (ev : Int)), true)
      | _ => none
  | [] => some (0, false)
  | _ => none

private def parseDecFloat (cs : List Char) : Option FloatConst :=
  match scanDigitsOpt digitVal 10 cs with
  | none => none
  | some (iv, icnt, r1) =>
    let (fv, fcnt, r2, sawDot) :=
      match r1 with
      | '.' :: r =>
        match scanDigitsOpt digitVal 10 r with
        | none => (0, 0, r1, false)  -- misplaced separator; parseDecExp will reject r1
        | some (fv, fcnt, r2) => (fv, fcnt, r2, true)
      | _ => (0, 0, r1, false)
    if icnt + fcnt == 0 then none
    else
      match parseDecExp r2 with
      | none => none
      | some (pval, sawExp) =>
        if sawDot || sawExp then
          some { mant := iv * (10 ^ fcnt) + fv, exp := pval - fcnt, base2 := false }
        else none

/-- Parse a floating constant body (no imaginary suffix): decimal and hex floats, `f`/`l`
    and decimal `df`/`dd`/`dl` suffixes, digit separators. Returns `none` if not a floating
    constant. -/
def parseFloatBody (s : String) : Option (FloatConst × FloatSuffix) :=
  -- Decimal floating suffixes (C23 6.4.4.2): `df|dd|dl` (or all-caps), two characters, same case.
  -- Mixed case (`1.0Df`) is not a valid suffix and falls through to the error paths below.
  let last2 := s.takeRight 2
  let decSuf : Option FloatSuffix :=
    if last2 == "df" || last2 == "DF" then some .df
    else if last2 == "dd" || last2 == "DD" then some .dd
    else if last2 == "dl" || last2 == "DL" then some .dl
    else none
  match decSuf with
  | some suf =>
    -- A decimal-float suffix cannot follow a hexadecimal constant (C23 6.4.4.2).
    let body := s.dropRight 2
    if body.isEmpty then none
    else
      match body.toList with
      | '0' :: 'x' :: _ | '0' :: 'X' :: _ => none
      | cs =>
        match parseDecFloat cs with
        | none => none
        | some f => some (f, suf)
  | none =>
  let last := s.takeRight 1
  let isSuf := last == "f" || last == "F" || last == "l" || last == "L"
  if isSuf && s.length ≥ 2 then
    let body := s.dropRight 1
    let suf : FloatSuffix :=
      if last == "f" || last == "F" then .f
      else .l
    if body.isEmpty then none
    else
      match body.toList with
      | '0' :: 'x' :: r =>
        match parseHexFloat r with
        | none => none
        | some f => some (f, suf)
      | cs =>
        match parseDecFloat cs with
        | none => none
        | some f => some (f, suf)
  else
    let suf : FloatSuffix :=
      if last == "l" || last == "L" then .l
      else .none
    if s.isEmpty then none
    else
      match s.toList with
      | '0' :: 'x' :: r | '0' :: 'X' :: r =>
        match parseHexFloat r with
        | none => none
        | some f => some (f, suf)
      | cs =>
        match parseDecFloat cs with
        | none => none
        | some f => some (f, suf)

/-! ## GNU imaginary constants (complex extension) -/

/-- Is this character an imaginary-constant marker (`i`, `I`, `j` or `J`, all equivalent)? -/
def isImagMarker (c : Char) : Bool :=
  c == 'i' || c == 'I' || c == 'j' || c == 'J'

/-- Does this pp-number spelling end with an imaginary-constant marker? -/
def isImagSpelling (s : String) : Bool :=
  match s.toList.reverse with
  | c :: _ => isImagMarker c
  | [] => false

/-- Strip a GNU imaginary suffix from a pp-number spelling: the trailing imaginary marker
    `i|I|j|J`, optionally preceded by `f|F|l|L` in either order (`2.0i`, `1.5fi`, `1.5if`,
    `2.0Lj`). Returns the remaining spelling (which still parses as a floating constant)
    and the floating suffix carried by the stripped part. `none` when the spelling has no
    imaginary suffix. -/
def stripImagSuffix (s : String) : Option (String × FloatSuffix) :=
  if isImagSpelling s then
    if s.length ≥ 2 then some (s.dropRight 1, .none) else none
  else
    let last := s.takeRight 1
    if (last == "f" || last == "F" || last == "l" || last == "L") && 2 ≤ s.length then
      let prev := (s.dropRight 1).takeRight 1
      if isImagSpelling prev then
        some (s.dropRight 2, if last == "f" || last == "F" then .f else .l)
      else none
    else none

/-- Parse a floating constant pp-number into its exact value and suffix (decimal and hex
    floats, digit separators, and the GNU imaginary suffixes `i`/`I`/`j`/`J` optionally
    combined with `f`/`l` in either order). The imaginary marker itself is stripped; the
    parser recovers it from the token spelling. Returns `none` if not a floating constant. -/
def parseFloatLiteral (s : String) : Option (FloatConst × FloatSuffix) :=
  match stripImagSuffix s with
  | some (body, imagSuf) =>
      match parseFloatBody body with
      | some (v, suf) => some (v, if suf == .none then imagSuf else suf)
      | none => none
  | none => parseFloatBody s

/-- Round an exact floating constant to IEEE binary64 bits (round to nearest, ties to even;
    overflow → +inf bits 0x7FF0000000000000). -/
def roundToDouble (f : FloatConst) : Nat :=
  match C23.Lex.Literal.Round.roundGen 53 (-1022) 1023 f with
  | .inf => 0x7FF0000000000000
  | .zero => 0
  | .normal q e => (e + 1023).toNat * 0x10000000000000 + (q - 0x10000000000000)
  | .subnormal q => q

/-- Round to IEEE binary32 bits. -/
def roundToFloat (f : FloatConst) : Nat :=
  match C23.Lex.Literal.Round.roundGen 24 (-126) 127 f with
  | .inf => 0x7F800000
  | .zero => 0
  | .normal q e => (e + 127).toNat * 0x800000 + (q - 0x800000)
  | .subnormal q => q

/-- Round to x87 80-bit extended bits (explicit integer bit, 64-bit significand). -/
def roundToX87 (f : FloatConst) : Nat :=
  match C23.Lex.Literal.Round.roundGen 64 (-16382) 16383 f with
  | .inf => 0x7FFF8000000000000000
  | .zero => 0
  | .normal q e => (e + 16383).toNat * 0x10000000000000000 + q
  | .subnormal q => q

/-! ## Escapes, UCNs and encodings (§6.4.4.4, §5.2.4) -/

/-- One element of a character constant or string literal: either a raw code-unit value
    (simple/octal/hex escape) or a Unicode scalar value (ordinary character or UCN). -/
inductive Elem where
  | raw (v : Nat)
  | scalar (c : Nat)

private def octDigitVal (c : Char) : Option Nat :=
  let n := c.toNat
  if n ≥ 48 && n ≤ 55 then some (n - 48) else none

mutual

partial def parseElems : List Char → Option (List Elem)
  | [] => some []
  | '\\' :: rest => parseEscape rest
  | c :: rest =>
    match parseElems rest with
    | some l => some (Elem.scalar c.toNat :: l)
    | none => none

partial def parseEscape : List Char → Option (List Elem)
  | [] => none
  | 'n' :: r => consRaw 10 r
  | 't' :: r => consRaw 9 r
  | 'r' :: r => consRaw 13 r
  | 'a' :: r => consRaw 7 r
  | 'b' :: r => consRaw 8 r
  | 'f' :: r => consRaw 12 r
  | 'v' :: r => consRaw 11 r
  | '\'' :: r => consRaw 39 r
  | '"' :: r => consRaw 34 r
  | '?' :: r => consRaw 63 r
  | '\\' :: r => consRaw 92 r
  | 'x' :: r => parseHexEsc 0 0 r
  | 'u' :: r => parseUcn 4 0 r
  | 'U' :: r => parseUcn 8 0 r
  | c :: r =>
    match octDigitVal c with
    | some d => parseOctEsc d 1 r
    | none => none

partial def consRaw (v : Nat) (r : List Char) : Option (List Elem) :=
  match parseElems r with
  | some l => some (Elem.raw v :: l)
  | none => none

/-- Hex escape `\x` + one or more hex digits (greedy). -/
partial def parseHexEsc (acc : Nat) (cnt : Nat) (cs : List Char) : Option (List Elem) :=
  match cs with
  | [] => if cnt == 0 then none else some [Elem.raw acc]
  | c :: r =>
    match hexVal c with
    | some d => parseHexEsc (acc * 16 + d) (cnt + 1) r
    | none =>
      if cnt == 0 then none
      else
        match parseElems cs with
        | some l => some (Elem.raw acc :: l)
        | none => none

/-- UCN `\u` (4 hex digits) or `\U` (8 hex digits); the value must be a Unicode scalar.
    C23 6.4.3p2: a universal character name shall not designate a character below U+00A0
    (other than U+0024 `$`, U+0040 `@`, U+0060 `` ` ``), nor a surrogate. -/
partial def parseUcn (need : Nat) (acc : Nat) (cs : List Char) : Option (List Elem) :=
  match need with
  | 0 =>
    if acc ≤ 1114111 && !(acc ≥ 55296 && acc ≤ 57343)
      && !(acc < 160 && acc != 0x24 && acc != 0x40 && acc != 0x60) then
      match parseElems cs with
      | some l => some (Elem.scalar acc :: l)
      | none => none
    else none
  | n + 1 =>
    match cs with
    | c :: r =>
      match hexVal c with
      | some d => parseUcn n (acc * 16 + d) r
      | none => none
    | [] => none

/-- Octal escape: up to 3 octal digits; C23 6.4.4.4: the value shall be at most 255. -/
partial def parseOctEsc (acc : Nat) (cnt : Nat) (cs : List Char) : Option (List Elem) :=
  if acc > 255 then none
  else if cnt ≥ 3 then consRaw acc cs
  else
    match cs with
    | c :: r =>
      match octDigitVal c with
      | some d => parseOctEsc (acc * 8 + d) (cnt + 1) r
      | none => consRaw acc cs
    | [] => some [Elem.raw acc]

end

private def elemVal : Elem → Nat
  | .raw v => v
  | .scalar c => c

/-- Maximum value of a hex escape sequence for an encoding (§6.4.4.4: the value shall be
    representable in the corresponding unsigned character type). -/
private def encMaxRaw (enc : Encoding) : Nat :=
  match enc with
  | .plain | .utf8 => 255
  | .utf16 => 65535
  | .utf32 | .wide => 4294967295

/-- Encode a Unicode scalar value as UTF-8 bytes. -/
private def utf8Encode (c : Nat) : List Nat :=
  if c < 0x80 then [c]
  else if c < 0x800 then [0xC0 + c / 64, 0x80 + c % 64]
  else if c < 0x10000 then [0xE0 + c / 4096, 0x80 + (c / 64) % 64, 0x80 + c % 64]
  else [0xF0 + c / 262144, 0x80 + (c / 4096) % 64, 0x80 + (c / 64) % 64, 0x80 + c % 64]

/-- Encode a Unicode scalar value as UTF-16 code units. -/
private def utf16Encode (c : Nat) : List Nat :=
  if c < 0x10000 then [c]
  else
    let c' := c - 0x10000
    [0xD800 + c' / 1024, 0xDC00 + c' % 1024]



private def contByte (b : Nat) : Option Nat :=
  if b ≥ 0x80 && b ≤ 0xBF then some (b - 0x80) else none

/-- Decode a UTF-8 byte sequence into scalar values; rejects overlong forms, surrogates,
    values > U+10FFFF and truncated input. -/
private def utf8Decode (bs : List Nat) : Option (List Nat) :=
  match bs with
  | [] => some []
  | b :: rest =>
    if b < 0x80 then
      match utf8Decode rest with
      | some l => some (b :: l)
      | none => none
    else if b ≥ 0xC2 && b ≤ 0xDF then
      match rest with
      | c1 :: r =>
        match contByte c1 with
        | none => none
        | some x1 =>
          match utf8Decode r with
          | some l => some ((0x40 * (b - 0xC0) + x1) :: l)
          | none => none
      | [] => none
    else if b ≥ 0xE0 && b ≤ 0xEF then
      match rest with
      | c1 :: c2 :: r =>
        if b == 0xE0 && c1 < 0xA0 then none
        else if b == 0xED && c1 ≥ 0xA0 then none
        else
          match contByte c1, contByte c2 with
          | some x1, some x2 =>
            match utf8Decode r with
            | some l => some ((0x1000 * (b - 0xE0) + 0x40 * x1 + x2) :: l)
            | none => none
          | _, _ => none
      | _ => none
    else if b ≥ 0xF0 && b ≤ 0xF4 then
      match rest with
      | c1 :: c2 :: c3 :: r =>
        if b == 0xF0 && c1 < 0x90 then none
        else if b == 0xF4 && c1 ≥ 0x90 then none
        else
          match contByte c1, contByte c2, contByte c3 with
          | some x1, some x2, some x3 =>
            match utf8Decode r with
            | some l' => some ((0x40000 * (b - 0xF0) + 0x1000 * x1 + 0x40 * x2 + x3) :: l')
            | none => none
          | _, _, _ => none
      | _ => none
    else none

/-! ## Character constants (§6.4.4.4) -/

private def charPrefix (s : String) : Option (Encoding × String) :=
  if s.startsWith "u8'" then some (.utf8, s.drop 3)
  else if s.startsWith "u'" then some (.utf16, s.drop 2)
  else if s.startsWith "U'" then some (.utf32, s.drop 2)
  else if s.startsWith "L'" then some (.wide, s.drop 2)
  else if s.startsWith "'" then some (.plain, s.drop 1)
  else none

/-- Value of a character constant from its parsed elements, per encoding.
    Plain: single char is sign-extended from 8 bits (char is signed); multi-char constants are
    GCC-style byte-packed ints. u8: value must fit in 8 bits; u: in 16 bits; U/L: any scalar. -/
private def charValue (enc : Encoding) (elems : List Elem) : Option Int :=
  if elems.any (fun e => match e with | .raw v => v > encMaxRaw enc | .scalar _ => false) then none
  else
    match enc, elems with
  | .plain, [] => none
  | .plain, [e] =>
    let v := elemVal e % 256
    some (if v ≥ 128 then (v : Int) - 256 else (v : Int))
  | .plain, _ =>
    let v := (elems.foldl (fun acc e => acc * 256 + elemVal e % 256) 0) % 4294967296
    some (if v ≥ 2147483648 then (v : Int) - 4294967296 else (v : Int))
  | .utf8, [e] =>
    let v := elemVal e
    if v ≤ 255 then some (v : Int) else none
  | .utf16, [e] =>
    let v := elemVal e
    if v < 65536 then some (v : Int) else none
  | .utf32, [e] | .wide, [e] =>
    let v := elemVal e
    if v ≤ 1114111 then some (v : Int) else none
  | _, _ => none

private def charConstOf (s : String) : Option (Encoding × Int) :=
  match charPrefix s with
  | none => none
  | some (enc, body) =>
    if body.length ≥ 1 && body.endsWith "'" then
      match parseElems (body.dropRight 1).toList with
      | none => none
      | some elems =>
        match charValue enc elems with
        | none => none
        | some v => some (enc, v)
    else none

/-- Evaluate a character constant spelling (with prefix and quotes) to (encoding, value).
    Plain `'ab'` multi-char constants: implementation-defined (GCC-compatible) int value. -/
def evalCharConst (loc : SrcLoc) (s : String) : CResult (Encoding × Int) :=
  match charConstOf s with
  | some r => .ok r
  | none => failAt loc s!"invalid character constant '{s}'"

/-! ## String literals (§6.4.5) -/

private def strPrefix (s : String) : Option (Encoding × String) :=
  if s.startsWith "u8\"" then some (.utf8, s.drop 3)
  else if s.startsWith "u\"" then some (.utf16, s.drop 2)
  else if s.startsWith "U\"" then some (.utf32, s.drop 2)
  else if s.startsWith "L\"" then some (.wide, s.drop 2)
  else if s.startsWith "\"" then some (.plain, s.drop 1)
  else none

/-- Encode parsed elements in the execution encoding of `enc`:
    raw escape values become single code units (truncated to the unit width),
    scalars are encoded as UTF-8 (plain/u8), UTF-16 (u) or directly (U/L). -/
private def encodeUnits (enc : Encoding) (elems : List Elem) : Option (List Nat) :=
  elems.foldl
    (fun acc e =>
      match acc with
      | none => none
      | some a =>
        match e with
        | .raw v =>
          -- §6.4.4.4: an escape value shall be representable in the element type
          if v > encMaxRaw enc then none
          else
            match enc with
            | .plain | .utf8 => some (a ++ [v])
            | .utf16 => some (a ++ [v])
            | .utf32 | .wide => some (a ++ [v])
        | .scalar c =>
          match enc with
          | .plain | .utf8 => some (a ++ utf8Encode c)
          | .utf16 => some (a ++ utf16Encode c)
          | .utf32 | .wide => some (a ++ [c])
    )
    (some [])

private def strLitOf (s : String) : Option (Encoding × Array Nat) :=
  match strPrefix s with
  | none => none
  | some (enc, body) =>
    if body.length ≥ 1 && body.endsWith "\"" then
      match parseElems (body.dropRight 1).toList with
      | none => none
      | some elems =>
        match encodeUnits enc elems with
        | none => none
        | some us => some (enc, us.toArray)
    else none

/-- Decode a string literal spelling (with prefix and quotes) into (encoding, code units). -/
def evalStringLit (loc : SrcLoc) (s : String) : CResult (Encoding × Array Nat) :=
  match strLitOf s with
  | some r => .ok r
  | none => failAt loc s!"invalid string literal '{s}'"

/-! ## Phase 6: adjacent string literals concatenate -/

/-- Resulting prefix of a concatenation: a prefixed literal wins over plain; two different
    non-plain prefixes cannot mix. -/
private def mergeEnc : Encoding → Encoding → Option Encoding
  | .plain, x => some x
  | x, .plain => some x
  | x, y => if x == y then some x else none

/-- Convert already-decoded code units between encodings during concatenation.
    Only plain → prefixed is ever needed: plain units are UTF-8 bytes. -/
private def convUnits (src to : Encoding) (us : Array Nat) (loc : SrcLoc) :
    CResult (Array Nat) :=
  if src == to || (src == .plain && to == .utf8) then .ok us
  else if src == .plain then
    match utf8Decode us.toList with
    | none => failAt loc "invalid UTF-8 in concatenated string literal"
    | some scalars =>
      match to with
      | .utf16 => .ok (scalars.flatMap utf16Encode).toArray
      | _ => .ok scalars.toArray
  else .ok us

/-! ## Phases 5–7: pp-tokens → tokens -/

/-- Does this pp-number spell a binary (base-2) integer constant (`0b…`/`0B…`)? -/
def isBinaryIntSpelling (s : String) : Bool := s.startsWith "0b" || s.startsWith "0B"

/-- Does this pp-number carry a bit-precise integer suffix (`wb`/`uwb`, any case of `wb`,
    with optional `u`)? -/
def hasBitIntSuffix (s : String) : Bool :=
  match parseIntLiteral s with
  | some (_, _, _, .bitInt) => true
  | _ => false

/-- Phases 5–7: convert preprocessing tokens to tokens. Adjacent string literals are concatenated
    (§6.4.5p5: if any has a prefix the result has that prefix; mixing different prefixes is an
    error). Appends a final `eof` token. -/
def convertTokensDiag (toks : Array PPToken) (opts : LangOpts := {}) : CResult (Array Token × Array Diag) := do
  let mut out : Array Token := #[]
  -- phase 2: dialect diagnostics of the lexer (C23-only literal forms with -std=c11 -pedantic)
  let mut diags : Array Diag := #[]
  -- before C23, GCC accepts C23-only literal forms as extensions and pedwarns about them
  -- with -pedantic; -pedantic-errors turns the diagnostic into an error (pedantic?).
  let pedWarn (loc : SrcLoc) (msg : String) : Array Diag :=
    match opts.warn.pedantic? loc msg with
    | some d => #[d]
    | none => #[]
  for t in toks do
    match t.kind with
    | .ident =>
      -- phase 2: `__extension__` only silences pedantic diagnostics in GCC; it is dropped here
      if t.text == "__extension__" then continue
      match Keyword.ofStringStd? opts t.text with
      | some k => out := out.push { kind := .kw k, loc := t.loc, spelling := t.text }
      | none => out := out.push { kind := .ident t.text, loc := t.loc, spelling := t.text }
    | .number =>
      if !opts.isC23 then
        -- before C23 binary constants are a GNU extension (GCC: pedwarn)
        if isBinaryIntSpelling t.text then
          diags := diags ++ pedWarn t.loc "binary constants are a C23 feature or GCC extension"
        -- bit-precise integer suffixes wb/uwb are a C23 feature (GCC: pedwarn)
        if hasBitIntSuffix t.text then
          diags := diags ++ pedWarn t.loc "ISO C does not support literal 'wb' suffixes before C23"
      match parseIntLiteral t.text with
      | some (v, dec, u, sz) => out := out.push { kind := .intLit v dec u sz, loc := t.loc, spelling := t.text }
      | none =>
        match parseFloatLiteral t.text with
        | some (f, suf) =>
          -- GNU imaginary constants (`2.0i`, `1.5if`, ...): a GNU extension (GCC pedwarns
          -- under -pedantic); the marker may precede an f/l suffix in either order
          if (stripImagSuffix t.text).isSome then
            diags := diags ++ pedWarn t.loc "imaginary constants are a GNU extension"
          out := out.push { kind := .floatLit f suf, loc := t.loc, spelling := t.text }
        | none =>
          if (stripImagSuffix t.text).isSome then
            -- `3i` would need a complex integer type (`_Complex int`), which the type
            -- system does not model (CType.complex covers floating kinds only)
            throw { loc := t.loc, msg := s!"complex integer constant '{t.text}' is not supported" }
          throw { loc := t.loc, msg := s!"invalid numeric constant '{t.text}'" }
    | .punct =>
      match Punct.ofString? t.text with
      | some p => out := out.push { kind := .punct p, loc := t.loc, spelling := t.text }
      | none => throw { loc := t.loc, msg := s!"invalid punctuator '{t.text}'" }
    | .charConst =>
      let (e, v) ← evalCharConst t.loc t.text
      out := out.push { kind := .charLit e v, loc := t.loc, spelling := t.text }
    | .strLit =>
      let (e, us) ← evalStringLit t.loc t.text
      match out.back? with
      | some { kind := .strLit e0 us0, loc := l0, spelling := s0 } =>
        match mergeEnc e0 e with
        | none => throw { loc := t.loc, msg := "concatenating string literals with different encoding prefixes" }
        | some e' =>
          let us0' ← convUnits e0 e' us0 t.loc
          let us' ← convUnits e e' us t.loc
          out := out.pop.push { kind := .strLit e' (us0' ++ us'), loc := l0, spelling := s0 ++ " " ++ t.text }
      | _ => out := out.push { kind := .strLit e us, loc := t.loc, spelling := t.text }
    | .headerName | .other =>
      -- a stray character (e.g. '@') is an error, but like GCC we record the
      -- diagnostic and keep going instead of aborting the whole conversion
      diags := diags ++ #[{ loc := t.loc, msg := s!"stray '{t.text}' in program" }]
  let lastLoc := match toks.back? with | some t => t.loc | none => {}
  return (out.push { kind := .eof, loc := lastLoc, spelling := "" }, diags)

/-- Phases 5–7 with the default dialect (gnu23); see `convertTokensDiag`. Unlike the driver, which reports every
    diagnostic and keeps going, this convenience entry point fails on the first error diagnostic. -/
def convertTokens (toks : Array PPToken) : CResult (Array Token) := do
  let (ts, ds) ← convertTokensDiag toks {}
  match ds.find? (·.isError) with
  | some d => throw d
  | none => pure ts

end C23.Lex
