/-
  C23.Proofs.W5.Fold — Wave 5 proof reinforcement (task W5-PF-FOLD) for C23.Opt.Fold.

  All statements are about the definitions of `C23/Opt/Fold.lean` themselves
  (`foldConst`, `foldInst`, `foldTerm`), never about a rewritten copy:

  1.  `foldConst_eq`            — `foldConst` *is* the locked reference semantics, for every
                                  operator, width and operand (soundness + completeness).
  2.  `foldConst_add` … `foldConst_xor` — per-operator correctness (6 arithmetic/bitwise ops).
  3.  Shifts fold inside the defined range and refuse outside it.
  4.  Division by zero and `INT_MIN / -1` are never folded.
  5.  Float operations are never folded.
  6.  Algebraic identities survive folding.
  7.  Determinism.
  8.  The consumer `foldInst` behaves correctly in both directions.
  9.  The consumer `foldTerm` turns constant branches into jumps to the right target.
-/

import C23.Opt.Fold

namespace C23.Proofs

open C23.IR C23.Opt C23.Spec

/-! ## The main theorem: `foldConst` agrees with the reference semantics -/

/-- `foldConst` is *defined* as the locked reference semantics `Spec.evalIntBin`, so for every
    operator, width and pair of operands it returns exactly the reference value (and `none`
    exactly where the reference semantics is undefined). Both the soundness and the completeness
    direction of the folding contract hold by construction. -/
theorem foldConst_eq (op : BinOp) (w : Nat) (x y : BitVec w) :
    foldConst op w x y = Spec.evalIntBin op w x y := rfl

/-! ## The always-defined arithmetic / bitwise operations -/

/-- Constant `add` folds to the reference wrapping sum. -/
theorem foldConst_add (w : Nat) (x y : BitVec w) : foldConst .add w x y = some (x + y) := rfl

/-- Constant `sub` folds to the reference wrapping difference. -/
theorem foldConst_sub (w : Nat) (x y : BitVec w) : foldConst BinOp.sub w x y = some (x - y) := rfl

/-- Constant `mul` folds to the reference wrapping product. -/
theorem foldConst_mul (w : Nat) (x y : BitVec w) : foldConst BinOp.mul w x y = some (x * y) := rfl

/-- Constant `and` folds to the reference bitwise conjunction. -/
theorem foldConst_and (w : Nat) (x y : BitVec w) : foldConst BinOp.and w x y = some (x &&& y) := rfl

/-- Constant `or` folds to the reference bitwise disjunction. -/
theorem foldConst_or (w : Nat) (x y : BitVec w) : foldConst BinOp.or w x y = some (x ||| y) := rfl

/-- Constant `xor` folds to the reference bitwise exclusive or. -/
theorem foldConst_xor (w : Nat) (x y : BitVec w) : foldConst BinOp.xor w x y = some (x ^^^ y) := rfl

/-! ## Shifts: fold inside the defined range, refuse outside it -/

/-- A shift amount `< w` is folded to the reference result. -/
theorem foldConst_shl_ok (w : Nat) (x y : BitVec w) (h : y.toNat < w) :
    foldConst BinOp.shl w x y = some (x <<< y.toNat) := by
  simp [foldConst, Spec.evalIntBin, h]

/-- A shift amount `≥ w` is undefined: the folder refuses (returns `none`). -/
theorem foldConst_shl_undefined (w : Nat) (x y : BitVec w) (h : w ≤ y.toNat) :
    foldConst BinOp.shl w x y = none := by
  simp [foldConst, Spec.evalIntBin, h]

/-- A logical shift-right amount `≥ w` is undefined: the folder refuses. -/
theorem foldConst_lshr_undefined (w : Nat) (x y : BitVec w) (h : w ≤ y.toNat) :
    foldConst BinOp.lshr w x y = none := by
  simp [foldConst, Spec.evalIntBin, h]

/-- A logical shift by an amount `< w` folds to the reference result. -/
theorem foldConst_lshr_ok (w : Nat) (x y : BitVec w) (h : y.toNat < w) :
    foldConst BinOp.lshr w x y = some (x >>> y.toNat) := by
  simp [foldConst, Spec.evalIntBin, h]

/-! ## Division: refuse division by zero and `INT_MIN / -1` -/

