/-
  C23.Proofs.W5.Consteval — proofs about the integer constant folding of
  `C23.Sema.ConstEval.evalIntBinT` (§6.6 integer constant expressions).

  Every theorem is stated about the actual `evalIntBinT` definition (no copies) and
  derived from the `BitVec` two's-complement lemmas of the Lean core, pinning the
  implementation to the C23 semantics: results are reduced mod `2^width`, signed
  kinds read the two's-complement value, unsigned kinds the value mod `2^width`
  (§6.3.1.3p2), and the undefined cases — division by zero (§6.5.5p4), `INT_MIN`
  division/remainder by `-1` (§6.5.5p5), shift counts outside `0 ≤ y < width`
  (§6.5.7p4) — yield `none`.
-/
import C23.Sema.ConstEval

namespace C23.Proofs

set_option autoImplicit false
open C23.TAST
open C23.Sema (evalIntBinT)

/-! ### Helper lemmas about `BitVec` two's-complement patterns -/

/-- `BitVec` addition of two's-complement patterns is `ofInt` of the sum (signed view). -/
private theorem ofInt_add_toInt (w : Nat) (x y : Int) :
    (BitVec.ofInt w x + BitVec.ofInt w y).toInt = (x + y).bmod (2 ^ w) := by
  rw [← BitVec.ofInt_add, BitVec.toInt_ofInt]

/-- `BitVec` multiplication of two's-complement patterns is `ofInt` of the product (signed view). -/
private theorem ofInt_mul_toInt (w : Nat) (x y : Int) :
    (BitVec.ofInt w x * BitVec.ofInt w y).toInt = (x * y).bmod (2 ^ w) := by
  rw [← BitVec.ofInt_mul, BitVec.toInt_ofInt]

/-- `BitVec` subtraction of two's-complement patterns is `ofInt` of the difference (signed view). -/
private theorem ofInt_sub_toInt (w : Nat) (x y : Int) :
    (BitVec.ofInt w x - BitVec.ofInt w y).toInt = (x - y).bmod (2 ^ w) := by
  rw [BitVec.toInt_sub, BitVec.toInt_ofInt, BitVec.toInt_ofInt,
    Int.sub_bmod_bmod, Int.bmod_sub_bmod_congr]

/-- The unsigned (`Nat`) pattern of a `BitVec` sum is the sum reduced mod `2^w`. -/
private theorem ofInt_add_toNat (w : Nat) (x y : Int) :
    (BitVec.ofInt w x + BitVec.ofInt w y).toNat = ((x + y) % (2 ^ w : Nat)).toNat := by
  rw [← BitVec.ofInt_add, BitVec.toNat_ofInt]

/-- The unsigned (`Nat`) pattern of a `BitVec` product is the product reduced mod `2^w`. -/
private theorem ofInt_mul_toNat (w : Nat) (x y : Int) :
    (BitVec.ofInt w x * BitVec.ofInt w y).toNat = (x * y % (2 ^ w : Nat)).toNat := by
  rw [← BitVec.ofInt_mul, BitVec.toNat_ofInt]

/-- `Int.ofNat` of a `toNat` is the identity on a nonnegative value. -/
private theorem ofNat_toNat_of_nonneg {a : Int} (h : 0 ≤ a) : Int.ofNat a.toNat = a := by
  cases a with
  | ofNat n => rfl
  | negSucc n => simp at h

/-- Unfolding of unsigned `+` folding: the `Nat` pattern of the `BitVec` sum. -/
private theorem evalIntBinT_add_unfold (k : IntKind) (hs : k.isSigned = false) (x y : Int) :
    evalIntBinT .add k x y =
      some (Int.ofNat (BitVec.toNat (BitVec.ofInt k.width x + BitVec.ofInt k.width y))) := by
  simp [evalIntBinT, hs]

/-- Unfolding of unsigned `*` folding: the `Nat` pattern of the `BitVec` product. -/
private theorem evalIntBinT_mul_unfold (k : IntKind) (hs : k.isSigned = false) (x y : Int) :
    evalIntBinT .mul k x y =
      some (Int.ofNat (BitVec.toNat (BitVec.ofInt k.width x * BitVec.ofInt k.width y))) := by
  simp [evalIntBinT, hs]

