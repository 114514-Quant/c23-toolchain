/-
  C23.PP.IfExpr — evaluation of `#if`/`#elif` controlling expressions (§6.10.2).
  Input: the fully macro-expanded token sequence in which `defined X`, `__has_include(...)`,
  `__has_embed(...)` and `__has_c_attribute(...)` have already been replaced by pp-numbers `0`/`1`/`2`.
  Remaining identifiers (except `true`/`false`) evaluate to 0; `true` is 1, `false` is 0.
  Arithmetic is done in `intmax_t` / `uintmax_t` (64-bit) with the usual arithmetic conversions;
  character constants have their `int` value; division by zero is an error.

  OWNER: task W2-PPIF. STATUS: implemented (Wave 2).
  Proof obligations: `Obl.pp_*` (evaluation agrees with `BitVec 64` semantics), proved in
  `C23.Proofs.PPIf`.
-/
import C23.Core.Token

namespace C23.PP

/-- Value of a preprocessor arithmetic expression: 64-bit pattern plus signedness. -/
structure PPValue where
  bits : BitVec 64
  unsigned : Bool
  deriving Repr, BEq, DecidableEq

/-- Binary operators of `#if` expressions. -/
inductive PPBinOp where
  | mul | div | mod | add | sub | shl | shr | lt | gt | le | ge | eq | ne
  | bitAnd | bitXor | bitOr | logAnd | logOr
  deriving Repr, BEq, DecidableEq

/-- Unary operators of `#if` expressions. -/
inductive PPUnOp where
  | neg | not | compl
  deriving Repr, BEq, DecidableEq

/-- 0/1 as a 64-bit pattern (result of comparisons and logical operators). -/
def ppOfBool (b : Bool) : BitVec 64 := if b then 1 else 0

theorem ppOfBool_cases (b : Bool) : ppOfBool b = 0 ∨ ppOfBool b = 1 := by
  cases b <;> simp [ppOfBool]

/-- Signed overflow of `/` and `%`: the minimum `intmax_t` divided by −1. -/
private def ppDivOv (a b : PPValue) : Bool :=
  a.bits = BitVec.intMin 64 && b.bits = BitVec.allOnes 64

/-- Semantics of one binary operator on evaluated operands (usual arithmetic conversions: if either
    operand is unsigned both are treated as `uintmax_t`; comparisons and logical operators yield a
    signed 0/1). `none` = error (division/remainder by zero, signed overflow of `/` or `%`). -/
def ppBinOp (op : PPBinOp) (a b : PPValue) : Option PPValue :=
  match op with
  | .add => some ⟨a.bits + b.bits, a.unsigned || b.unsigned⟩
  | .sub => some ⟨a.bits - b.bits, a.unsigned || b.unsigned⟩
  | .mul => some ⟨a.bits * b.bits, a.unsigned || b.unsigned⟩
  | .div =>
    if b.bits = 0 then none
    else if a.unsigned || b.unsigned then some ⟨a.bits / b.bits, true⟩
    else if ppDivOv a b then none
    else some ⟨a.bits.sdiv b.bits, false⟩
  | .mod =>
    if b.bits = 0 then none
    else if a.unsigned || b.unsigned then some ⟨a.bits % b.bits, true⟩
    else if ppDivOv a b then none
    else some ⟨a.bits.srem b.bits, false⟩
  | .shl => some ⟨a.bits <<< min b.bits.toNat 64, a.unsigned || b.unsigned⟩
  | .shr =>
    let n := min b.bits.toNat 64
    some ⟨if a.unsigned || b.unsigned then a.bits >>> n else a.bits.sshiftRight n,
      a.unsigned || b.unsigned⟩
  | .lt =>
    some ⟨ppOfBool (if a.unsigned || b.unsigned then a.bits.ult b.bits else a.bits.slt b.bits),
      false⟩
  | .gt =>
    some ⟨ppOfBool (if a.unsigned || b.unsigned then b.bits.ult a.bits else b.bits.slt a.bits),
      false⟩
  | .le =>
    some ⟨ppOfBool (if a.unsigned || b.unsigned then a.bits.ule b.bits else a.bits.sle b.bits),
      false⟩
  | .ge =>
    some ⟨ppOfBool (if a.unsigned || b.unsigned then b.bits.ule a.bits else b.bits.sle a.bits),
      false⟩
  | .eq => some ⟨ppOfBool (a.bits == b.bits), false⟩
  | .ne => some ⟨ppOfBool (a.bits != b.bits), false⟩
  | .bitAnd => some ⟨a.bits &&& b.bits, a.unsigned || b.unsigned⟩
  | .bitXor => some ⟨a.bits ^^^ b.bits, a.unsigned || b.unsigned⟩
  | .bitOr => some ⟨a.bits ||| b.bits, a.unsigned || b.unsigned⟩
  | .logAnd => some ⟨ppOfBool (a.bits != 0 && b.bits != 0), false⟩
  | .logOr => some ⟨ppOfBool (a.bits != 0 || b.bits != 0), false⟩