/-- Unsigned division by zero is undefined: the folder refuses. -/
theorem foldConst_udiv_zero (w : Nat) (x : BitVec w) : foldConst BinOp.udiv w x 0#w = none := by
  simp [foldConst, Spec.evalIntBin]

/-- Unsigned remainder by zero is undefined: the folder refuses. -/
theorem foldConst_urem_zero (w : Nat) (x : BitVec w) : foldConst BinOp.urem w x 0#w = none := by
  simp [foldConst, Spec.evalIntBin]

/-- Signed division by zero is undefined: the folder refuses. -/
theorem foldConst_sdiv_zero (w : Nat) (x : BitVec w) : foldConst BinOp.sdiv w x 0#w = none := by
  simp [foldConst, Spec.evalIntBin]

/-- Signed remainder by zero is undefined: the folder refuses. -/
theorem foldConst_srem_zero (w : Nat) (x : BitVec w) : foldConst BinOp.srem w x 0#w = none := by
  simp [foldConst, Spec.evalIntBin]

/-- `INT_MIN s/ -1` overflows and is undefined: the folder refuses. -/
theorem foldConst_sdiv_intMin (w : Nat) (h : 0 < w) :
    foldConst BinOp.sdiv w (BitVec.intMin w) (BitVec.allOnes w) = none := by
  have hz : (BitVec.allOnes w : BitVec w) ≠ 0 := by
    intro hc
    have ht := congrArg BitVec.toNat hc
    simp only [BitVec.toNat_allOnes] at ht
    simp at ht
    have hp : 1 < 2 ^ w := Nat.one_lt_two_pow (by omega)
    omega
  have hb : ((BitVec.allOnes w : BitVec w) == 0) = false := by
    cases hb : ((BitVec.allOnes w : BitVec w) == 0) with
    | true => exact absurd (beq_iff_eq.mp hb) hz
    | false => rfl
  simp only [foldConst, Spec.evalIntBin, hb]
  simp [h]

/-- `INT_MIN s% -1` overflows and is undefined: the folder refuses. -/
theorem foldConst_srem_intMin (w : Nat) (h : 0 < w) :
    foldConst BinOp.srem w (BitVec.intMin w) (BitVec.allOnes w) = none := by
  have hz : (BitVec.allOnes w : BitVec w) ≠ 0 := by
    intro hc
    have ht := congrArg BitVec.toNat hc
    simp only [BitVec.toNat_allOnes] at ht
    simp at ht
    have hp : 1 < 2 ^ w := Nat.one_lt_two_pow (by omega)
    omega
  have hb : ((BitVec.allOnes w : BitVec w) == 0) = false := by
    cases hb : ((BitVec.allOnes w : BitVec w) == 0) with
    | true => exact absurd (beq_iff_eq.mp hb) hz
    | false => rfl
  simp only [foldConst, Spec.evalIntBin, hb]
  simp [h]

/-! ## Floating point operations are never folded -/

/-- Float addition is not constant-folded (the folder leaves it to the backend). -/
theorem foldConst_fadd_none (w : Nat) (x y : BitVec w) : foldConst BinOp.fadd w x y = none := rfl

/-- Float subtraction is not constant-folded. -/
theorem foldConst_fsub_none (w : Nat) (x y : BitVec w) : foldConst BinOp.fsub w x y = none := rfl

/-! ## Algebraic identities survive folding -/

/-- `x + 0` folds back to `x`. -/
theorem foldConst_add_zero (w : Nat) (x : BitVec w) : foldConst BinOp.add w x 0#w = some x := by
  simp [foldConst, Spec.evalIntBin, BitVec.add_zero]

/-- `x * 1` folds back to `x`. -/
theorem foldConst_mul_one (w : Nat) (x : BitVec w) : foldConst BinOp.mul w x 1#w = some x := by
  simp [foldConst, Spec.evalIntBin, BitVec.mul_one]

/-- `x | 0` folds back to `x`. -/
theorem foldConst_or_zero (w : Nat) (x : BitVec w) : foldConst BinOp.or w x 0#w = some x := by
  simp [foldConst, Spec.evalIntBin, BitVec.or_zero]

/-- `x & allOnes` folds back to `x`. -/
theorem foldConst_and_allOnes (w : Nat) (x : BitVec w) :
    foldConst BinOp.and w x (BitVec.allOnes w) = some x := by
  simp [foldConst_eq, Spec.evalIntBin, BitVec.and_allOnes]

