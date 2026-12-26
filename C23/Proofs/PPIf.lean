/-
  C23.Proofs.PPIf — proofs of the obligations of the owning task (see tasks_manifest.json and
  C23/Spec/Obligations.lean). Required theorem names: `C23.Proofs.<obligation>`.
  Obligations of W2-PPIF: `pp_add_bits`, `pp_unsigned_contagious`, `pp_div_zero`, `pp_cmp_signed_int`
  (evaluation of `#if` expressions agrees with the `BitVec 64` reference semantics).
-/
import C23.Spec.Obligations

namespace C23.Proofs

open C23.PP

theorem pp_add_bits : C23.Obl.pp_add_bits := by
  intro a b r h
  cases r
  simp only [ppBinOp, Option.some.injEq, PPValue.mk.injEq] at h
  exact h.1.symm

theorem pp_unsigned_contagious : C23.Obl.pp_unsigned_contagious := by
  intro a b r h
  cases r
  simp only [ppBinOp, Option.some.injEq, PPValue.mk.injEq] at h
  exact h.2.symm

theorem pp_div_zero : C23.Obl.pp_div_zero := by
  intro a b h
  simp [ppBinOp, h]

theorem pp_cmp_signed_int : C23.Obl.pp_cmp_signed_int := by
  intro a b r h
  cases r
  simp only [ppBinOp, Option.some.injEq, PPValue.mk.injEq] at h
  obtain ⟨hb, hu⟩ := h
  refine ⟨hu.symm, ?_⟩
  · rcases ppOfBool_cases _ with he | he
    · exact Or.inl (hb.symm.trans he)
    · exact Or.inr (hb.symm.trans he)

end C23.Proofs
