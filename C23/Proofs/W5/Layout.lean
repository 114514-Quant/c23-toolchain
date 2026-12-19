/-
  C23.Proofs.W5.Layout — Wave 5 proof reinforcement (task W5-PF-LAYOUT).

  Proofs about the definitions of `C23.Sema.Layout` themselves (not about a restated
  copy): the alignment round-up `layoutAlignUp`, the struct fold `layoutStruct`, and the
  record entry point `layoutFields`.

  Every theorem is checked with `#print axioms`; only the standard axioms
  `propext` / `Classical.choice` / `Quot.sound` may appear. No `sorry`, no
  `native_decide`.
-/
import C23.Sema.Layout

namespace C23.Proofs.W5Layout

open C23.Sema

/-! ## Arithmetic of `layoutAlignUp` -/

/-- `layoutAlignUp x m` is a multiple of `m`. -/
theorem alignUp_dvd (x m : Nat) : m ∣ layoutAlignUp x m := by
  simp only [layoutAlignUp]
  exact ⟨(x + m - 1) / m, Nat.mul_comm _ _⟩

/-- `layoutAlignUp x m ≥ x` for `m > 0`. -/
theorem alignUp_ge : ∀ (x m : Nat), 0 < m → x ≤ layoutAlignUp x m := by
  intro x m hm
  simp only [layoutAlignUp]
  have hdm := Nat.div_add_mod (x + m - 1) m
  have hlt := Nat.mod_lt (x + m - 1) hm
  rw [Nat.mul_comm] at hdm
  omega

/-- `layoutAlignUp x m` is the least multiple of `m` that is `≥ x` (`m > 0`). -/
theorem alignUp_min (x y m : Nat) (hm : 0 < m) (hx : x ≤ y) (hdvd : m ∣ y) :
    layoutAlignUp x m ≤ y := by
  obtain ⟨k, hk⟩ := hdvd
  have h1 : x + m - 1 < m * (k + 1) := by
    rw [Nat.mul_add, Nat.mul_one]
    omega
  have h2 : (x + m - 1) / m < k + 1 := Nat.div_lt_of_lt_mul h1
  have h3 : (x + m - 1) / m ≤ k := Nat.lt_succ_iff.mp h2
  calc layoutAlignUp x m = (x + m - 1) / m * m := rfl
    _ ≤ k * m := Nat.mul_le_mul_right m h3
    _ = y := by rw [Nat.mul_comm k m]; exact hk.symm

/-- `layoutAlignUp` fixes an already aligned input (`m > 0`, `m ∣ x`). -/
theorem alignUp_self (x m : Nat) (hm : 0 < m) (hdvd : m ∣ x) : layoutAlignUp x m = x :=
  Nat.le_antisymm (alignUp_min x x m hm (Nat.le_refl x) hdvd) (alignUp_ge x m hm)

/-- `layoutAlignUp` is monotone in the input (`m > 0`). -/
theorem alignUp_mono (x y m : Nat) (hm : 0 < m) (h : x ≤ y) :
    layoutAlignUp x m ≤ layoutAlignUp y m :=
  alignUp_min x (layoutAlignUp y m) m hm (Nat.le_trans h (alignUp_ge y m hm)) (alignUp_dvd y m)

/-- A concrete instance (first of the at most two numeric examples in this file). -/
theorem alignUp_example : layoutAlignUp 13 4 = 16 := rfl

/-- `layoutAlignUp x m % m = 0`, stated in `mod` form for the fold proofs. -/
private theorem alignUp_mod_zero (x m : Nat) : layoutAlignUp x m % m = 0 := by
  exact Nat.dvd_iff_mod_eq_zero.mp (alignUp_dvd x m)

/-! ## Helper facts about the struct fold -/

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

/-- A placed non-bit-field member contributes its end position to `maxNF`. -/
private theorem step_maxNF_nf (st : LayoutState) (f : FieldSpec) (hnone : f.bitWidth = none) :
    ((layoutStep st f).2.offset + f.size) * 8 ≤ (layoutStep st f).1.maxNF := by
  simp only [layoutStep, hnone]
  omega