/-! ## Constant tokens -/

/-- Value of one digit in base 16 (also valid for bases 2/8/10). -/
private def ppDigitVal (c : Char) : Option Nat :=
  if '0' ≤ c && c ≤ '9' then some (c.toNat - 48)
  else if 'a' ≤ c && c ≤ 'f' then some (c.toNat - 87)
  else if 'A' ≤ c && c ≤ 'F' then some (c.toNat - 55)
  else none

/-- Value of a digit string in `base` (2/8/10/16); `none` on a digit not valid in `base`. -/
private def digitsVal (base : Nat) : List Char → Nat → Option Nat
  | [], acc => some acc
  | c :: rest, acc =>
    match ppDigitVal c with
    | some d => if d < base then digitsVal base rest (acc * base + d) else none
    | none => none

/-- Digits with the C base prefix: `0x`/`0X` hex, `0b`/`0B` binary, a leading `0` octal. -/
private def parseDigits (ds : List Char) : Option Nat :=
  match ds with
  | '0' :: 'x' :: rest => if rest.isEmpty then none else digitsVal 16 rest 0
  | '0' :: 'X' :: rest => if rest.isEmpty then none else digitsVal 16 rest 0
  | '0' :: 'b' :: rest => if rest.isEmpty then none else digitsVal 2 rest 0
  | '0' :: 'B' :: rest => if rest.isEmpty then none else digitsVal 2 rest 0
  | '0' :: _ => digitsVal 8 ds 0
  | _ => digitsVal 10 ds 0

/-- Strip a trailing `wb`/`WB` (bit-precise) suffix. -/
private def stripWb (cs : List Char) : List Char :=
  let n := cs.length
  if 2 ≤ n then
    let c1 := cs[n-1]?
    let c2 := cs[n-2]?
    if (c1 == some 'b' || c1 == some 'B') && (c2 == some 'w' || c2 == some 'W') then cs.take (n-2)
    else cs
  else cs

/-- Peel the integer-suffix letters `u`/`U` (at most one) and `l`/`L` from the front of the
    reversed digit string, returning the digit part (in original order) and whether an unsigned
    suffix was present. -/
private def stripSufRev : List Char → Bool → Option (List Char × Bool)
  | [], _ => none
  | c :: rest, u =>
    if c == 'u' || c == 'U' then
      if u then none else stripSufRev rest true
    else if c == 'l' || c == 'L' then
      stripSufRev rest u
    else some (rest.reverse ++ [c], u)

/-- Strip the integer-suffix letters `u`/`U` (at most one) and `l`/`L` from the end of a digit
    string, returning the digit part and whether an unsigned suffix was present. -/
private def stripSuf (cs : List Char) (u : Bool) : Option (List Char × Bool) :=
  stripSufRev cs.reverse u

/-- Parse an integer constant pp-number: decimal/octal/hex/binary digits with `'` separators and
    `u`/`l`/`ll`/`wb` suffixes (in any order). A decimal constant above `intmax_t`'s maximum is
    unsigned (as in GCC); a value too large for `uintmax_t` wraps. -/
def parseIntConst (s : String) : Option PPValue :=
  match stripSuf (stripWb (s.toList.filter (· != '\''))) false with
  | none => none
  | some (ds, u) =>
    match parseDigits ds with
    | none => none
    | some n => some ⟨BitVec.ofNat 64 n, n > 9223372036854775807 || u⟩

/-- Value of a simple escape sequence (§6.4.4.4); `none` = unknown escape. -/
private def simpleEsc (c : Char) : Option Int :=
  match c with
  | 'n' => some 10 | 't' => some 9 | 'v' => some 11 | 'b' => some 8
  | 'r' => some 13 | 'f' => some 12 | 'a' => some 7 | 'e' => some 27  -- GNU \e
  | '?' => some 63 | '\\' => some 92 | '\'' => some 39 | '"' => some 34
  | _ => none

/-- Value of a hex digit string. -/
private def hexVal (ds : List Char) : Int :=
  ds.foldl (fun acc c => acc * 16 + (ppDigitVal c).getD 0) 0

/-- Value of an octal digit string. -/
private def octVal (ds : List Char) : Int :=
  ds.foldl (fun acc c => acc * 8 + (c.toNat - 48)) 0

/-- Decode the body of a character constant (between the quotes) into the values of its elements
    (each escape sequence or plain character is one element). `fuel` bounds the recursion; every
    recursive call consumes at least one character, so twice the body length suffices. -/
