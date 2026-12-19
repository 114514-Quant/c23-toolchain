/-
  C23.Spec.Obligations — LOCKED proof obligations (Leader-owned).
  Each `def Obl.X : Prop` must be proved by the owning task as `theorem C23.Proofs.X : C23.Obl.X`
  in its file `C23/Proofs/<Area>.lean`. `Obligations/<TASK>.lean` checks the theorem has exactly
  this type and prints its axioms (allowed: propext, Classical.choice, Quot.sound, and
  Lean.ofReduceBool only via `bv_decide`). `sorry`, `native_decide`, `axiom`, `admit` are rejected.
-/
import C23.Lex.Utf8
import C23.Sema.Types
import C23.Sema.Layout
import C23.PP.IfExpr
import C23.Opt.Fold
import C23.Opt.CFG
import C23.IR.Verify
import C23.Spec.IRSem
import C23.Core.Obj

namespace C23.Obl
open C23

/-! ### W2-LEX — UTF-8 / UTF-16 -/

def utf8_roundtrip : Prop :=
  ∀ (c : Char) (rest : List UInt8), Lex.Utf8.decode (Lex.Utf8.encode c ++ rest) = some (c, rest)

def utf8_length : Prop :=
  ∀ c : Char, 1 ≤ (Lex.Utf8.encode c).length ∧ (Lex.Utf8.encode c).length ≤ 4 ∧
    ((Lex.Utf8.encode c).length = 1 ↔ c.val.toNat < 0x80)

def utf16_roundtrip : Prop :=
  ∀ (c : Char) (rest : List Nat), Lex.Utf8.decode16 (Lex.Utf8.encode16 c ++ rest) = some (c, rest)

/-! ### W2-STYPES — promotions and usual arithmetic conversions -/

def promote_idem : Prop :=
  ∀ k : IntKind, Sema.integerPromote (Sema.integerPromote k) = Sema.integerPromote k

/-- Standard integer types of rank below `int` promote to `int` (all their values fit). -/
def promote_small : Prop :=
  ∀ k : IntKind, k.rank < IntKind.int.rank → k.isBitInt = false → Sema.integerPromote k = .int

/-- Types of rank ≥ int and bit-precise types are unchanged. -/
def promote_large_id : Prop :=
  ∀ k : IntKind, (IntKind.int.rank ≤ k.rank ∨ k.isBitInt = true) → Sema.integerPromote k = k

def uac_comm : Prop :=
  ∀ a b : ArithType, Sema.usualArith a b = Sema.usualArith b a

/-- The common type of two integer types has rank ≥ both (after promotion) and is an integer type. -/
def uac_int_rank : Prop :=
  ∀ a b : IntKind, ∃ c, Sema.usualArith (.int a) (.int b) = .int c ∧
    (Sema.integerPromote a).rank ≤ c.rank ∧ (Sema.integerPromote b).rank ≤ c.rank

/-- If either operand is floating, the result is the floating type of greater rank. -/
def uac_float : Prop :=
  ∀ (f : FloatKind) (k : IntKind), Sema.usualArith (.float f) (.int k) = .float f

/-- Same signedness → the type of greater rank (§6.3.1.8). -/
def uac_same_sign : Prop :=
  ∀ a b : IntKind,
    (Sema.integerPromote a).isSigned = (Sema.integerPromote b).isSigned →
    (Sema.integerPromote b).rank ≤ (Sema.integerPromote a).rank →
    Sema.usualArith (.int a) (.int b) = .int (Sema.integerPromote a)

/-! ### W2-SLAYOUT — pure layout core -/

/-- Each member offset is a multiple of its alignment (non-bit-field members). -/
def layout_aligned : Prop :=
  ∀ (u : Bool) (fs : List Sema.FieldSpec), (∀ f ∈ fs, 0 < f.align) →
    ∀ (i : Nat) (f : Sema.FieldSpec) (p : Sema.FieldPos), fs[i]? = some f → (Sema.layoutFields u fs).fields[i]? = some p →
      f.bitWidth = none → p.offset % f.align = 0

/-- Every member lies within the object. -/
def layout_within : Prop :=
  ∀ (u : Bool) (fs : List Sema.FieldSpec), (∀ f ∈ fs, 0 < f.align) →
    ∀ (i : Nat) (f : Sema.FieldSpec) (p : Sema.FieldPos), fs[i]? = some f → (Sema.layoutFields u fs).fields[i]? = some p →
      p.offset + f.size ≤ (Sema.layoutFields u fs).size

