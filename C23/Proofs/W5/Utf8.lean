/-
  C23.Proofs.W5Utf8 — Wave 5 proof reinforcement (task W5-PF-UTF8) for C23.Lex.Utf8.

  All statements are about the definitions of `C23/Lex/Utf8.lean` themselves
  (`encode`, `decode`, `encode16`, `decode16`), never about a rewritten copy:

  1. `utf8_decode_encode_roundtrip`  — `decode (encode c) = some (c, [])` for every `Char`
  2. `utf8_encode_length`            — encoded length 1–4 follows the code-point ranges
  3. `utf8_encode_length_bounds`     — the length is always between 1 and 4
  4. `utf8_encode_tail_cont`         — every byte after the lead is a continuation byte
  5. `utf8_decode_rejects_nonascii`  — `decode` of a single non-ASCII byte fails
  6. `utf8_encode_injective`         — `encode` is injective
  7. `utf16_decode_encode_roundtrip` — `decode16 (encode16 c) = some (c, [])`
  8. `utf16_encode16_length`         — 1 unit below U+10000, 2 (surrogate pair) above
  9. `utf16_decode16_rejects_trail`  — a lone trailing surrogate is rejected
-/

import C23.Lex.Utf8

namespace C23.Proofs

open C23.Lex.Utf8

/-! ## Helper lemmas: `decode` inverts each UTF-8 encoding form -/

/-- 1-byte form: ASCII. -/
theorem decode_ascii (n : Nat) (tl : List UInt8) (h : n < 0x80) :
    decode (UInt8.ofNat n :: tl) = some (Char.ofNat n, tl) := by
  simp only [decode, UInt8.toNat_ofNat]
  rw [Nat.mod_eq_of_lt (by omega : n < 256)]
  simp [h]

/-- 2-byte form. -/
theorem decode_two (n : Nat) (tl : List UInt8) (h1 : 0x80 ≤ n) (h2 : n < 0x800) :
    decode (UInt8.ofNat (0xC0 + n / 64) :: UInt8.ofNat (0x80 + n % 64) :: tl)
      = some (Char.ofNat n, tl) := by
  have hb1 : (UInt8.ofNat (0xC0 + n / 64)).toNat = 0xC0 + n / 64 := by
    rw [UInt8.toNat_ofNat]; omega
  have hb2 : (UInt8.ofNat (0x80 + n % 64)).toNat = 0x80 + n % 64 := by
    rw [UInt8.toNat_ofNat]; omega
  have hm : n % 64 < 64 := Nat.mod_lt _ (by omega)
  have hc : isCont (UInt8.ofNat (0x80 + n % 64)) = true := by
    simp only [isCont, hb2, Bool.and_eq_true, decide_eq_true_eq]
    exact ⟨by omega, by omega⟩
  have hval : (0xC0 + n / 64 - 0xC0) * 64 + (0x80 + n % 64 - 0x80) = n := by omega
  have hvalid : n.isValidChar := isValidChar_lt_d800 (by omega)
  simp only [decode, hb1, hb2]
  simp only [if_neg (show ¬ (0xC0 + n / 64 < 0x80) by omega)]
  simp only [dif_pos (show 0xC2 ≤ 0xC0 + n / 64 ∧ 0xC0 + n / 64 < 0xE0 by omega)]
  simp only [if_pos hc, hval, if_pos hvalid]