private def decodeBody : Nat → List Char → Option (List Int)
  | 0, _ => none
  | _ + 1, [] => some []
  | n + 1, '\\' :: rest =>
    match rest with
    | [] => none
    | c :: rest1 =>
      match simpleEsc c with
      | some v => (decodeBody n rest1).map (v :: ·)
      | none =>
        let isHex (d : Char) := (ppDigitVal d).isSome
        let isOct (d : Char) := '0' ≤ d && d ≤ '7'
        if c == 'x' then
          let ds := rest1.takeWhile isHex
          if ds.isEmpty then none
          else (decodeBody n (rest1.dropWhile isHex)).map (hexVal ds :: ·)
        else if c == 'u' || c == 'U' then
          let m := if c == 'u' then 4 else 8
          let ds := rest1.take m
          if ds.length == m && ds.all isHex then
            (decodeBody n (rest1.drop m)).map (hexVal ds :: ·)
          else none
        else if isOct c then
          let ds := (c :: rest1).takeWhile isOct
          (decodeBody n (ds.drop 3 ++ (c :: rest1).dropWhile isOct)).map (octVal (ds.take 3) :: ·)
        else none
  | n + 1, c :: rest => (decodeBody n rest).map (fun l => (c.val.toNat : Int) :: l)

/-- Evaluate a character-constant spelling (optional `u8`/`u`/`U`/`L` prefix, quotes, body) to its
    `int` value. Multi-character constants fold bytes left to right (GCC-compatible); a single
    plain character is signed because `char` is signed. -/
def charConstValue (s : String) : Option Int :=
  let cs := s.toList
  let (pref, rest) : Bool × List Char :=
    match cs with
    | 'u' :: '8' :: r => (true, r)
    | 'u' :: r => (true, r)
    | 'U' :: r => (true, r)
    | 'L' :: r => (true, r)
    | r => (false, r)
  match rest with
  | '\'' :: mid =>
    match mid.getLast? with
    | some '\'' =>
      match decodeBody (2 * mid.dropLast.length + 2) mid.dropLast with
      | none => none
      | some [] => none
      | some [v] => some (if !pref && 128 ≤ v && v ≤ 255 then v - 256 else v)
      | some vs => some (vs.foldl (fun acc c => acc * 256 + c) 0)
    | _ => none
  | _ => none

/-! ## The expression parser -/

/-- Abstract syntax of a `#if` controlling expression. -/
inductive IfAst where
  | val (v : PPValue)
  | un (op : PPUnOp) (e : IfAst)
  | bin (op : PPBinOp) (l r : IfAst)
  | ite (c t e : IfAst)

/-- Evaluate one node; `none` = error (division/remainder by zero, signed overflow of `/`/`%`).
    `&&`, `||` and `?:` evaluate only the operands they need (short circuit). -/
private def evalAst : IfAst → Option PPValue
  | .val v => some v
  | .un .neg e => (evalAst e).map (fun v => ⟨0 - v.bits, v.unsigned⟩)
  | .un .not e => (evalAst e).map (fun v => ⟨ppOfBool (v.bits == 0), false⟩)
  | .un .compl e => (evalAst e).map (fun v => ⟨~~~v.bits, v.unsigned⟩)
  | .bin .logAnd l r =>
    match evalAst l with
    | some v =>
      if v.bits == 0 then some ⟨0, false⟩
      else (evalAst r).map (fun w => ⟨ppOfBool (w.bits != 0), false⟩)
    | none => none
  | .bin .logOr l r =>
    match evalAst l with
    | some v =>
      if v.bits != 0 then some ⟨1, false⟩
      else (evalAst r).map (fun w => ⟨ppOfBool (w.bits != 0), false⟩)
    | none => none
  | .bin op l r =>
    match evalAst l, evalAst r with
    | some x, some y => ppBinOp op x y
    | _, _ => none
  | .ite c t e =>
    match evalAst c with
    | some cv => if cv.bits == 0 then evalAst e else evalAst t
    | none => none

private def isPunct (t : PPToken) (s : String) : Bool := t.kind == .punct && t.text == s

/-- Binding power and operator of a binary punctuator spelling (higher binds tighter). -/
private def binPrec (s : String) : Option (Nat × PPBinOp) :=
  match s with
  | "||" => some (2, .logOr)
  | "&&" => some (3, .logAnd)
  | "|" => some (4, .bitOr)
  | "^" => some (5, .bitXor)
  | "&" => some (6, .bitAnd)
  | "==" => some (7, .eq)
  | "!=" => some (7, .ne)
  | "<=" => some (8, .le)
  | ">=" => some (8, .ge)
  | "<" => some (8, .lt)
  | ">" => some (8, .gt)
  | "<<" => some (9, .shl)
  | ">>" => some (9, .shr)
  | "+" => some (10, .add)
  | "-" => some (10, .sub)
  | "*" => some (11, .mul)
  | "/" => some (11, .div)
  | "%" => some (11, .mod)
  | _ => none