/-- Struct members (non-bit-fields) do not overlap: later members start after earlier ones end. -/
def layout_disjoint : Prop :=
  ∀ (fs : List Sema.FieldSpec), (∀ f ∈ fs, 0 < f.align) →
    ∀ (i j : Nat) (fi fj : Sema.FieldSpec) (pi pj : Sema.FieldPos), i < j →
      fs[i]? = some fi → fs[j]? = some fj → fi.bitWidth = none → fj.bitWidth = none →
      (Sema.layoutFields false fs).fields[i]? = some pi → (Sema.layoutFields false fs).fields[j]? = some pj →
      pi.offset + fi.size ≤ pj.offset

/-- The size is a multiple of the alignment, which is ≥ 1 and divisible by every member alignment. -/
def layout_size_align : Prop :=
  ∀ (u : Bool) (fs : List Sema.FieldSpec), (∀ f ∈ fs, 0 < f.align) →
    let r := Sema.layoutFields u fs
    0 < r.align ∧ r.size % r.align = 0 ∧ (∀ f ∈ fs, r.align % f.align = 0) ∧ r.fields.length = fs.length

/-! ### W2-SCONST — integer conversion (wrap) on the core `IntKind.wrap` -/

def wrap_inRange : Prop :=
  ∀ (k : IntKind) (v : Int), 0 < k.width → k.inRange (k.wrap v) = true

/-- `0 < k.width`: `_BitInt` of width 0 is not a C type, and the statement is false for it
    (`_BitInt(signed, 0)` has `inRange (-1)` but `wrap (-1) = 0`). Fixed by FIX-OBL-1. -/
def wrap_id : Prop :=
  ∀ (k : IntKind) (v : Int), 0 < k.width → k ≠ .bool → k.inRange v = true → k.wrap v = v

/-! ### W2-PPIF — #if arithmetic -/

def pp_add_bits : Prop :=
  ∀ a b r : PP.PPValue, PP.ppBinOp .add a b = some r → r.bits = a.bits + b.bits

def pp_unsigned_contagious : Prop :=
  ∀ a b r : PP.PPValue, PP.ppBinOp .add a b = some r → r.unsigned = (a.unsigned || b.unsigned)

def pp_div_zero : Prop :=
  ∀ a b : PP.PPValue, b.bits = 0 → PP.ppBinOp .div a b = none ∧ PP.ppBinOp .mod a b = none

def pp_cmp_signed_int : Prop :=
  ∀ a b r : PP.PPValue, PP.ppBinOp .lt a b = some r → r.unsigned = false ∧ (r.bits = 0 ∨ r.bits = 1)

/-! ### W2-OPTFOLD — constant folding and algebraic rewrites agree with the reference semantics -/

def fold_sound : Prop :=
  ∀ (op : IR.BinOp) (w : Nat) (x y r : BitVec w), Opt.foldConst op w x y = some r → Spec.evalIntBin op w x y = some r

/-- Folding is complete for the defined, non-division operations add/sub/mul/and/or/xor. -/
def fold_total_basic : Prop :=
  ∀ (op : IR.BinOp) (w : Nat) (x y : BitVec w),
    op ∈ [IR.BinOp.add, .sub, .mul, .and, .or, .xor] → Opt.foldConst op w x y = Spec.evalIntBin op w x y

def rewrite_sound : Prop :=
  ∀ (op : IR.BinOp) (w c : Nat) (rw : Opt.Rewrite) (x : BitVec w), 0 < w →
    Opt.rightConstRewrite op w c = some rw → Spec.evalIntBin op w x (BitVec.ofNat w c) = some (rw.apply x)

/-! ### W2-IRVERIFY / W2-OPTCFG — IR structural invariants -/

def verify_targets : Prop :=
  ∀ (m : IR.Module) (f : IR.Func), IR.verifyFunc m f = .ok () → Spec.branchTargetsExist f = true

def verify_unique : Prop :=
  ∀ (m : IR.Module) (f : IR.Func), IR.verifyFunc m f = .ok () → Spec.labelsUnique f = true

def cfg_targets : Prop :=
  ∀ f : IR.Func, Spec.branchTargetsExist f = true → Spec.labelsUnique f = true →
    Spec.branchTargetsExist (Opt.simplifyFunc f) = true ∧ Spec.labelsUnique (Opt.simplifyFunc f) = true

def cfg_entry : Prop :=
  ∀ f : IR.Func, (Opt.simplifyFunc f).blocks[0]?.map (·.label) = f.blocks[0]?.map (·.label)

/-! ### W2-ELFREL — little-endian codec (core helpers in C23.Core.Obj) -/

def le_roundtrip : Prop :=
  ∀ (n v : Nat), v < 256 ^ n → Obj.decodeLE (Obj.leBytes n v) = v

def le_length : Prop :=
  ∀ (n v : Nat), (Obj.leBytes n v).length = n

end C23.Obl
