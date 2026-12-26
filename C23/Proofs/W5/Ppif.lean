/-
  C23.Proofs.W5.Ppif — Wave 5 proof reinforcement (task W5-PF-PPIF) for C23.PP.IfExpr.

  Every statement is about the definitions of `C23/PP/IfExpr.lean` themselves
  (`ppBinOp`, `ppOfBool`, `PPValue`), never about a rewritten copy:

  1. `ppif_ppOfBool_01`      — the value of `ppOfBool` is the 64-bit pattern of 0 or of 1.
  2. `ppif_ppOfBool_val`     — anything computed through `ppOfBool` is the 0/1 pattern.
  3. `ppif_add_bits`         — `#if` addition is 64-bit modular (two's-complement) addition,
                               signedness follows the usual arithmetic conversions.
  4. `ppif_sub_bits`         — same for subtraction.
  5. `ppif_mul_bits`         — same for multiplication.
  6. `ppif_div_mod_zero`     — division and remainder by zero are rejected (`none`).
  7. `ppif_div_ovf_rejected` — signed overflow of `/` (`intmax_t` min / −1) is rejected.
  8. `ppif_div_unsigned`     — with an unsigned operand, `/` is unsigned division.
  9. `ppif_cmp_01`           — every comparison/logical operator yields the signed 0/1 pattern.
  10. `ppif_logAnd_01`       — `0 && x` evaluates to the signed 0 pattern.
-/

import C23.PP.IfExpr

namespace C23.Proofs

open C23.PP

/-! ## `ppOfBool` -/

/-- The value of `ppOfBool` is always the 64-bit pattern of `0` or of `1`. -/
theorem ppif_ppOfBool_01 (b : Bool) : ppOfBool b = 0 ∨ ppOfBool b = 1 :=
  ppOfBool_cases b

/-- Anything computed through `ppOfBool` is the 64-bit pattern of `0` or of `1`. -/
theorem ppOfBool_val (p : Bool) (w : BitVec 64) (h : ppOfBool p = w) :
    w = 0 ∨ w = 1 := by
  rcases ppOfBool_cases p with he | he
  · exact Or.inl (h.symm.trans he)
  · exact Or.inr (h.symm.trans he)

/-- `ppOfBool` is the identity on the two Boolean patterns: `ppOfBool true = 1`. -/
theorem ppif_ppOfBool_true : ppOfBool true = 1 := by rfl

/-- `ppOfBool` is the identity on the two Boolean patterns: `ppOfBool false = 0`. -/
theorem ppif_ppOfBool_false : ppOfBool false = 0 := by rfl

/-! ## Addition, subtraction, multiplication: 64-bit wraparound -/

/-- `#if` addition: the 64-bit pattern is the modular (two's-complement) sum, and the result
    is unsigned exactly when either operand is unsigned (usual arithmetic conversions). -/
theorem ppif_add_bits (a b : PPValue) :
    ppBinOp .add a b = some ⟨a.bits + b.bits, a.unsigned || b.unsigned⟩ := by
  rfl

/-- Same for subtraction: 64-bit modular difference, unsignedness contagious. -/
theorem ppif_sub_bits (a b : PPValue) :
    ppBinOp .sub a b = some ⟨a.bits - b.bits, a.unsigned || b.unsigned⟩ := by
  rfl

/-- Same for multiplication: 64-bit modular product, unsignedness contagious. -/
theorem ppif_mul_bits (a b : PPValue) :
    ppBinOp .mul a b = some ⟨a.bits * b.bits, a.unsigned || b.unsigned⟩ := by
  rfl

/-! ## Division and remainder: the error cases -/

/-- Division and remainder by zero are rejected: `ppBinOp` returns `none` (§6.5.5). -/
theorem ppif_div_mod_zero (a : PPValue) (u : Bool) :
    ppBinOp .div a ⟨0, u⟩ = none ∧ ppBinOp .mod a ⟨0, u⟩ = none := by
  simp [ppBinOp]

/-- Signed overflow of `/`: the minimum `intmax_t` divided by −1 is rejected instead of
    wrapping (§6.5.5 undefined behaviour made an error). -/
theorem ppif_div_ovf_rejected :
    ppBinOp .div ⟨BitVec.intMin 64, false⟩ ⟨BitVec.allOnes 64, false⟩ = none := by
  decide

/-- With an unsigned operand, `/` is unsigned division and the result is unsigned. -/
theorem ppif_div_unsigned (a b : PPValue) (hu : (a.unsigned || b.unsigned) = true)
    (r : PPValue) (h : ppBinOp .div a b = some r) :
    r.bits = a.bits / b.bits ∧ r.unsigned = true := by
  simp only [ppBinOp] at h
  by_cases hb0 : b.bits = 0
  · exact absurd h (by simp [hb0])
  · rw [if_neg hb0, if_pos hu] at h
    obtain ⟨h1, h2⟩ := PPValue.mk.inj (Option.some.inj h)
    exact ⟨h1.symm, h2.symm⟩

/-! ## Comparisons and logical operators -/

/-- Every comparison and logical operator yields the signed 0/1 pattern. -/
theorem ppif_cmp_01 (op : PPBinOp) (a b : PPValue) (r : PPValue)
    (h : ppBinOp op a b = some r)
    (hop : op = .lt ∨ op = .gt ∨ op = .le ∨ op = .ge ∨ op = .eq ∨
      op = .ne ∨ op = .logAnd ∨ op = .logOr) :
    (r.bits = 0 ∨ r.bits = 1) ∧ r.unsigned = false := by
  rcases hop with rfl | rfl | rfl | rfl | rfl | rfl | rfl | rfl
  all_goals
    simp only [ppBinOp] at h
    obtain ⟨h1, h2⟩ := PPValue.mk.inj (Option.some.inj h)
    exact ⟨ppOfBool_val _ _ h1, h2.symm⟩

/-- `0 && x` is `0`: the logical operators evaluate to the signed 0/1 pattern. -/
theorem ppif_logAnd_01 (b : PPValue) (u : Bool) :
    ppBinOp .logAnd ⟨0, u⟩ b = some ⟨0, false⟩ := by
  simp [ppBinOp, ppOfBool]

#print axioms ppif_ppOfBool_01
#print axioms ppOfBool_val
#print axioms ppif_ppOfBool_true
#print axioms ppif_ppOfBool_false
#print axioms ppif_add_bits
#print axioms ppif_sub_bits
#print axioms ppif_mul_bits
#print axioms ppif_div_mod_zero
#print axioms ppif_div_ovf_rejected
#print axioms ppif_div_unsigned
#print axioms ppif_cmp_01
#print axioms ppif_logAnd_01

end C23.Proofs
