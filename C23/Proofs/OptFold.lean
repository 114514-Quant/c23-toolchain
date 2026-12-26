/-
  C23.Proofs.OptFold — proofs of the obligations of the owning task (see tasks_manifest.json and
  C23/Spec/Obligations.lean). Required theorem names: `C23.Proofs.<obligation>`.
-/
import C23.Spec.Obligations

namespace C23.Proofs
open C23 C23.IR C23.Opt C23.Spec

/-! ### Helper lemmas -/

/-- `1 ≠ 0` as bitvectors of any positive width. -/
theorem bv_one_ne_zero {w : Nat} (hw : 0 < w) : (BitVec.ofNat w 1) ≠ 0 := by
  intro h
  have h2 : (BitVec.ofNat w 1).toNat = (BitVec.ofNat w 0).toNat := congrArg BitVec.toNat h
  simp only [BitVec.toNat_ofNat, Nat.zero_mod] at h2
  have hmod : 1 % 2 ^ w = 1 := Nat.mod_eq_of_lt (Nat.one_lt_two_pow (by omega))
  rw [hmod] at h2
  omega

/-- `1 ≠ allOnes` for every width greater than one (`allOnes 1 = 1`). -/
theorem bv_one_ne_allOnes {w : Nat} (hw : 1 < w) : (BitVec.ofNat w 1) ≠ BitVec.allOnes w := by
  intro h
  have h2 : (BitVec.ofNat w 1).toNat = (BitVec.allOnes w).toNat := congrArg BitVec.toNat h
  simp only [BitVec.toNat_ofNat, BitVec.toNat_allOnes] at h2
  have hmod : 1 % 2 ^ w = 1 := Nat.mod_eq_of_lt (Nat.one_lt_two_pow (by omega))
  rw [hmod] at h2
  have h4 : 2 ^ 2 ≤ 2 ^ w := Nat.pow_le_pow_right (by omega) hw
  omega

/-- Bool form of `bv_one_ne_zero`, for the `y == 0` guards of the reference semantics. -/
theorem bv_one_beq_zero_false {w : Nat} (hw : 0 < w) : ((BitVec.ofNat w 1) == 0) = false := by
  cases hb : (BitVec.ofNat w 1) == 0 with
  | true => exact absurd (beq_iff_eq.mp hb) (bv_one_ne_zero hw)
  | false => rfl

/-- Bool form of `bv_one_ne_allOnes`, for the `INT_MIN / -1` guard of the reference semantics. -/
theorem bv_one_beq_allOnes_false {w : Nat} (hw : 1 < w) :
    ((BitVec.ofNat w 1) == BitVec.allOnes w) = false := by
  cases hb : (BitVec.ofNat w 1) == BitVec.allOnes w with
  | true => exact absurd (beq_iff_eq.mp hb) (bv_one_ne_allOnes hw)
  | false => rfl

/-! ### Obligations -/

/-- `foldConst` is *defined* as the reference semantics `Spec.evalIntBin`, so any value it
    returns is exactly the reference value. -/
theorem fold_sound : C23.Obl.fold_sound := by
  intro op w x y r h
  exact h

/-- Likewise, completeness for the always-defined operations is definitional. -/
theorem fold_total_basic : C23.Obl.fold_total_basic := by
  intro op w x y _
  rfl

/-- Every algebraic rewrite returned by `rightConstRewrite` computes, for every `x`, exactly
    the value the reference semantics assigns to `x op c`. -/