/-- Fuel for the parser: one unit per recursive call. The call depth is bounded by 4 × the number
    of tokens (every cycle of the mutually recursive parsers consumes at least one token), so this
    never runs out on any input. -/
private def ppFuel (ts : List PPToken) : Nat := 4 * ts.length + 8

mutual

private def parseExpr (fuel : Nat) (minP : Nat) (ts : List PPToken) : Option (IfAst × List PPToken) :=
  match fuel with
  | 0 => none
  | n + 1 =>
    match parseUnary n ts with
    | none => none
    | some (l, rest) => parseLoop n minP l rest

private def parseLoop (fuel : Nat) (minP : Nat) (l : IfAst) (ts : List PPToken) :
    Option (IfAst × List PPToken) :=
  match fuel with
  | 0 => none
  | n + 1 =>
    match ts with
    | [] => some (l, [])
    | t :: rest =>
      if t.kind == .punct then
        match binPrec t.text with
        | some (p, op) =>
          if p < minP then some (l, ts)
          else
            match parseExpr n (p + 1) rest with
            | none => none
            | some (r, rest1) => parseLoop n minP (IfAst.bin op l r) rest1
        | none => some (l, ts)
      else some (l, ts)

private def parseUnary (fuel : Nat) (ts : List PPToken) : Option (IfAst × List PPToken) :=
  match fuel with
  | 0 => none
  | n + 1 =>
    match ts with
    | [] => none
    | t :: rest =>
      if isPunct t "+" then parseUnary n rest
      else if isPunct t "-" then (parseUnary n rest).map (fun p => (IfAst.un .neg p.1, p.2))
      else if isPunct t "!" then (parseUnary n rest).map (fun p => (IfAst.un .not p.1, p.2))
      else if isPunct t "~" then (parseUnary n rest).map (fun p => (IfAst.un .compl p.1, p.2))
      else parsePrimary n ts

private def parsePrimary (fuel : Nat) (ts : List PPToken) : Option (IfAst × List PPToken) :=
  match fuel with
  | 0 => none
  | n + 1 =>
    match ts with
    | [] => none
    | t :: rest =>
      match t.kind with
      | .number => (parseIntConst t.text).map (fun v => (IfAst.val v, rest))
      | .charConst =>
        (charConstValue t.text).map (fun v => (IfAst.val ⟨BitVec.ofInt 64 v, false⟩, rest))
      | .ident =>
        let v : BitVec 64 := if t.text == "true" then 1 else 0
        some (IfAst.val ⟨v, false⟩, rest)
      | .punct =>
        if t.text == "(" then
          match parseCond n rest with
          | none => none
          | some (e, rest1) =>
            match rest1 with
            | t1 :: rest2 => if isPunct t1 ")" then some (e, rest2) else none
            | [] => none
        else none
      | _ => none

/-- `?:`, right associative; the middle expression is a full conditional. -/
private def parseCond (fuel : Nat) (ts : List PPToken) : Option (IfAst × List PPToken) :=
  match fuel with
  | 0 => none
  | n + 1 =>
    match parseExpr n 1 ts with
    | none => none
    | some (c, rest) =>
      match rest with
      | t :: rest1 =>
        if isPunct t "?" then
          match parseCond n rest1 with
          | none => none
          | some (t1, rest2) =>
            match rest2 with
            | t2 :: rest3 =>
              if isPunct t2 ":" then
                match parseCond n rest3 with
                | none => none
                | some (e2, rest4) => some (IfAst.ite c t1 e2, rest4)
              else none
            | [] => none
        else some (c, rest)
      | [] => some (c, [])

end

/-- Evaluate to the full value (used by tests and by `evalIfExpr`). -/
def evalIfValue (toks : Array PPToken) : CResult PPValue :=
  match parseCond (ppFuel toks.toList) toks.toList with
  | none => fail "#if: invalid constant expression"
  | some (ast, rest) =>
    match rest with
    | [] =>
      match evalAst ast with
      | some v => .ok v
      | none => fail "#if: division by zero or overflow in constant expression"
    | t :: _ => failAt t.loc "extra tokens after #if constant expression"

/-- Evaluate a controlling expression; `true` iff the value is nonzero. -/
def evalIfExpr (toks : Array PPToken) : CResult Bool :=
  match evalIfValue toks with
  | .ok v => .ok (v.bits != 0)
  | .error e => .error e

end C23.PP
