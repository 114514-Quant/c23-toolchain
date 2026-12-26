/-
  C23.Proofs.IRVerify — proofs of the obligations of the owning task (see tasks_manifest.json and
  C23/Spec/Obligations.lean). Required theorem names: `C23.Proofs.<obligation>`.
-/
import C23.Spec.Obligations

namespace C23.Proofs

/-- `C23.IR.checkStructure` returns `.ok ()` only when the LOCKED structural predicates hold. -/
theorem checkStructure_ok (f : C23.IR.Func) (h : C23.IR.checkStructure f = .ok ()) :
    C23.Spec.labelsUnique f = true ∧ C23.Spec.branchTargetsExist f = true := by
  unfold C23.IR.checkStructure at h
  split at h
  · simp at h
  · split at h
    · split at h
      · exact ⟨by assumption, by assumption⟩
      · simp at h
    · simp at h

/-- `verifyFunc` runs `checkStructure` first and propagates its error, so a successful
    verification implies the LOCKED structural predicates. -/
theorem checkStructure_of_verify (m : C23.IR.Module) (f : C23.IR.Func)
    (h : C23.IR.verifyFunc m f = .ok ()) : C23.IR.checkStructure f = .ok () := by
  cases hc : C23.IR.checkStructure f with
  | ok u => rfl
  | error e =>
      exfalso
      unfold C23.IR.verifyFunc at h
      simp only [hc] at h
      simp at h

theorem verify_targets : C23.Obl.verify_targets := by
  intro m f h
  exact (checkStructure_ok f (checkStructure_of_verify m f h)).2

theorem verify_unique : C23.Obl.verify_unique := by
  intro m f h
  exact (checkStructure_ok f (checkStructure_of_verify m f h)).1

end C23.Proofs