/-! ### Signed arithmetic: results are the two's-complement value mod `2^width` -/

/-- Signed `+` folds to the two's-complement sum (§6.6). -/
theorem consteval_add_signed (k : IntKind) (hs : k.isSigned = true) (x y : Int) :
    evalIntBinT .add k x y = some ((x + y).bmod (2 ^ k.width)) := by
  have h := ofInt_add_toInt k.width x y
  simp [evalIntBinT, hs, h]

/-- Signed `-` folds to the two's-complement difference (§6.6). -/
theorem consteval_sub_signed (k : IntKind) (hs : k.isSigned = true) (x y : Int) :
    evalIntBinT .sub k x y = some ((x - y).bmod (2 ^ k.width)) := by
  have h := ofInt_sub_toInt k.width x y
  simp [evalIntBinT, hs, h]

/-- Signed `*` folds to the two's-complement product (§6.6). -/
theorem consteval_mul_signed (k : IntKind) (hs : k.isSigned = true) (x y : Int) :
    evalIntBinT .mul k x y = some ((x * y).bmod (2 ^ k.width)) := by
  have h := ofInt_mul_toInt k.width x y
  simp [evalIntBinT, hs, h]

/-! ### Unsigned arithmetic: results are the value mod `2^width` -/

/-- Unsigned `+` folds to the sum reduced mod `2^width` (§6.3.1.3p2). -/
theorem consteval_add_unsigned (k : IntKind) (hs : k.isSigned = false) (x y : Int) :
    evalIntBinT .add k x y = some ((x + y) % (2 ^ k.width : Nat)) := by
  have hpos : (0 : Int) < ((2 ^ k.width : Nat) : Int) := by
    exact_mod_cast Nat.two_pow_pos k.width
  have hnn : 0 ≤ (x + y) % ((2 ^ k.width : Nat) : Int) := Int.emod_nonneg _ (by omega)
  have h := ofNat_toNat_of_nonneg hnn
  rw [evalIntBinT_add_unfold k hs x y, ← BitVec.ofInt_add, BitVec.toNat_ofInt, ofNat_toNat_of_nonneg hnn]

/-- Unsigned `*` folds to the product reduced mod `2^width` (§6.3.1.3p2). -/
theorem consteval_mul_unsigned (k : IntKind) (hs : k.isSigned = false) (x y : Int) :
    evalIntBinT .mul k x y = some ((x * y) % (2 ^ k.width : Nat)) := by
  have hpos : (0 : Int) < ((2 ^ k.width : Nat) : Int) := by
    exact_mod_cast Nat.two_pow_pos k.width
  have hnn : 0 ≤ (x * y) % ((2 ^ k.width : Nat) : Int) := Int.emod_nonneg _ (by omega)
  have h := ofNat_toNat_of_nonneg hnn
  rw [evalIntBinT_mul_unfold k hs x y, ← BitVec.ofInt_mul, BitVec.toNat_ofInt, ofNat_toNat_of_nonneg hnn]

/-! ### Bitwise operations agree with the `BitVec` patterns -/

/-- Signed `&` folds to the two's-complement value of the bitwise and of the truncated
    operand patterns (§6.5.11). -/
theorem consteval_bitAnd_signed (k : IntKind) (hs : k.isSigned = true) (x y : Int) :
    evalIntBinT .bitAnd k x y =
      some (Int.bmod (BitVec.toNat (BitVec.ofInt k.width x) &&&
        BitVec.toNat (BitVec.ofInt k.width y)) (2 ^ k.width)) := by
  simp [evalIntBinT, hs, BitVec.toInt_and]

/-- Signed `|` folds to the two's-complement value of the bitwise or of the truncated
    operand patterns (§6.5.11). -/
theorem consteval_bitOr_signed (k : IntKind) (hs : k.isSigned = true) (x y : Int) :
    evalIntBinT .bitOr k x y =
      some (Int.bmod (BitVec.toNat (BitVec.ofInt k.width x) |||
        BitVec.toNat (BitVec.ofInt k.width y)) (2 ^ k.width)) := by
  simp [evalIntBinT, hs, BitVec.toInt_or]