/-- 3-byte form. -/
theorem decode_three (n : Nat) (tl : List UInt8) (h1 : 0x800 ≤ n) (h2 : n < 0x10000)
    (hvalid : n.isValidChar) :
    decode (UInt8.ofNat (0xE0 + n / 4096) :: UInt8.ofNat (0x80 + (n / 64) % 64) ::
      UInt8.ofNat (0x80 + n % 64) :: tl) = some (Char.ofNat n, tl) := by
  have hb1 : (UInt8.ofNat (0xE0 + n / 4096)).toNat = 0xE0 + n / 4096 := by
    rw [UInt8.toNat_ofNat]; omega
  have hb2 : (UInt8.ofNat (0x80 + (n / 64) % 64)).toNat = 0x80 + (n / 64) % 64 := by
    rw [UInt8.toNat_ofNat]; omega
  have hb3 : (UInt8.ofNat (0x80 + n % 64)).toNat = 0x80 + n % 64 := by
    rw [UInt8.toNat_ofNat]; omega
  have hm : n % 64 < 64 := Nat.mod_lt _ (by omega)
  have hc2 : isCont (UInt8.ofNat (0x80 + (n / 64) % 64)) = true := by
    simp only [isCont, hb2, Bool.and_eq_true, decide_eq_true_eq]
    exact ⟨by omega, by omega⟩
  have hc3 : isCont (UInt8.ofNat (0x80 + n % 64)) = true := by
    simp only [isCont, hb3, Bool.and_eq_true, decide_eq_true_eq]
    exact ⟨by omega, by omega⟩
  have hc23 : (isCont (UInt8.ofNat (0x80 + (n / 64) % 64)) &&
      isCont (UInt8.ofNat (0x80 + n % 64))) = true := by simp [hc2, hc3]
  have hval : (0xE0 + n / 4096 - 0xE0) * 4096 + (0x80 + (n / 64) % 64 - 0x80) * 64
      + (0x80 + n % 64 - 0x80) = n := by omega
  have hcond : (decide n.isValidChar && decide (0x800 ≤ n)) = true := by
    simp [hvalid, h1]
  simp only [decode, hb1, hb2, hb3]
  simp only [if_neg (show ¬ (0xE0 + n / 4096 < 0x80) by omega)]
  simp only [dif_neg (show ¬ (0xC2 ≤ 0xE0 + n / 4096 ∧ 0xE0 + n / 4096 < 0xE0) by omega)]
  simp only [dif_pos (show 0xE0 + n / 4096 < 0xF0 by omega)]
  simp only [if_pos hc23, hval, if_pos hcond]

/-- 4-byte form. -/
theorem decode_four (n : Nat) (tl : List UInt8) (h1 : 0x10000 ≤ n) (h2 : n < 0x110000)
    (hvalid : n.isValidChar) :
    decode (UInt8.ofNat (0xF0 + n / 262144) :: UInt8.ofNat (0x80 + (n / 4096) % 64) ::
      UInt8.ofNat (0x80 + (n / 64) % 64) :: UInt8.ofNat (0x80 + n % 64) :: tl)
      = some (Char.ofNat n, tl) := by
  have hb1 : (UInt8.ofNat (0xF0 + n / 262144)).toNat = 0xF0 + n / 262144 := by
    rw [UInt8.toNat_ofNat]; omega
  have hb2 : (UInt8.ofNat (0x80 + (n / 4096) % 64)).toNat = 0x80 + (n / 4096) % 64 := by
    rw [UInt8.toNat_ofNat]; omega
  have hb3 : (UInt8.ofNat (0x80 + (n / 64) % 64)).toNat = 0x80 + (n / 64) % 64 := by
    rw [UInt8.toNat_ofNat]; omega
  have hb4 : (UInt8.ofNat (0x80 + n % 64)).toNat = 0x80 + n % 64 := by
    rw [UInt8.toNat_ofNat]; omega
  have hm : n % 64 < 64 := Nat.mod_lt _ (by omega)
  have hc2 : isCont (UInt8.ofNat (0x80 + (n / 4096) % 64)) = true := by
    simp only [isCont, hb2, Bool.and_eq_true, decide_eq_true_eq]
    exact ⟨by omega, by omega⟩
  have hc3 : isCont (UInt8.ofNat (0x80 + (n / 64) % 64)) = true := by
    simp only [isCont, hb3, Bool.and_eq_true, decide_eq_true_eq]
    exact ⟨by omega, by omega⟩
  have hc4 : isCont (UInt8.ofNat (0x80 + n % 64)) = true := by
    simp only [isCont, hb4, Bool.and_eq_true, decide_eq_true_eq]
    exact ⟨by omega, by omega⟩
  have hc234 : (isCont (UInt8.ofNat (0x80 + (n / 4096) % 64)) &&
      isCont (UInt8.ofNat (0x80 + (n / 64) % 64)) && isCont (UInt8.ofNat (0x80 + n % 64)))
      = true := by simp [hc2, hc3, hc4]
  have hval : (0xF0 + n / 262144 - 0xF0) * 262144 + (0x80 + (n / 4096) % 64 - 0x80) * 4096
      + (0x80 + (n / 64) % 64 - 0x80) * 64 + (0x80 + n % 64 - 0x80) = n := by omega
  have hcond : (decide n.isValidChar && decide (0x10000 ≤ n)) = true := by
    simp [hvalid, h1]
  simp only [decode, hb1, hb2, hb3, hb4]
  simp only [if_neg (show ¬ (0xF0 + n / 262144 < 0x80) by omega)]
  simp only [dif_neg (show ¬ (0xC2 ≤ 0xF0 + n / 262144 ∧ 0xF0 + n / 262144 < 0xE0) by omega)]
  simp only [dif_neg (show ¬ (0xF0 + n / 262144 < 0xF0) by omega)]
  simp only [dif_pos (show 0xF0 + n / 262144 < 0xF5 by omega)]
  simp only [if_pos hc234, hval, if_pos hcond]