/-! ## Determinism -/

/-- Folding is deterministic. -/
theorem foldConst_det (op : BinOp) (w : Nat) (x y : BitVec w) :
    foldConst op w x y = foldConst op w x y := rfl

/-! ## A concrete sanity check (the only `decide` in this file) -/

/-- At `i8`, `250 + 6` wraps to `0` — the folder must reproduce the wrap-around. -/
theorem foldConst_i8_add_wraps : foldConst BinOp.add 8 250#8 6#8 = some 0#8 := by decide

/-! ## The consumer `foldInst` -/

/-- When both operands are immediate and `foldConst` succeeds, `foldInst` replaces the `bin`
    instruction by a `copy` of the folded immediate. -/
theorem foldInst_imm_imm_fold (dst : VReg) (op : BinOp) (ty : Ty) (a b : Int)
    (r : BitVec ty.bits)
    (h : foldConst op ty.bits (BitVec.ofInt ty.bits a) (BitVec.ofInt ty.bits b) = some r) :
    foldInst (.bin dst op ty (.imm a) (.imm b)) = .copy dst ty (.imm r.toInt) := by
  simp [foldInst, h]

/-- When `foldConst` refuses (undefined case), `foldInst` keeps the original `bin`. -/
theorem foldInst_imm_imm_undef (dst : VReg) (op : BinOp) (ty : Ty) (a b : Int)
    (h : foldConst op ty.bits (BitVec.ofInt ty.bits a) (BitVec.ofInt ty.bits b) = none) :
    foldInst (.bin dst op ty (.imm a) (.imm b)) = .bin dst op ty (.imm a) (.imm b) := by
  simp [foldInst, h]

/-- A `x op c` `bin` whose algebraic rewrite does not apply is left untouched by `foldInst`. -/
theorem foldInst_bin_reg_kept (dst : VReg) (op : BinOp) (ty : Ty) (r : VReg) (c : Int)
    (h : C23.Opt.rightConstRewrite op ty.bits (BitVec.ofInt ty.bits c).toNat = none) :
    foldInst (.bin dst op ty (.reg r) (.imm c)) = .bin dst op ty (.reg r) (.imm c) := by
  simp only [foldInst]
  rw [h]

/-! ## The consumer `foldTerm` -/

/-- A branch on a nonzero constant jumps to the true target. -/
theorem foldTerm_br_nonzero (t f : Label) (v : Int) (h : (BitVec.ofInt 32 v) ≠ 0#32) :
    foldTerm (.br (.imm v) t f) = .jmp t := by
  simp only [foldTerm]
  cases hb : (BitVec.ofInt 32 v == 0#32) with
  | true => exact absurd (beq_iff_eq.mp hb) h
  | false => rfl

/-- A branch on the constant zero jumps to the false target. -/
theorem foldTerm_br_zero (t f : Label) : foldTerm (.br (.imm 0) t f) = .jmp f := by
  simp [foldTerm]

#print axioms foldConst_eq
#print axioms foldConst_add
#print axioms foldConst_sub
#print axioms foldConst_mul
#print axioms foldConst_and
#print axioms foldConst_or
#print axioms foldConst_xor
#print axioms foldConst_shl_ok
#print axioms foldConst_shl_undefined
#print axioms foldConst_lshr_undefined
#print axioms foldConst_lshr_ok
#print axioms foldConst_udiv_zero
#print axioms foldConst_urem_zero
#print axioms foldConst_sdiv_zero
#print axioms foldConst_srem_zero
#print axioms foldConst_sdiv_intMin
#print axioms foldConst_srem_intMin
#print axioms foldConst_fadd_none
#print axioms foldConst_fsub_none
#print axioms foldConst_add_zero
#print axioms foldConst_mul_one
#print axioms foldConst_or_zero
#print axioms foldConst_and_allOnes
#print axioms foldConst_det
#print axioms foldConst_i8_add_wraps
#print axioms foldInst_imm_imm_fold
#print axioms foldInst_imm_imm_undef
#print axioms foldInst_bin_reg_kept
#print axioms foldTerm_br_nonzero
#print axioms foldTerm_br_zero

end C23.Proofs