private theorem step_maxNF_mono (st : LayoutState) (f : FieldSpec) :
    st.maxNF ≤ (layoutStep st f).1.maxNF := by
  cases hb : f.bitWidth with
  | none => simp only [layoutStep, hb]; omega
  | some w =>
    simp only [layoutStep, hb]
    split
    · dsimp only; omega
    · split <;> dsimp only <;> omega

/-- The invariant `maxNF ≤ cursor` is preserved by every step. -/
private theorem step_inv (st : LayoutState) (f : FieldSpec) (ha : 0 < f.align)
    (h : st.maxNF ≤ st.cursor) :
    (layoutStep st f).1.maxNF ≤ (layoutStep st f).1.cursor := by
  cases hb : f.bitWidth with
  | none =>
    simp only [layoutStep, hb]
    have h1 := alignUp_ge ((st.cursor + 7) / 8) f.align ha
    have h2 := ceil8_le st.cursor
    have h3 := Nat.mul_le_mul_right 8 h1
    omega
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

private theorem step_extent_nf (st : LayoutState) (f : FieldSpec) :
    (layoutStep st f).2.offset + f.size ≤ (layoutStep st f).1.extent := by
  cases hb : f.bitWidth with
  | none => simp only [layoutStep, hb]; omega
  | some w =>
    simp only [layoutStep, hb]
    split
    · dsimp only; omega
    · split <;> dsimp only <;> omega

private theorem fold_extent_mono : ∀ (fs : List FieldSpec) (st : LayoutState),
    st.extent ≤ (layoutStruct st fs).1.extent := by
  intro fs
  induction fs with
  | nil => intro st; simp only [layoutStruct]; exact Nat.le_refl _
  | cons g fs ih =>
    intro st
    simp only [layoutStruct]
    exact Nat.le_trans (step_extent_mono st g) (ih (layoutStep st g).1)

private theorem fold_within : ∀ (fs : List FieldSpec) (st : LayoutState) (i : Nat)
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
      exact Nat.le_trans (step_extent_nf st g) (fold_extent_mono fs (layoutStep st g).1)
    | succ i =>
      simp only [layoutStruct, List.getElem?_cons_succ] at h1 h2
      simp only [layoutStruct]
      exact ih (layoutStep st g).1 i f p h1 h2