theorem rewrite_sound : C23.Obl.rewrite_sound := by
  intro op w c rw' x hw hrew
  cases op
  case add =>
    simp only [C23.Opt.rightConstRewrite] at hrew
    by_cases hc : c = 0
    · rw [if_pos hc] at hrew; injection hrew with h'; subst h'
      subst hc
      simp_all [C23.Spec.evalIntBin, C23.Opt.Rewrite.apply, BitVec.add_zero]
    · rw [if_neg hc] at hrew
      simp at hrew
  case sub =>
    simp only [C23.Opt.rightConstRewrite] at hrew
    by_cases hc : c = 0
    · rw [if_pos hc] at hrew; injection hrew with h'; subst h'
      subst hc
      simp_all [C23.Spec.evalIntBin, C23.Opt.Rewrite.apply, BitVec.sub_zero]
    · rw [if_neg hc] at hrew
      simp at hrew
  case mul =>
    simp only [C23.Opt.rightConstRewrite] at hrew
    by_cases hc0 : c = 0
    · rw [if_pos hc0] at hrew; injection hrew with h'; subst h'
      subst hc0
      simp_all [C23.Spec.evalIntBin, C23.Opt.Rewrite.apply, BitVec.mul_zero]
    · rw [if_neg hc0] at hrew
      by_cases hc1 : c = 1
      · rw [if_pos hc1] at hrew; injection hrew with h'; subst h'
        subst hc1
        simp_all [C23.Spec.evalIntBin, C23.Opt.Rewrite.apply, BitVec.mul_one]
      · rw [if_neg hc1] at hrew
        by_cases hcond : 2 ^ Nat.log2 c = c ∧ Nat.log2 c < w
        · rw [if_pos hcond] at hrew; injection hrew with h'; subst h'
          obtain ⟨h1, h2⟩ := hcond
          simp only [C23.Spec.evalIntBin, C23.Opt.Rewrite.apply]
          have hbit : BitVec.ofNat w c = BitVec.twoPow w (Nat.log2 c) := by
            apply BitVec.eq_of_toNat_eq
            simp only [BitVec.toNat_ofNat, BitVec.toNat_twoPow]
            rw [h1]
          rw [hbit, BitVec.mul_twoPow_eq_shiftLeft]
        · rw [if_neg hcond] at hrew
          simp at hrew
  case sdiv =>
    simp only [C23.Opt.rightConstRewrite] at hrew
    by_cases hcond : c = 1 ∧ 1 < w
    · rw [if_pos hcond] at hrew; injection hrew with h'; subst h'
      obtain ⟨hc1, hc2⟩ := hcond
      subst hc1
      simp only [C23.Spec.evalIntBin, C23.Opt.Rewrite.apply,
        bv_one_beq_zero_false hw, bv_one_beq_allOnes_false hc2]
      simp [BitVec.sdiv_one]
    · rw [if_neg hcond] at hrew
      simp at hrew
  case udiv =>
    simp only [C23.Opt.rightConstRewrite] at hrew
    by_cases hc1 : c = 1
    · rw [if_pos hc1] at hrew; injection hrew with h'; subst h'
      subst hc1
      simp only [C23.Spec.evalIntBin, C23.Opt.Rewrite.apply, bv_one_beq_zero_false hw]
      simp [BitVec.udiv_one]
    · rw [if_neg hc1] at hrew
      simp at hrew
  case and =>
    simp only [C23.Opt.rightConstRewrite] at hrew
    by_cases hc : c = 0
    · rw [if_pos hc] at hrew; injection hrew with h'; subst h'
      subst hc
      simp_all [C23.Spec.evalIntBin, C23.Opt.Rewrite.apply, BitVec.and_zero]
    · rw [if_neg hc] at hrew
      simp at hrew
  case or =>
    simp only [C23.Opt.rightConstRewrite] at hrew
    by_cases hc : c = 0
    · rw [if_pos hc] at hrew; injection hrew with h'; subst h'
      subst hc
      simp_all [C23.Spec.evalIntBin, C23.Opt.Rewrite.apply, BitVec.or_zero]
    · rw [if_neg hc] at hrew
      simp at hrew
  case xor =>
    simp only [C23.Opt.rightConstRewrite] at hrew
    by_cases hc : c = 0
    · rw [if_pos hc] at hrew; injection hrew with h'; subst h'
      subst hc
      simp_all [C23.Spec.evalIntBin, C23.Opt.Rewrite.apply, BitVec.xor_zero]
    · rw [if_neg hc] at hrew
      simp at hrew
  case shl =>
    simp only [C23.Opt.rightConstRewrite] at hrew
    by_cases hc : c = 0
    · rw [if_pos hc] at hrew; injection hrew with h'; subst h'
      subst hc
      simp_all [C23.Spec.evalIntBin, C23.Opt.Rewrite.apply, BitVec.shiftLeft_zero]
    · rw [if_neg hc] at hrew
      simp at hrew
  case srem => simp [C23.Opt.rightConstRewrite] at hrew
  case urem => simp [C23.Opt.rightConstRewrite] at hrew
  case lshr => simp [C23.Opt.rightConstRewrite] at hrew
  case ashr => simp [C23.Opt.rightConstRewrite] at hrew
  case fadd => simp [C23.Opt.rightConstRewrite] at hrew
  case fsub => simp [C23.Opt.rightConstRewrite] at hrew
  case fmul => simp [C23.Opt.rightConstRewrite] at hrew
  case fdiv => simp [C23.Opt.rightConstRewrite] at hrew

end C23.Proofs