/-! ## Main theorems — UTF-8 -/

/-- **Roundtrip**: decoding the encoding of any `Char` returns the character and no rest. -/
theorem utf8_decode_encode_roundtrip (c : Char) : decode (encode c) = some (c, []) := by
  have hlt := val_toNat_lt c
  have hvalid := val_toNat_valid c
  by_cases h1 : c.val.toNat < 0x80
  · simp only [encode, if_pos h1, List.cons_append, List.nil_append]
    rw [decode_ascii _ _ h1, ofNat_val]
  by_cases h2 : c.val.toNat < 0x800
  · simp only [encode, if_neg h1, if_pos h2, List.cons_append, List.nil_append]
    rw [decode_two _ _ (by omega) h2, ofNat_val]
  · simp only [encode, if_neg h1, if_neg h2, List.cons_append, List.nil_append]
    by_cases h3 : c.val.toNat < 0x10000
    · rw [if_pos h3, decode_three _ _ (by omega) h3 hvalid, ofNat_val]
    · rw [if_neg h3, decode_four _ _ (by omega) (by omega) hvalid, ofNat_val]

/-- **Length vs. code-point range**: 1 byte below U+0080, 2 below U+0800, 3 below U+10000,
    4 above — exactly the UTF-8 length table. -/
theorem utf8_encode_length (c : Char) :
    (encode c).length =
      if c.val.toNat < 0x80 then 1
      else if c.val.toNat < 0x800 then 2
      else if c.val.toNat < 0x10000 then 3 else 4 := by
  by_cases h1 : c.val.toNat < 0x80
  · simp only [encode, if_pos h1, List.length_cons, List.length_nil, if_pos h1]
  by_cases h2 : c.val.toNat < 0x800
  · simp only [encode, if_neg h1, if_pos h2, List.length_cons, List.length_nil, if_neg h1,
      if_pos h2]
  by_cases h3 : c.val.toNat < 0x10000
  · simp only [encode, if_neg h1, if_neg h2, if_pos h3, List.length_cons, List.length_nil,
      if_pos h3]
  · simp only [encode, if_neg h1, if_neg h2, if_neg h3, List.length_cons, List.length_nil]

/-- The encoded length is always one of 1–4 (a corollary of the range table). -/
theorem utf8_encode_length_bounds (c : Char) :
    1 ≤ (encode c).length ∧ (encode c).length ≤ 4 := by
  have h := utf8_encode_length c
  by_cases h1 : c.val.toNat < 0x80
  · simp only [h, if_pos h1]
    exact ⟨by omega, by omega⟩
  by_cases h2 : c.val.toNat < 0x800
  · simp only [h, if_neg h1, if_pos h2]
    exact ⟨by omega, by omega⟩
  by_cases h3 : c.val.toNat < 0x10000
  · simp only [h, if_neg h1, if_neg h2, if_pos h3]
    exact ⟨by omega, by omega⟩
  · simp only [h, if_neg h1, if_neg h2, if_neg h3]
    exact ⟨by omega, by omega⟩

/-! ## Continuation bytes and rejection -/

/-- **Continuation bytes**: every byte of `encode c` after the lead byte has the shape
    `10xxxxxx`. -/
