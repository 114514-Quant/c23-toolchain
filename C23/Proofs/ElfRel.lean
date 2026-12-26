/-
  C23.Proofs.ElfRel — proofs of the obligations of the owning task (see tasks_manifest.json and
  C23/Spec/Obligations.lean). Required theorem names: `C23.Proofs.le_roundtrip`, `C23.Proofs.le_length`.

  The obligations are about the little-endian codec core in `C23.Core.Obj`:
  `Obj.leBytes n v` writes the low `n` bytes of `v` little-endian, `Obj.decodeLE` reads a
  little-endian byte list. `leBytes` produces exactly `n` bytes and `decodeLE` reproduces `v`
  whenever `v < 256 ^ n`.
-/
import C23.Spec.Obligations

namespace C23.Proofs
open C23

private theorem u8_toNat (x : Nat) : (UInt8.toNat (UInt8.ofNat x)) = x % 256 := rfl

private theorem u8_toNat_lt (x : Nat) (h : x < 256) : (UInt8.toNat (UInt8.ofNat x)) = x := by
  rw [u8_toNat, Nat.mod_eq_of_lt h]

private theorem pow256_succ (k : Nat) : 256 ^ (k + 1) = 256 ^ k * 256 := by
  rw [Nat.pow_succ]

theorem le_length : C23.Obl.le_length := by
  intro n v
  simp [Obj.leBytes, List.length_map, List.length_range]

/-- Reading one extra byte appended to `bs` shifts the old value by one byte. -/
private theorem decodeLE_snoc (bs : List UInt8) (x : Nat) (hx : x < 256) :
    Obj.decodeLE (bs ++ [UInt8.ofNat x]) = Obj.decodeLE bs + 256 ^ bs.length * x := by
  induction bs with
  | nil => simp [Obj.decodeLE, u8_toNat_lt x hx]
  | cons b bs ih =>
    show Obj.decodeLE (b :: (bs ++ [UInt8.ofNat x]))
      = Obj.decodeLE (b :: bs) + 256 ^ (b :: bs).length * x
    simp only [Obj.decodeLE, List.length_cons]
    rw [ih, pow256_succ, Nat.mul_add, Nat.mul_assoc, Nat.mul_left_comm]
    omega

theorem decodeLE_leBytes (n v : Nat) :
    Obj.decodeLE (Obj.leBytes n v) = v % 256 ^ n := by
  induction n with
  | zero => simp [Obj.leBytes, Obj.decodeLE, Nat.mod_one]
  | succ k ih =>
    have hstep : Obj.leBytes (k + 1) v =
        Obj.leBytes k v ++ [UInt8.ofNat ((v / 256 ^ k) % 256)] := by
      simp [Obj.leBytes, List.range_succ, List.map_append]
    rw [hstep, decodeLE_snoc _ _ (Nat.mod_lt _ (by omega)), le_length, ih]
    exact Nat.mod_pow_succ.symm

theorem le_roundtrip : ∀ (n v : Nat), v < 256 ^ n → Obj.decodeLE (Obj.leBytes n v) = v := by
  intro n v hv
  rw [decodeLE_leBytes]
  exact Nat.mod_eq_of_lt hv

end C23.Proofs
