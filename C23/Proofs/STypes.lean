/-
  C23.Proofs.STypes — proofs of the W2-STYPES obligations (integer promotions and usual
  arithmetic conversions, §6.3.1.1 / §6.3.1.8). The statements are LOCKED in
  C23/Spec/Obligations.lean; required theorem names: `C23.Proofs.<obligation>`.
-/
import C23.Spec.Obligations

namespace C23.Proofs

open C23
open C23.Sema

/-! ### Helper lemmas -/

/-- `IntKind.toUnsigned` preserves the conversion rank (§6.2.5p6). -/
theorem rank_toUnsigned (k : IntKind) : k.toUnsigned.rank = k.rank := by
  cases k <;> rfl

/-- The common type of two same-signedness kinds has at least both ranks. -/
theorem uacSameSign_rank_ge (a b : IntKind) :
    a.rank ≤ (uacSameSign a b).rank ∧ b.rank ≤ (uacSameSign a b).rank := by
  unfold uacSameSign
  split
  · omega
  · omega

/-- The common type of a signed and an unsigned kind has at least both ranks. -/
theorem uacMixed_rank_ge (s u : IntKind) :
    s.rank ≤ (uacMixed s u).rank ∧ u.rank ≤ (uacMixed s u).rank := by
  unfold uacMixed
  split
  · omega
  · split
    · omega
    · rw [rank_toUnsigned]; omega

/-- The common type of two integer kinds has at least both ranks. -/
theorem uacInt_rank_ge (a b : IntKind) :
    a.rank ≤ (uacInt a b).rank ∧ b.rank ≤ (uacInt a b).rank := by
  unfold uacInt
  split
  · next h => subst h; omega
  · split
    · exact uacSameSign_rank_ge a b
    · split
      · exact uacMixed_rank_ge a b
      · exact (uacMixed_rank_ge b a).symm

/-! ### Obligations -/

/-- `Obl.promote_idem`: the integer promotion is idempotent. -/
theorem promote_idem : Obl.promote_idem := fun k => by
  cases k <;> simp [integerPromote]

/-- `Obl.promote_small`: standard kinds of rank below `int` promote to `int`. -/
theorem promote_small : Obl.promote_small := fun k h1 h2 => by
  cases k <;> simp_all [integerPromote, IntKind.rank, IntKind.isBitInt]

/-- `Obl.promote_large_id`: kinds of rank ≥ `int` and bit-precise kinds are unchanged. -/
theorem promote_large_id : Obl.promote_large_id := fun k h => by
  cases k <;> simp_all [integerPromote, IntKind.rank, IntKind.isBitInt]

set_option maxHeartbeats 10000000 in
/-- `_BitInt` × `_BitInt` commutes (proved with the sign flags concrete). -/
theorem uacInt_bitInt_bitInt_comm (s₁ s₂ : Bool) (w₁ w₂ : Nat) :
    uacInt (.bitInt s₁ w₁) (.bitInt s₂ w₂) = uacInt (.bitInt s₂ w₂) (.bitInt s₁ w₁) := by
  cases s₁ <;> cases s₂ <;>
    simp [uacInt, uacSameSign, uacMixed, IntKind.isSigned, IntKind.rank, IntKind.width,
      IntKind.size, IntKind.toUnsigned] <;>
    (repeat' split) <;> (first | omega | rfl | (subst_vars; rfl))

set_option maxHeartbeats 10000000 in
/-- `Obl.uac_comm`: the usual arithmetic conversions are commutative. -/
theorem uac_comm : Obl.uac_comm := by
  intro a b
  cases a <;> cases b <;> simp only [usualArith]
  · rename_i x y
    cases x <;> cases y <;>
      simp only [integerPromote] <;>
      first
        -- `_BitInt` × `_BitInt` handled by the dedicated lemma
        | exact congrArg ArithType.int (uacInt_bitInt_bitInt_comm _ _ _ _)
        | simp [uacInt, uacSameSign, uacMixed, IntKind.isSigned, IntKind.rank, IntKind.width,
            IntKind.size, IntKind.toUnsigned] <;>
          (repeat' split) <;> (first | omega | rfl | (subst_vars; rfl))
  · -- float / float: the floating ladder is symmetric (ranks are distinct)
    simp [FloatKind.rank] <;> (repeat' split) <;> (first | omega | rfl | (subst_vars; rfl))

/-- `Obl.uac_int_rank`: the common integer type has at least both promoted ranks. -/
theorem uac_int_rank : Obl.uac_int_rank := fun a b => by
  have h := uacInt_rank_ge (integerPromote a) (integerPromote b)
  exact ⟨uacInt (integerPromote a) (integerPromote b), rfl, h.1, h.2⟩

/-- `Obl.uac_float`: a floating operand determines the common floating type. -/
theorem uac_float : Obl.uac_float := fun f k => by
  simp [usualArith]

/-- `Obl.uac_same_sign`: same signedness after promotion → the greater-rank kind. -/
theorem uac_same_sign : Obl.uac_same_sign := fun a b hs hr => by
  have h1 : uacInt (integerPromote a) (integerPromote b) = integerPromote a := by
    unfold uacInt
    split
    · rfl
    · split
      · unfold uacSameSign
        split
        · rfl
        · omega
      · simp_all
  simp only [usualArith]
  exact congrArg ArithType.int h1

end C23.Proofs
