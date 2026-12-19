/-
  C23.Lex.Utf8 — UTF-8 / UTF-16 encoding of Unicode scalar values (used for u8/u/U/L literals,
  UCNs and `<uchar.h>` reference behaviour).

  OWNER: task W2-LEX (see tasks_manifest.json). Proof obligations: see C23/Spec/Obligations.lean
  (`Obl.utf8_roundtrip`, `Obl.utf8_length`, `Obl.utf16_roundtrip`), proved in C23/Proofs/Lex.lean.

  Design notes (for the proofs): encoding is defined purely with `/` and `%` by the constants
  64 / 4096 / 262144, so `omega` can reason about the byte values; decoding checks the strict
  UTF-8 lead/continuation ranges and rejects overlong forms and surrogates by requiring the
  reconstructed scalar to be a valid scalar (`Nat.isValidChar`) and, for 3/4-byte forms, at
  least the minimal value for that length.
-/
import C23.Core.Basic

namespace C23.Lex.Utf8

/-! ## Facts about `Char` and its scalar value -/

/-- Every `Char` carries a valid scalar value. -/
theorem val_toNat_valid (c : Char) : c.val.toNat.isValidChar := c.valid

/-- The scalar value of a `Char` is below U+110000. -/
theorem val_toNat_lt (c : Char) : c.val.toNat < 0x110000 := by
  have h : c.val.toNat.isValidChar := val_toNat_valid c
  simp [Nat.isValidChar] at h
  omega

/-- The scalar value of `Char.ofNat n` for a valid `n`. -/
theorem val_toNat_ofNat {n : Nat} (h : n.isValidChar) : (Char.ofNat n).val.toNat = n := by
  have hlt : n < 0x110000 := by
    simp [Nat.isValidChar] at h
    omega
  simp [Char.ofNat, h, Char.ofNatAux, UInt32.ofNat_toNat]

/-- `Char.ofNat n` builds the `Char` whose scalar value is `n` (for valid `n`). -/
theorem ofNat_val (c : Char) : Char.ofNat c.val.toNat = c := by
  have hv : c.val.toNat.isValidChar := c.valid
  have he : UInt32.ofNat c.val.toNat = c.val := UInt32.ofNat_toNat
  simp only [Char.ofNat, dif_pos hv, Char.ofNatAux, he]
  rfl

/-- Validity of a scalar value below the surrogate block. -/
theorem isValidChar_lt_d800 {n : Nat} (h : n < 0xD800) : n.isValidChar := by
  simp [Nat.isValidChar]
  omega

/-- Validity of a scalar value above the surrogate block. -/
theorem isValidChar_gt_dfff {n : Nat} (h1 : 0xDFFF < n) (h2 : n < 0x110000) : n.isValidChar := by
  simp [Nat.isValidChar]
  omega

/-! ## UTF-8 encoding -/

/-- Encode a Unicode scalar value (`c.val`, never a surrogate) as 1–4 UTF-8 bytes. -/
def encode (c : Char) : List UInt8 :=
  let n := c.val.toNat
  if n < 0x80 then
    [UInt8.ofNat n]
  else if n < 0x800 then
    [UInt8.ofNat (0xC0 + n / 64), UInt8.ofNat (0x80 + n % 64)]
  else if n < 0x10000 then
    [UInt8.ofNat (0xE0 + n / 4096), UInt8.ofNat (0x80 + (n / 64) % 64),
      UInt8.ofNat (0x80 + n % 64)]
  else
    [UInt8.ofNat (0xF0 + n / 262144), UInt8.ofNat (0x80 + (n / 4096) % 64),
      UInt8.ofNat (0x80 + (n / 64) % 64), UInt8.ofNat (0x80 + n % 64)]

/-- A UTF-8 continuation byte: `10xxxxxx`. -/
def isCont (b : UInt8) : Bool := 0x80 ≤ b.toNat && b.toNat < 0xC0

/-- Decode one scalar value from the front of `bs`; return it and the remaining bytes.
    Rejects overlong forms, surrogates (U+D800..U+DFFF), values > U+10FFFF and truncated input. -/
def decode (bs : List UInt8) : Option (Char × List UInt8) :=
  match bs with
  | [] => none
  | b :: tl =>
    let v := b.toNat
    if v < 0x80 then
      some (Char.ofNat v, tl)
    else if hv : 0xC2 ≤ v ∧ v < 0xE0 then
      match tl with
      | c :: tl' =>
        if isCont c then
          let n := (v - 0xC0) * 64 + (c.toNat - 0x80)
          if n.isValidChar then some (Char.ofNat n, tl') else none
        else none
      | [] => none
    else if hv : v < 0xF0 then
      match tl with
      | c :: tl' => match tl' with
        | d :: tl'' =>
          if isCont c && isCont d then
            let n := (v - 0xE0) * 4096 + (c.toNat - 0x80) * 64 + (d.toNat - 0x80)
            if n.isValidChar && 0x800 ≤ n then some (Char.ofNat n, tl'') else none
          else none
        | [] => none
      | [] => none
    else if hv : v < 0xF5 then
      match tl with
      | c :: tl' => match tl' with
        | d :: tl'' => match tl'' with
          | e :: tl3 =>
            if isCont c && isCont d && isCont e then
              let n := (v - 0xF0) * 262144 + (c.toNat - 0x80) * 4096 +
                (d.toNat - 0x80) * 64 + (e.toNat - 0x80)
              if n.isValidChar && 0x10000 ≤ n then some (Char.ofNat n, tl3) else none
            else none
          | [] => none
        | [] => none
      | [] => none
    else none

/-! ## UTF-16 -/

/-- Encode as UTF-16 code units (1 unit for BMP, surrogate pair otherwise). -/
def encode16 (c : Char) : List Nat :=
  let n := c.val.toNat
  if n < 0x10000 then
    [n]
  else
    [0xD800 + (n - 0x10000) / 1024, 0xDC00 + (n - 0x10000) % 1024]

/-- Decode one scalar value from UTF-16 code units. -/
def decode16 (us : List Nat) : Option (Char × List Nat) :=
  match us with
  | [] => none
  | u :: tl =>
    if hu : u < 0xD800 ∨ (0xDFFF < u ∧ u < 0x10000) then
      some (Char.ofNat u, tl)
    else if hv : 0xD800 ≤ u ∧ u ≤ 0xDBFF then
      match tl with
      | u2 :: tl' =>
        if h2 : 0xDC00 ≤ u2 ∧ u2 ≤ 0xDFFF then
          some (Char.ofNat (0x10000 + (u - 0xD800) * 1024 + (u2 - 0xDC00)), tl')
        else none
      | [] => none
    else none

end C23.Lex.Utf8
