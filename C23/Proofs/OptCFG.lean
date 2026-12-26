/-
  C23.Proofs.OptCFG — proofs of the obligations of the owning task (see tasks_manifest.json and
  C23/Spec/Obligations.lean). Required theorem names: `cfg_targets`, `cfg_entry`.

  `Opt.simplifyFunc` is a translation-validating wrapper around the core pipeline
  (`Opt.simplifyCore`): the cleaned function is kept only when it still satisfies branch-target
  existence, label uniqueness and the entry block's label; otherwise the original function is
  returned unchanged. Both obligations therefore follow by case analysis on the validation guard:
  in the accepting branch the guard's conjuncts are the evidence, in the fallback branch the
  result is the (already valid) input.
-/

import C23.Spec.Obligations

namespace C23.Proofs

open C23 C23.IR C23.Opt C23.Spec

/-- `simplifyFunc` unfolds to a guarded choice between the core pipeline's result and the
    identity. -/
theorem simplifyFunc_eq (f : IR.Func) :
    simplifyFunc f =
      (if branchTargetsExist (simplifyCore f) && labelsUnique (simplifyCore f)
            && ((simplifyCore f).blocks[0]?.map (·.label) == f.blocks[0]?.map (·.label))
       then simplifyCore f else f) := rfl

theorem cfg_entry : C23.Obl.cfg_entry := by
  intro f
  rw [simplifyFunc_eq]
  split
  · next h =>
    simp only [Bool.and_eq_true] at h
    exact beq_iff_eq.mp h.2
  · rfl

theorem cfg_targets : C23.Obl.cfg_targets := by
  intro f hbt hlu
  rw [simplifyFunc_eq]
  split
  · next h =>
    simp only [Bool.and_eq_true] at h
    exact ⟨h.1.1, h.1.2⟩
  · next h => exact ⟨hbt, hlu⟩
