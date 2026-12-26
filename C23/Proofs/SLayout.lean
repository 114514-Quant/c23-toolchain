/-
  C23.Proofs.SLayout — proofs of the `Obl.layout_*` obligations for the pure layout core
  (`C23.Sema.Layout`): every non-bit-field member offset is a multiple of its alignment,
  every member lies within the object, struct members do not overlap, and the size is a
  multiple of an alignment ≥ 1 divisible by every member alignment.

  OWNER: task W2-SLAYOUT.
-/
import C23.Spec.Obligations
import C23.Sema.Layout

namespace C23.Proofs

open C23 C23.Sema

/-! ## Arithmetic helpers -/

/-- `layoutAlignUp x m` is a multiple of `m`. -/
private theorem layoutAlignUp_mod (x m : Nat) : layoutAlignUp x m % m = 0 := by
  simp only [layoutAlignUp]
  exact Nat.mul_mod_left _ _

/-- `layoutAlignUp x m ≥ x` when `m > 0`. -/
private theorem layoutAlignUp_le (x m : Nat) (hm : 0 < m) : x ≤ layoutAlignUp x m := by
  simp only [layoutAlignUp]
  have hdm := Nat.div_add_mod (x + m - 1) m
  rw [Nat.mul_comm] at hdm
  have hlt := Nat.mod_lt (x + m - 1) hm
  omega

/-- `c ≤ ceil(c / 8) * 8`. -/
private theorem ceil8_le (c : Nat) : c ≤ (c + 7) / 8 * 8 := by
  have hdm := Nat.div_add_mod (c + 7) 8
  rw [Nat.mul_comm] at hdm
  have hlt := Nat.mod_lt (c + 7) (Nat.succ_pos 7)
  omega

/-- Cancellation on the right: `a * 8 ≤ b * 8 → a ≤ b`. -/
private theorem mul8_cancel (a b : Nat) (h : a * 8 ≤ b * 8) : a ≤ b := by
  cases Nat.lt_or_ge a b with
  | inl hlt => exact Nat.le_of_lt hlt
  | inr hge =>
    have h1 : b * 8 ≤ a * 8 := Nat.mul_le_mul_right 8 hge
    have h2 : a * 8 = b * 8 := Nat.le_antisymm h h1
    cases Nat.eq_or_lt_of_le hge with
    | inl heq => omega
    | inr hlt =>
      have h3 := Nat.mul_le_mul_right 8 (Nat.succ_le_of_lt hlt)
      omega

/-- `Nat.lcm a b > 0` for positive arguments. -/
private theorem lcm_pos (a b : Nat) (ha : 0 < a) (hb : 0 < b) : 0 < Nat.lcm a b := by
  unfold Nat.lcm
  rw [Nat.mul_div_assoc a (Nat.gcd_dvd_right a b)]
  cases h2 : b / Nat.gcd a b with
  | zero =>
    have h3 := Nat.div_mul_cancel (Nat.gcd_dvd_right a b)
    rw [h2] at h3
    simp at h3
    omega
  | succ c => exact Nat.mul_pos ha (Nat.succ_pos c)