/-- Signed `^` folds to the two's-complement value of the bitwise xor of the truncated
    operand patterns (§6.5.11). -/
theorem consteval_bitXor_signed (k : IntKind) (hs : k.isSigned = true) (x y : Int) :
    evalIntBinT .bitXor k x y =
      some (Int.bmod (BitVec.toNat (BitVec.ofInt k.width x) ^^^
        BitVec.toNat (BitVec.ofInt k.width y)) (2 ^ k.width)) := by
  simp [evalIntBinT, hs, BitVec.toInt_xor]

/-! ### Shifts -/

/-- For in-range counts, signed `>>` is the arithmetic shift of the truncated pattern (§6.5.7). -/
theorem consteval_shr_signed (k : IntKind) (hs : k.isSigned = true) (x y : Int)
    (hy : 0 ≤ y) (hy2 : y < k.width) :
    evalIntBinT .shr k x y =
      some (BitVec.toInt (BitVec.sshiftRight (BitVec.ofInt k.width x) y.toNat)) := by
  simp [evalIntBinT, hs, hy, hy2]

/-- Shifts with a count outside `0 ≤ y < width` make `<<` undefined (§6.5.7p4). -/
theorem consteval_shl_outOfRange (k : IntKind) (x y : Int) (hy : ¬(0 ≤ y ∧ y < k.width)) :
    evalIntBinT .shl k x y = none := by
  simp [evalIntBinT, hy]

/-- Shifts with a count outside `0 ≤ y < width` make `>>` undefined (§6.5.7p4). -/
theorem consteval_shr_outOfRange (k : IntKind) (x y : Int) (hy : ¬(0 ≤ y ∧ y < k.width)) :
    evalIntBinT .shr k x y = none := by
  simp [evalIntBinT, hy]

/-! ### Division: undefined cases -/

/-- Division by zero is undefined (§6.5.5p4). -/
theorem consteval_div_zero (k : IntKind) (x y : Int) (hy : y = 0) :
    evalIntBinT .div k x y = none := by
  simp [evalIntBinT, hy]

/-- Remainder by zero is undefined (§6.5.5p4). -/
theorem consteval_mod_zero (k : IntKind) (x y : Int) (hy : y = 0) :
    evalIntBinT .mod k x y = none := by
  simp [evalIntBinT, hy]

/-- Signed division `INT_MIN / -1` overflows and is undefined (§6.5.5p5). -/
theorem consteval_div_ovfl (k : IntKind) (hs : k.isSigned = true) (x y : Int)
    (hx : x = k.minVal) (hy : y = -1) :
    evalIntBinT .div k x y = none := by
  simp [evalIntBinT, hs, hx, hy, IntKind.minVal]

/-- Signed remainder `INT_MIN % -1` overflows and is undefined (§6.5.5p5). -/
theorem consteval_mod_ovfl (k : IntKind) (hs : k.isSigned = true) (x y : Int)
    (hx : x = k.minVal) (hy : y = -1) :
    evalIntBinT .mod k x y = none := by
  simp [evalIntBinT, hs, hx, hy, IntKind.minVal]

#print axioms ofInt_add_toInt
#print axioms ofInt_mul_toInt
#print axioms ofInt_sub_toInt
#print axioms ofInt_add_toNat
#print axioms ofInt_mul_toNat
#print axioms ofNat_toNat_of_nonneg
#print axioms evalIntBinT_add_unfold
#print axioms evalIntBinT_mul_unfold
#print axioms consteval_add_signed
#print axioms consteval_sub_signed
#print axioms consteval_mul_signed
#print axioms consteval_add_unsigned
#print axioms consteval_mul_unsigned
#print axioms consteval_bitAnd_signed
#print axioms consteval_bitOr_signed
#print axioms consteval_bitXor_signed
#print axioms consteval_shr_signed
#print axioms consteval_shl_outOfRange
#print axioms consteval_shr_outOfRange
#print axioms consteval_div_zero
#print axioms consteval_mod_zero
#print axioms consteval_div_ovfl
#print axioms consteval_mod_ovfl
end C23.Proofs
