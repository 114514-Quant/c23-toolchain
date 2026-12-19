/-
  C23.Proofs.SConst — proofs of the obligations of the owning task (see tasks_manifest.json and
  C23/Spec/Obligations.lean). Required theorem names: `C23.Proofs.<obligation>`.
  Obligations (W2-SCONST): `Obl.wrap_inRange` and `Obl.wrap_id` — the two's-complement
  conversion `IntKind.wrap` (§6.3.1.3) stays in range of the target kind, and is the identity
  on values already in range (`bool` excepted: it saturates to 0/1).
-/
import C23.Spec.Obligations

namespace C23.Proofs
open C23

/-! ### Helper facts -/

/-- `(2:Int) ^ n` is positive. -/
private theorem two_pow_pos : ∀ (n : Nat), (0:Int) < (2:Int) ^ n
  | 0 => by decide
  | n + 1 => by
    have h := two_pow_pos n
    have h2 : (2:Int) ^ (n + 1) = (2:Int) ^ n * 2 := by rw [Int.pow_succ]
    omega

/-- `(2:Int) ^ (n+1) = 2 * (2:Int) ^ n`. -/
private theorem two_pow_succ (n : Nat) : (2:Int) ^ (n + 1) = 2 * (2:Int) ^ n := by
  have h : (2:Int) ^ (n + 1) = (2:Int) ^ n * 2 := by rw [Int.pow_succ]
  omega

/-- `v % m = v` when `0 ≤ v < m`. -/
private theorem emod_self {v m : Int} (h1 : 0 ≤ v) (h2 : v < m) : v % m = v :=
  Int.emod_eq_of_lt h1 h2

/-- `v % m = v + m` when `-m ≤ v < 0`. -/
private theorem emod_add_m {v m : Int} (h1 : -m ≤ v) (h2 : v < 0) : v % m = v + m := by
  have h1' := Int.add_emod_self (a := v) (b := m)
  have h2' := Int.emod_eq_of_lt (a := v + m) (b := m) (by omega) (by omega)
  omega

/-! ### `wrap`/`inRange` depend only on signedness and width -/

/-- `wrap` of any non-`bool` kind equals `wrap` of the `_BitInt` kind with the same
    signedness and width. -/
private theorem wrap_eq_bitInt (k : IntKind) (v : Int) (h : k ≠ .bool) :
    IntKind.wrap k v = IntKind.wrap (IntKind.bitInt k.isSigned k.width) v := by
  cases k <;> simp [IntKind.wrap, IntKind.isSigned, IntKind.width, IntKind.size,
    IntKind.maxVal] at *

/-- `inRange` of any kind equals `inRange` of the `_BitInt` kind with the same
    signedness and width. -/
private theorem inRange_eq_bitInt (k : IntKind) (x : Int) :
    IntKind.inRange k x = IntKind.inRange (IntKind.bitInt k.isSigned k.width) x := by
  cases k <;> simp [IntKind.inRange, IntKind.isSigned, IntKind.width, IntKind.size,
    IntKind.minVal, IntKind.maxVal]

/-! ### `wrap` stays in range -/

/-- `wrap` into a `_BitInt(sg, w)` kind with `w > 0` stays in range. -/
private theorem bitInt_wrap_inRange (sg : Bool) (w : Nat) (hw : 0 < w) (v : Int) :
    IntKind.inRange (IntKind.bitInt sg w) (IntKind.wrap (IntKind.bitInt sg w) v) = true := by
  have hm : (0:Int) < (2:Int) ^ w := two_pow_pos w
  have h2 : (2:Int) ^ w = 2 * (2:Int) ^ (w - 1) := by
    cases w with
    | zero => omega
    | succ n => simp [two_pow_succ]
  have hr0 : 0 ≤ v % (2:Int) ^ w := Int.emod_nonneg _ (by omega)
  have hrM : v % (2:Int) ^ w < (2:Int) ^ w := Int.emod_lt_of_pos _ hm
  unfold IntKind.inRange IntKind.wrap IntKind.minVal IntKind.maxVal IntKind.width
  simp only [IntKind.isSigned]
  cases sg with
  | false =>
    simp
    omega
  | true =>
    simp only [IntKind.isSigned, Bool.true_and, Bool.and_eq_true, decide_eq_true_eq]
    split
    · omega
    · omega

/-- `Obl.wrap_inRange`: the two's-complement conversion lands in the range of the kind. -/
theorem wrap_inRange : C23.Obl.wrap_inRange := by
  intro k v hw
  cases k with
  | bool =>
    simp [IntKind.inRange, IntKind.wrap, IntKind.minVal, IntKind.maxVal,
      IntKind.width, IntKind.isSigned]
    split <;> simp
  | _ =>
    rw [inRange_eq_bitInt, wrap_eq_bitInt _ _ (by simp)]
    exact bitInt_wrap_inRange _ _ hw v