theorem utf8_encode_tail_cont (c : Char) : ∀ b ∈ (encode c).drop 1, isCont b = true := by
  have hmod : c.val.toNat % 64 < 64 := Nat.mod_lt _ (by omega)
  have hmod2 : (c.val.toNat / 64) % 64 < 64 := Nat.mod_lt _ (by omega)
  have hmod3 : (c.val.toNat / 4096) % 64 < 64 := Nat.mod_lt _ (by omega)
  by_cases h1 : c.val.toNat < 0x80
  · simp [encode, if_pos h1]
  by_cases h2 : c.val.toNat < 0x800
  · have henc : encode c = [UInt8.ofNat (0xC0 + c.val.toNat / 64),
        UInt8.ofNat (0x80 + c.val.toNat % 64)] := by
      simp [encode, if_neg h1, if_pos h2]
    rw [henc]
    intro b hb
    simp at hb
    obtain rfl := hb
    have hb' : (UInt8.ofNat (0x80 + c.val.toNat % 64)).toNat
        = 0x80 + c.val.toNat % 64 := by
      rw [UInt8.toNat_ofNat]; omega
    simp only [isCont, hb', Bool.and_eq_true, decide_eq_true_eq]
    exact ⟨by omega, by omega⟩
  by_cases h4 : c.val.toNat < 0x10000
  · have henc : encode c = [UInt8.ofNat (0xE0 + c.val.toNat / 4096),
        UInt8.ofNat (0x80 + (c.val.toNat / 64) % 64),
        UInt8.ofNat (0x80 + c.val.toNat % 64)] := by
      simp [encode, if_neg h1, if_neg h2, if_pos h4]
    rw [henc]
    intro b hb
    simp at hb
    rcases hb with rfl | rfl
    · have hb' : (UInt8.ofNat (0x80 + (c.val.toNat / 64) % 64)).toNat
          = 0x80 + (c.val.toNat / 64) % 64 := by
        rw [UInt8.toNat_ofNat]; omega
      simp only [isCont, hb', Bool.and_eq_true, decide_eq_true_eq]
      exact ⟨by omega, by omega⟩
    · have hb' : (UInt8.ofNat (0x80 + c.val.toNat % 64)).toNat
          = 0x80 + c.val.toNat % 64 := by
        rw [UInt8.toNat_ofNat]; omega
      simp only [isCont, hb', Bool.and_eq_true, decide_eq_true_eq]
      exact ⟨by omega, by omega⟩
  · have henc : encode c = [UInt8.ofNat (0xF0 + c.val.toNat / 262144),
        UInt8.ofNat (0x80 + c.val.toNat / 4096 % 64),
        UInt8.ofNat (0x80 + (c.val.toNat / 64) % 64),
        UInt8.ofNat (0x80 + c.val.toNat % 64)] := by
      simp [encode, if_neg h1, if_neg h2, if_neg h4]
    rw [henc]
    intro b hb
    simp at hb
    rcases hb with rfl | rfl | rfl
    · have hb' : (UInt8.ofNat (0x80 + c.val.toNat / 4096 % 64)).toNat
          = 0x80 + c.val.toNat / 4096 % 64 := by
        rw [UInt8.toNat_ofNat]; omega
      simp only [isCont, hb', Bool.and_eq_true, decide_eq_true_eq]
      exact ⟨by omega, by omega⟩
    · have hb' : (UInt8.ofNat (0x80 + (c.val.toNat / 64) % 64)).toNat
          = 0x80 + (c.val.toNat / 64) % 64 := by
        rw [UInt8.toNat_ofNat]; omega
      simp only [isCont, hb', Bool.and_eq_true, decide_eq_true_eq]
      exact ⟨by omega, by omega⟩
    · have hb' : (UInt8.ofNat (0x80 + c.val.toNat % 64)).toNat
          = 0x80 + c.val.toNat % 64 := by
        rw [UInt8.toNat_ofNat]; omega
      simp only [isCont, hb', Bool.and_eq_true, decide_eq_true_eq]
      exact ⟨by omega, by omega⟩

/-- A single non-ASCII byte is never a complete UTF-8 sequence: `decode` fails. -/
theorem utf8_decode_rejects_nonascii (b : UInt8) (h : 0x80 ≤ b.toNat) :
    decode [b] = none := by
  show decode (b :: []) = none
  simp only [decode]
  split
  · omega
  · split
    · rfl
    · split
      · rfl
      · split
        · rfl
        · rfl

/-- **Injectivity**: `encode` is injective (it is inverted by `decode`). -/
theorem utf8_encode_injective (c c' : Char) (h : encode c = encode c') : c = c' := by
  have h1 := utf8_decode_encode_roundtrip c
  have h2 := utf8_decode_encode_roundtrip c'
  rw [← h] at h2
  rw [h1] at h2
  simpa [Option.some.injEq, Prod.mk.injEq] using h2

/-! ## Main theorems — UTF-16 -/

/-- **Roundtrip**: decoding the UTF-16 encoding of any `Char` returns the character. -/
theorem utf16_decode_encode_roundtrip (c : Char) : decode16 (encode16 c) = some (c, []) := by
  have hlt := val_toNat_lt c
  have hvalid := val_toNat_valid c
  simp only [Nat.isValidChar] at hvalid
  by_cases h : c.val.toNat < 0x10000
  · simp only [encode16, if_pos h, List.cons_append, List.nil_append, decode16]
    rw [dif_pos (show c.val.toNat < 0xD800 ∨ (0xDFFF < c.val.toNat ∧ c.val.toNat < 0x10000)
        by omega)]
    rw [ofNat_val]
  · simp only [encode16, if_neg h, List.cons_append, List.nil_append, decode16]
    rw [dif_neg (show ¬ (0xD800 + (c.val.toNat - 0x10000) / 1024 < 0xD800 ∨
        (0xDFFF < 0xD800 + (c.val.toNat - 0x10000) / 1024 ∧
          0xD800 + (c.val.toNat - 0x10000) / 1024 < 0x10000)) by omega)]
    rw [dif_pos (show 0xD800 ≤ 0xD800 + (c.val.toNat - 0x10000) / 1024 ∧
        0xD800 + (c.val.toNat - 0x10000) / 1024 ≤ 0xDBFF by omega)]
    rw [dif_pos (show 0xDC00 ≤ 0xDC00 + (c.val.toNat - 0x10000) % 1024 ∧
        0xDC00 + (c.val.toNat - 0x10000) % 1024 ≤ 0xDFFF by omega)]
    have hval : 0x10000 + (0xD800 + (c.val.toNat - 0x10000) / 1024 - 0xD800) * 1024
        + (0xDC00 + (c.val.toNat - 0x10000) % 1024 - 0xDC00) = c.val.toNat := by omega
    rw [hval, ofNat_val]

/-- **Length vs. code-point range**: one unit below U+10000, a surrogate pair above. -/
theorem utf16_encode16_length (c : Char) :
    (encode16 c).length = if c.val.toNat < 0x10000 then 1 else 2 := by
  by_cases h : c.val.toNat < 0x10000
  · simp [encode16, if_pos h]
  · simp [encode16, if_neg h]

/-- A lone trailing surrogate is never a valid UTF-16 start. -/
theorem utf16_decode16_rejects_trail (u : Nat) (us : List Nat)
    (h1 : 0xDC00 ≤ u) (h2 : u ≤ 0xDFFF) : decode16 (u :: us) = none := by
  simp only [decode16]
  rw [dif_neg (show ¬ (u < 0xD800 ∨ (0xDFFF < u ∧ u < 0x10000)) by omega),
      dif_neg (show ¬ (0xD800 ≤ u ∧ u ≤ 0xDBFF) by omega)]

#print axioms decode_ascii
#print axioms decode_two
#print axioms decode_three
#print axioms decode_four
#print axioms utf8_decode_encode_roundtrip
#print axioms utf8_encode_length
#print axioms utf8_encode_length_bounds
#print axioms utf8_encode_tail_cont
#print axioms utf8_decode_rejects_nonascii
#print axioms utf8_encode_injective
#print axioms utf16_decode_encode_roundtrip
#print axioms utf16_encode16_length
#print axioms utf16_decode16_rejects_trail

end C23.Proofs