private theorem fold_offset_ge : ∀ (fs : List FieldSpec) (st : LayoutState) (i : Nat)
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
      have h1' := alignUp_ge ((st.cursor + 7) / 8) g.align hga
      have h2' := ceil8_le st.cursor
      have h3' := Nat.mul_le_mul_right 8 h1'
      omega
    | succ i =>
      simp only [layoutStruct, List.getElem?_cons_succ] at h1 h2
      exact Nat.le_trans (step_maxNF_mono st g)
        (ih (layoutStep st g).1 i f p (step_inv st g hga hinv) hpos' h1 h2 hnone)

private theorem fold_disjoint : ∀ (fs : List FieldSpec) (st : LayoutState),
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
        have hC := fold_offset_ge fs (layoutStep st g).1 j fj pj
          (step_inv st g hga hinv) hpos' h2 h4 hnj
        exact mul8_cancel _ _ (Nat.le_trans hA hC)
    | succ i =>
      cases j with
      | zero => omega
      | succ j =>
        have hlt' : i < j := by omega
        simp only [layoutStruct, List.getElem?_cons_succ] at h1 h2 h3 h4
        exact ih (layoutStep st g).1 (step_inv st g hga hinv) hpos' i j fi fj pi pj
          hlt' h1 h2 hni hnj h3 h4


/-! ## The record alignment is positive -/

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

private theorem align_pos : ∀ (fs : List FieldSpec), (∀ f ∈ fs, 0 < f.align) →
    0 < layoutAlign fs := by
  intro fs
  induction fs with
  | nil => intro _; simp only [layoutAlign]; exact Nat.one_pos
  | cons g fs ih =>
    intro h
    simp only [layoutAlign]
    exact lcm_pos _ _ (h g (List.mem_cons_self g fs))
      (ih (fun x hx => h x (List.mem_cons_of_mem g hx)))


/-! ## Struct layout properties (public) -/

/-- Every non-bit-field member is placed at an offset that is a multiple of its
    alignment. -/
private theorem fold_aligned : ∀ (fs : List FieldSpec) (st : LayoutState) (i : Nat)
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
      exact alignUp_mod_zero _ _
    | succ i =>
      simp only [layoutStruct, List.getElem?_cons_succ] at h1 h2
      exact ih (layoutStep st g).1 i f p h1 h2 hnone

theorem struct_offsets_aligned (fs : List FieldSpec) (i : Nat) (f : FieldSpec)
    (p : FieldPos) (hfs : fs[i]? = some f)
    (hp : (layoutFields false fs).fields[i]? = some p) (hnone : f.bitWidth = none) :
    p.offset % f.align = 0 := by
  exact fold_aligned fs ⟨0, 0, 0⟩ i f p hfs hp hnone

#print axioms struct_offsets_aligned

/-- Non-bit-field members of a struct are laid out disjointly and in increasing order:
    the later member starts at or after the end of the earlier one. -/
theorem struct_disjoint (fs : List C23.Sema.FieldSpec) (hpos : ∀ f ∈ fs, 0 < f.align)
    (i j : Nat) (fi fj : C23.Sema.FieldSpec) (pi pj : C23.Sema.FieldPos) (hlt : i < j)
    (h1 : fs[i]? = some fi) (h2 : fs[j]? = some fj)
    (h3 : (C23.Sema.layoutFields false fs).fields[i]? = some pi)
    (h4 : (C23.Sema.layoutFields false fs).fields[j]? = some pj)
    (hni : fi.bitWidth = none) (hnj : fj.bitWidth = none) :
    pi.offset + fi.size ≤ pj.offset := by
  have h3' : (C23.Sema.layoutStruct ⟨0, 0, 0⟩ fs).2[i]? = some pi := by
    simpa [C23.Sema.layoutFields] using h3
  have h4' : (C23.Sema.layoutStruct ⟨0, 0, 0⟩ fs).2[j]? = some pj := by
    simpa [C23.Sema.layoutFields] using h4
  exact fold_disjoint fs ⟨0, 0, 0⟩ (Nat.zero_le 0) hpos i j fi fj pi pj
    hlt h1 h2 hni hnj h3' h4'

#print axioms struct_disjoint

/-- The struct size is at least every member's end (in particular the last member's). -/
theorem struct_size_covers (fs : List FieldSpec) (hpos : ∀ f ∈ fs, 0 < f.align)
    (i : Nat) (f : FieldSpec) (p : FieldPos)
    (hfs : fs[i]? = some f) (hp : (layoutFields false fs).fields[i]? = some p) :
    p.offset + f.size ≤ (layoutFields false fs).size := by
  have h1 := fold_within fs ⟨0, 0, 0⟩ i f p hfs hp
  have h2 : (layoutFields false fs).size
      = layoutAlignUp (layoutStruct ⟨0, 0, 0⟩ fs).1.extent (layoutAlign fs) := rfl
  rw [h2]
  exact Nat.le_trans h1 (alignUp_ge _ _ (align_pos fs hpos))

#print axioms struct_size_covers

/-- The struct size is a multiple of the struct alignment. -/
theorem struct_size_dvd (fs : List FieldSpec) :
    (layoutFields false fs).align ∣ (layoutFields false fs).size := by
  have h2 : (layoutFields false fs).size
      = layoutAlignUp (layoutStruct ⟨0, 0, 0⟩ fs).1.extent (layoutAlign fs) := rfl
  rw [h2]
  exact alignUp_dvd _ _

#print axioms struct_size_dvd

#print axioms alignUp_dvd

#print axioms alignUp_ge

#print axioms alignUp_min

#print axioms alignUp_self

#print axioms alignUp_mono

#print axioms alignUp_example

#print axioms struct_offsets_aligned