/-! ### `wrap` is the identity on in-range values -/

/-- `wrap` is the identity on in-range values for `_BitInt(sg, w)` kinds with `w ≥ 1`. -/
private theorem bitInt_wrap_id (sg : Bool) (w : Nat) (hw : 1 ≤ w) (v : Int)
    (hlo : IntKind.minVal (IntKind.bitInt sg w) ≤ v)
    (hhi : v ≤ IntKind.maxVal (IntKind.bitInt sg w)) :
    IntKind.wrap (IntKind.bitInt sg w) v = v := by
  have hmp : (0:Int) < (2:Int) ^ w := two_pow_pos w
  have h2 : (2:Int) ^ w = 2 * (2:Int) ^ (w - 1) := by
    cases w with
    | zero => omega
    | succ n => simp [two_pow_succ]
  simp only [IntKind.wrap, IntKind.width]
  have hwid : (IntKind.bitInt sg w).width = w := by
    simp [IntKind.width]
  cases sg with
  | false =>
    have hmin : IntKind.minVal (IntKind.bitInt false w) = 0 := by
      simp [IntKind.minVal, IntKind.isSigned, hwid]
    have hmax : IntKind.maxVal (IntKind.bitInt false w) = (2:Int) ^ w - 1 := by
      simp [IntKind.maxVal, IntKind.isSigned, hwid]
    rw [hmin] at hlo
    rw [hmax] at hhi
    have hlo' : 0 ≤ v := hlo
    have hhi' : v < (2:Int) ^ w := by omega
    simp
    exact Int.emod_eq_of_lt hlo' hhi'
  | true =>
    have hmin : IntKind.minVal (IntKind.bitInt true w) = -((2:Int) ^ (w - 1)) := by
      simp [IntKind.minVal, IntKind.isSigned, hwid]
    have hmax : IntKind.maxVal (IntKind.bitInt true w) = (2:Int) ^ (w - 1) - 1 := by
      simp [IntKind.maxVal, IntKind.isSigned, hwid]
    rw [hmin] at hlo
    rw [hmax] at hhi
    by_cases hv0 : 0 ≤ v
    · have hmod : v % (2:Int) ^ w = v := Int.emod_eq_of_lt hv0 (by omega)
      have hnot : ¬ ((2:Int) ^ (w - 1) - 1 < v) := by omega
      simp [hmod, hmax, IntKind.isSigned, hnot]
    · have hmod : v % (2:Int) ^ w = v + (2:Int) ^ w := by
        exact emod_add_m (h1 := by omega) (h2 := by omega)
      have hgt : (2:Int) ^ (w - 1) - 1 < v + (2:Int) ^ w := by omega
      simp [hmod, hmax, IntKind.isSigned, hgt]

/-! ### `Obl.wrap_id`

Historical note: the original locked statement of `C23.Obl.wrap_id` omitted the
`0 < k.width` hypothesis and was **false** — counterexample `k = _BitInt(true, 0)`,
`v = -1` (then `k.minVal = -2^(0-1) = -1`, `k.maxVal = 2^0 - 1 = 0`, so
`k.inRange (-1) = true` but `k.wrap (-1) = (-1) % 2^0 = 0 ≠ -1`; machine-checked in
`wrap_id_counterexample` below). FIX-OBL-1 (ELEC-267) added the guard; the
counterexample is kept as the record of why it is needed. -/

/-- The width-0 counterexample to the unrestricted `Obl.wrap_id`. -/
theorem wrap_id_counterexample :
    ¬ (∀ (k : IntKind) (v : Int), k ≠ .bool → k.inRange v = true → k.wrap v = v) := by
  intro h
  have h1 := h (IntKind.bitInt true 0) (-1) (by decide) (by decide)
  exact absurd h1 (by decide)

/-- `Obl.wrap_id` holds for every kind of positive width (all valid C23 kinds). -/
theorem wrap_id_width_pos (k : IntKind) (v : Int) (hb : k ≠ .bool) (hw : 0 < k.width)
    (h : k.inRange v = true) : k.wrap v = v := by
  have hbit := bitInt_wrap_id k.isSigned k.width hw v
  have h' : IntKind.inRange (IntKind.bitInt k.isSigned k.width) v = true := by
    rw [← inRange_eq_bitInt]
    exact h
  have hpair : IntKind.minVal (IntKind.bitInt k.isSigned k.width) ≤ v ∧
      v ≤ IntKind.maxVal (IntKind.bitInt k.isSigned k.width) := by
    simp [IntKind.inRange] at h'
    exact h'
  rw [wrap_eq_bitInt k v hb]
  exact hbit hpair.1 hpair.2

/-- `Obl.wrap_id`: `wrap` is the identity on in-range values of positive width. -/
theorem wrap_id : C23.Obl.wrap_id := by
  intro k v hw hb h
  exact wrap_id_width_pos k v hb hw h

end C23.Proofs
