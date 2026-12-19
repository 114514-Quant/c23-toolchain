/-
  C23.Proofs.Lex — proofs of the obligations of task W2-LEX (see tasks_manifest.json and
  C23/Spec/Obligations.lean). Required theorem names: `C23.Proofs.<obligation>`.
-/
import C23.Spec.Obligations

namespace C23.Proofs

open C23.Lex.Utf8

/-! ### Helper lemmas: `decode` inverts each encoding form -/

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
  have hc23 : (isCont (UInt8.ofNat (0x80 + (n / 64) % 64)) && isCont (UInt8.ofNat (0x80 + n % 64)))
      = true := by simp [hc2, hc3]
  have hval : (0xE0 + n / 4096 - 0xE0) * 4096 + (0x80 + (n / 64) % 64 - 0x80) * 64
      + (0x80 + n % 64 - 0x80) = n := by omega
  have hcond : (decide n.isValidChar && decide (0x800 ≤ n)) = true := by simp [hvalid, h1]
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
  have hcond : (decide n.isValidChar && decide (0x10000 ≤ n)) = true := by simp [hvalid, h1]
  simp only [decode, hb1, hb2, hb3, hb4]
  simp only [if_neg (show ¬ (0xF0 + n / 262144 < 0x80) by omega)]
  simp only [dif_neg (show ¬ (0xC2 ≤ 0xF0 + n / 262144 ∧ 0xF0 + n / 262144 < 0xE0) by omega)]
  simp only [dif_neg (show ¬ (0xF0 + n / 262144 < 0xF0) by omega)]
  simp only [dif_pos (show 0xF0 + n / 262144 < 0xF5 by omega)]
  simp only [if_pos hc234, hval, if_pos hcond]

/-! ### Obligations -/

theorem utf8_roundtrip : C23.Obl.utf8_roundtrip := by
  intro c rest
  have hlt := val_toNat_lt c
  have hvalid := val_toNat_valid c
  by_cases h1 : c.val.toNat < 0x80
  · simp only [encode, if_pos h1, List.cons_append, List.nil_append]
    rw [decode_ascii _ _ h1, ofNat_val]
  by_cases h2 : c.val.toNat < 0x800
  · simp only [encode, if_neg h1, if_pos h2, List.cons_append, List.nil_append]
    rw [decode_two _ _ (by omega) h2, ofNat_val]
  by_cases h3 : c.val.toNat < 0x10000
  · simp only [encode, if_neg h1, if_neg h2, if_pos h3, List.cons_append, List.nil_append]
    rw [decode_three _ _ (by omega) h3 hvalid, ofNat_val]
  simp only [encode, if_neg h1, if_neg h2, if_neg h3, List.cons_append, List.nil_append]
  rw [decode_four _ _ (by omega) (by omega) hvalid, ofNat_val]

theorem utf8_length : C23.Obl.utf8_length := by
  intro c
  by_cases h1 : c.val.toNat < 0x80
  · simp only [encode, if_pos h1, List.length_cons, List.length_nil]
    exact ⟨by omega, by omega, ⟨fun _ => h1, fun _ => trivial⟩⟩
  have hlen : 2 ≤ (encode c).length ∧ (encode c).length ≤ 4 := by
    by_cases h2 : c.val.toNat < 0x800
    · simp only [encode, if_neg h1, if_pos h2, List.length_cons, List.length_nil]; omega
    · by_cases h3 : c.val.toNat < 0x10000
      · simp only [encode, if_neg h1, if_neg h2, if_pos h3, List.length_cons, List.length_nil]; omega
      · simp only [encode, if_neg h1, if_neg h2, if_neg h3, List.length_cons, List.length_nil]; omega
  refine ⟨by omega, by omega, ?_⟩
  exact ⟨fun hcon => absurd hcon (by omega), fun hcon => absurd hcon h1⟩

theorem utf16_roundtrip : C23.Obl.utf16_roundtrip := by
  intro c rest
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

end C23.Proofs