/-- `Option.map` on `some` (stated with `Option.map` directly, unlike core's `Option.map_some`). -/
private theorem option_map_some {α β : Type} (g : α → β) (x : α) :
    Option.map g (some x) = some (g x) := rfl

/-! ## Record alignment -/

private theorem layoutAlign_pos : ∀ (fs : List FieldSpec), (∀ f ∈ fs, 0 < f.align) →
    0 < layoutAlign fs := by
  intro fs
  induction fs with
  | nil => intro _; simp only [layoutAlign]; exact Nat.one_pos
  | cons g fs ih =>
    intro h
    have hg : 0 < g.align := h g (List.mem_cons_self g fs)
    have hfs : ∀ x ∈ fs, 0 < x.align := fun x hx => h x (List.mem_cons_of_mem g hx)
    simp only [layoutAlign]
    exact lcm_pos _ _ hg (ih hfs)

private theorem layoutAlign_dvd : ∀ (fs : List FieldSpec) (f : FieldSpec),
    f ∈ fs → f.align ∣ layoutAlign fs := by
  intro fs
  induction fs with
  | nil => intro f hf; cases hf
  | cons g fs ih =>
    intro f hf
    cases List.mem_cons.1 hf with
    | inl h =>
      rw [h]
      simp only [layoutAlign]
      exact Nat.dvd_lcm_left _ _
    | inr h =>
      simp only [layoutAlign]
      exact Nat.dvd_trans (ih f h) (Nat.dvd_lcm_right _ _)

/-! ## Per-step facts -/

private theorem step_maxNF_mono (st : LayoutState) (f : FieldSpec) :
    st.maxNF ≤ (layoutStep st f).1.maxNF := by
  cases hb : f.bitWidth with
  | none => simp only [layoutStep, hb]; omega
  | some w =>
    simp only [layoutStep, hb]
    split
    · dsimp only; omega
    · split <;> dsimp only <;> omega

private theorem step_extent_mono (st : LayoutState) (f : FieldSpec) :
    st.extent ≤ (layoutStep st f).1.extent := by
  cases hb : f.bitWidth with
  | none => simp only [layoutStep, hb]; omega
  | some w =>
    simp only [layoutStep, hb]
    split
    · dsimp only; omega
    · split <;> dsimp only <;> omega

private theorem step_within (st : LayoutState) (f : FieldSpec) :
    (layoutStep st f).2.offset + f.size ≤ (layoutStep st f).1.extent := by
  cases hb : f.bitWidth with
  | none => simp only [layoutStep, hb]; omega
  | some w =>
    simp only [layoutStep, hb]
    split
    · dsimp only; omega
    · split <;> dsimp only <;> omega

/-- The invariant `maxNF ≤ cursor` is preserved by every step (the new cursor is at or after
    the aligned end of the member, which dominates the old `maxNF`). -/
private theorem step_inv4 (st : LayoutState) (f : FieldSpec) (ha : 0 < f.align)
    (h : st.maxNF ≤ st.cursor) :
    (layoutStep st f).1.maxNF ≤ (layoutStep st f).1.cursor := by
  cases hb : f.bitWidth with
  | none =>
    simp only [layoutStep, hb]
    have h1' := layoutAlignUp_le ((st.cursor + 7) / 8) f.align ha
    have h2' := ceil8_le st.cursor
    have h3' := Nat.mul_le_mul_right 8 h1'
    omega
  | some w =>
    simp only [layoutStep, hb]
    split
    · dsimp only; omega
    · split <;> dsimp only <;> omega

/-- A placed non-bit-field member contributes its end position to `maxNF`. -/
private theorem step_maxNF_nf (st : LayoutState) (f : FieldSpec) (hnone : f.bitWidth = none) :
    ((layoutStep st f).2.offset + f.size) * 8 ≤ (layoutStep st f).1.maxNF := by
  simp only [layoutStep, hnone]
  omega

/-! ## Fold facts -/

private theorem struct_extent_mono : ∀ (fs : List FieldSpec) (st : LayoutState),
    st.extent ≤ (layoutStruct st fs).1.extent := by
  intro fs
  induction fs with
  | nil => intro st; simp only [layoutStruct]; exact Nat.le_refl _
  | cons g fs ih =>
    intro st
    simp only [layoutStruct]
    exact Nat.le_trans (step_extent_mono st g) (ih (layoutStep st g).1)

private theorem struct_maxNF_mono : ∀ (fs : List FieldSpec) (st : LayoutState),
    st.maxNF ≤ (layoutStruct st fs).1.maxNF := by
  intro fs
  induction fs with
  | nil => intro st; simp only [layoutStruct]; exact Nat.le_refl _
  | cons g fs ih =>
    intro st
    simp only [layoutStruct]
    exact Nat.le_trans (step_maxNF_mono st g) (ih (layoutStep st g).1)

private theorem struct_len : ∀ (fs : List FieldSpec) (st : LayoutState),
    (layoutStruct st fs).2.length = fs.length := by
  intro fs
  induction fs with
  | nil => intro st; simp only [layoutStruct]; rfl
  | cons g fs ih =>
    intro st
    simp only [layoutStruct, List.length_cons, ih]

private theorem mem_of_get? : ∀ (fs : List FieldSpec) (i : Nat) (f : FieldSpec),
    fs[i]? = some f → f ∈ fs := by
  intro fs
  induction fs with
  | nil => intro i f h; simp at h
  | cons g fs ih =>
    intro i f h
    cases i with
    | zero =>
      simp only [List.getElem?_cons_zero] at h
      injection h with h'; subst h'
      exact List.mem_cons_self g fs
    | succ i =>
      simp only [List.getElem?_cons_succ] at h
      exact List.mem_cons_of_mem g (ih i f h)

/-- Every non-bit-field member is placed at an aligned offset. -/
private theorem struct_aligned : ∀ (fs : List FieldSpec) (st : LayoutState) (i : Nat)
    (f : FieldSpec) (p : FieldPos),
    fs[i]? = some f → (layoutStruct st fs).2[i]? = some p → f.bitWidth = none →
    p.offset % f.align = 0 := by
  intro fs
  induction fs with
  | nil => intro st i f p h1 _ _; simp at h1
  | cons g fs ih =>
    intro st i f p h1 h2 hnone
    cases i with
    | zero =>
      simp only [layoutStruct, List.getElem?_cons_zero] at h1 h2
      injection h1 with hf; subst hf
      injection h2 with hp; subst hp
      simp only [layoutStep, hnone]
      exact layoutAlignUp_mod _ _
    | succ i =>
      simp only [layoutStruct, List.getElem?_cons_succ] at h1 h2
      exact ih (layoutStep st g).1 i f p h1 h2 hnone

/-- Every member lies within the extent of the fold. -/
private theorem struct_within : ∀ (fs : List FieldSpec) (st : LayoutState) (i : Nat)
    (f : FieldSpec) (p : FieldPos),
    fs[i]? = some f → (layoutStruct st fs).2[i]? = some p →
    p.offset + f.size ≤ (layoutStruct st fs).1.extent := by
  intro fs
  induction fs with
  | nil => intro st i f p h1 _; simp at h1
  | cons g fs ih =>
    intro st i f p h1 h2
    cases i with
    | zero =>
      simp only [layoutStruct, List.getElem?_cons_zero] at h1 h2
      injection h1 with hf; subst hf
      injection h2 with hp; subst hp
      simp only [layoutStruct]
      exact Nat.le_trans (step_within st g) (struct_extent_mono fs (layoutStep st g).1)
    | succ i =>
      simp only [layoutStruct, List.getElem?_cons_succ] at h1 h2
      simp only [layoutStruct]
      exact ih (layoutStep st g).1 i f p h1 h2

/-- Any non-bit-field member is placed at a bit position at or after the incoming `maxNF`. -/
private theorem struct_offset_ge : ∀ (fs : List FieldSpec) (st : LayoutState) (i : Nat)
    (f : FieldSpec) (p : FieldPos),
    st.maxNF ≤ st.cursor → (∀ x ∈ fs, 0 < x.align) →
    fs[i]? = some f → (layoutStruct st fs).2[i]? = some p → f.bitWidth = none →
    st.maxNF ≤ p.offset * 8 := by
  intro fs
  induction fs with
  | nil => intro st i f p _ _ h1 _ _; simp at h1
  | cons g fs ih =>
    intro st i f p hinv hpos h1 h2 hnone
    have hpos' : ∀ x ∈ fs, 0 < x.align := fun x hx => hpos x (List.mem_cons_of_mem g hx)
    have hga : 0 < g.align := hpos g (List.mem_cons_self g fs)
    cases i with
    | zero =>
      simp only [layoutStruct, List.getElem?_cons_zero] at h1 h2
      injection h1 with hf; subst hf
      injection h2 with hp; subst hp
      simp only [layoutStep, hnone]
      have h1' := layoutAlignUp_le ((st.cursor + 7) / 8) g.align hga
      have h2' := ceil8_le st.cursor
      have h3' := Nat.mul_le_mul_right 8 h1'
      omega
    | succ i =>
      simp only [layoutStruct, List.getElem?_cons_succ] at h1 h2
      exact Nat.le_trans (step_maxNF_mono st g)
        (ih (layoutStep st g).1 i f p (step_inv4 st g hga hinv) hpos' h1 h2 hnone)

/-- Struct members (non-bit-fields) do not overlap. -/
private theorem disjoint_aux : ∀ (fs : List FieldSpec) (st : LayoutState),
    st.maxNF ≤ st.cursor → (∀ x ∈ fs, 0 < x.align) →
    ∀ (i j : Nat) (fi fj : FieldSpec) (pi pj : FieldPos),
    i < j → fs[i]? = some fi → fs[j]? = some fj → fi.bitWidth = none → fj.bitWidth = none →
    (layoutStruct st fs).2[i]? = some pi → (layoutStruct st fs).2[j]? = some pj →
    pi.offset + fi.size ≤ pj.offset := by
  intro fs
  induction fs with
  | nil => intro st _ _ i j fi fj pi pj _ h1 _ _ _ _ _; simp at h1
  | cons g fs ih =>
    intro st hinv hpos i j fi fj pi pj hlt h1 h2 hni hnj h3 h4
    have hpos' : ∀ x ∈ fs, 0 < x.align := fun x hx => hpos x (List.mem_cons_of_mem g hx)
    have hga : 0 < g.align := hpos g (List.mem_cons_self g fs)
    cases i with
    | zero =>
      cases j with
      | zero => omega
      | succ j =>
        simp only [layoutStruct, List.getElem?_cons_zero] at h1 h3
        simp only [layoutStruct, List.getElem?_cons_succ] at h2 h4
        injection h1 with hf; subst hf
        injection h3 with hp; subst hp
        have hA := step_maxNF_nf st g hni
        have hC := struct_offset_ge fs (layoutStep st g).1 j fj pj
          (step_inv4 st g hga hinv) hpos' h2 h4 hnj
        exact mul8_cancel _ _ (Nat.le_trans hA hC)
    | succ i =>
      cases j with
      | zero => omega
      | succ j =>
        have hlt' : i < j := by omega
        simp only [layoutStruct, List.getElem?_cons_succ] at h1 h2 h3 h4
        exact ih (layoutStep st g).1 (step_inv4 st g hga hinv) hpos' i j fi fj pi pj
          hlt' h1 h2 hni hnj h3 h4

/-! ## Union -/

private theorem unionExtent_ge : ∀ (fs : List FieldSpec) (f : FieldSpec),
    f ∈ fs → f.size ≤ layoutUnionExtent fs := by
  intro fs
  induction fs with
  | nil => intro f hf; cases hf
  | cons g fs ih =>
    intro f hf
    cases List.mem_cons.1 hf with
    | inl h =>
      subst h
      simp only [layoutUnionExtent]
      omega
    | inr h =>
      simp only [layoutUnionExtent]
      exact Nat.le_trans (ih f h) (Nat.le_max_right _ _)

/-! ## Obligations -/

/-- Proof obligation `Obl.layout_aligned`. -/
theorem layout_aligned : C23.Obl.layout_aligned := by
  intro u fs hpos i f p hfs hp hnone
  cases u with
  | true =>
    simp only [layoutFields, List.getElem?_map] at hp
    rw [hfs, option_map_some] at hp
    injection hp with hp'; subst hp'
    simp
  | false =>
    simp only [layoutFields] at hp
    exact struct_aligned fs ⟨0, 0, 0⟩ i f p hfs hp hnone

/-- Proof obligation `Obl.layout_within`. -/
theorem layout_within : C23.Obl.layout_within := by
  intro u fs hpos i f p hfs hp
  cases u with
  | true =>
    simp only [layoutFields] at hp ⊢
    simp only [List.getElem?_map] at hp
    rw [hfs, option_map_some] at hp
    injection hp with hp'; subst hp'
    simp
    exact Nat.le_trans (unionExtent_ge fs f (mem_of_get? fs i f hfs))
      (layoutAlignUp_le _ _ (layoutAlign_pos fs hpos))
  | false =>
    simp only [layoutFields] at hp ⊢
    exact Nat.le_trans (struct_within fs ⟨0, 0, 0⟩ i f p hfs hp)
      (layoutAlignUp_le _ _ (layoutAlign_pos fs hpos))

/-- Proof obligation `Obl.layout_disjoint`. -/
theorem layout_disjoint : C23.Obl.layout_disjoint := by
  intro fs hpos i j fi fj pi pj hlt h1 h2 hni hnj h3 h4
  simp only [layoutFields] at h3 h4
  exact disjoint_aux fs ⟨0, 0, 0⟩ (Nat.zero_le 0) hpos i j fi fj pi pj
    hlt h1 h2 hni hnj h3 h4

/-- Proof obligation `Obl.layout_size_align`. -/
theorem layout_size_align : C23.Obl.layout_size_align := by
  intro u fs hpos
  cases u with
  | true =>
    simp only [layoutFields]
    refine ⟨layoutAlign_pos fs hpos, layoutAlignUp_mod _ _, ?_, ?_⟩
    · intro f hf
      exact Nat.mod_eq_zero_of_dvd (layoutAlign_dvd fs f hf)
    · exact List.length_map fs _
  | false =>
    simp only [layoutFields]
    refine ⟨layoutAlign_pos fs hpos, layoutAlignUp_mod _ _, ?_, ?_⟩
    · intro f hf
      exact Nat.mod_eq_zero_of_dvd (layoutAlign_dvd fs f hf)
    · exact struct_len fs ⟨0, 0, 0⟩

end C23.Proofs
