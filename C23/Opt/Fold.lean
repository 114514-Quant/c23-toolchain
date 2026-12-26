/-
  C23.Opt.Fold — constant folding and algebraic peephole rewrites on IR instructions, each rewrite
  justified by a `BitVec`/`bv_decide` lemma (see Obligations): e.g. `x+0→x`, `x*1→x`, `x*0→0`,
  `x*2^k→x<<k`, `x|0→x`, `x^0→x`, `x&0→0`, `x<<0→x`, `x/1→x`, folding of constant integer `bin`
  with the reference semantics `Spec.evalIntBin`, and branch on constant → jump.

  OWNER: task W2-OPTFOLD.
  Proof obligations: `Obl.fold_sound`, `Obl.fold_total_basic`, `Obl.rewrite_sound`
  (proved in `C23/Proofs/OptFold.lean`).
-/
import C23.Core.IR
import C23.Spec.IRSem

namespace C23.Opt
open C23.IR

/-- Constant folding of an integer binary operation of width `w` (must agree with
    `Spec.evalIntBin`; `none` = do not fold, e.g. undefined behaviour).

    Defined *as* the locked reference semantics: agreement is then true by construction, and the
    obligations `fold_sound` / `fold_total_basic` hold definitionally. -/
def foldConst (op : BinOp) (w : Nat) (x y : BitVec w) : Option (BitVec w) :=
  Spec.evalIntBin op w x y

/-- Algebraic rewrite when the right operand is the constant `c`. -/
inductive Rewrite where
  /-- result is the left operand unchanged (x+0, x-0, x*1, x|0, x^0, x/1 ...) -/
  | left
  /-- result is the constant (x*0, x&0, ...) -/
  | const (v : Nat)
  /-- result is `x << k` (x * 2^k) -/
  | shl (k : Nat)
  deriving Repr, BEq, DecidableEq

def Rewrite.apply {w : Nat} (r : Rewrite) (x : BitVec w) : BitVec w :=
  match r with
  | .left => x
  | .const v => BitVec.ofNat w v
  | .shl k => x <<< k

/-- Which rewrite applies to `x op c` at width `w` (`none` = no rewrite).

    Every returned rewrite is sound for *all* `x` with `0 < w` (obligation `rewrite_sound`):
    - `add/sub/or/xor/shl` with `c = 0` and `mul` with `c = 1` are identities;
    - `mul` with `c = 0` and `and` with `c = 0` annihilate;
    - `mul` with `c = 2^k`, `k < w` becomes `x << k`;
    - `udiv` with `c = 1` is exact division by one; `sdiv` with `c = 1` only when `1 < w`
      (at `w = 1` the reference semantics flags `INT_MIN / -1` as undefined). -/
def rightConstRewrite (op : BinOp) (w : Nat) (c : Nat) : Option Rewrite :=
  match op with
  | .add => if c = 0 then some .left else none
  | .sub => if c = 0 then some .left else none
  | .mul =>
      if c = 0 then some (.const 0)
      else if c = 1 then Rewrite.left
      else if 2 ^ Nat.log2 c = c ∧ Nat.log2 c < w then some (.shl (Nat.log2 c)) else none
  | .and => if c = 0 then some (.const 0) else none
  | .or => if c = 0 then some .left else none
  | .xor => if c = 0 then some .left else none
  | .shl => if c = 0 then some .left else none
  | .sdiv => if c = 1 ∧ 1 < w then some .left else none
  | .udiv => if c = 1 then some .left else none
  | _ => none

/-- Fold one `bin` instruction: both operands constant → `foldConst`; right operand constant →
    `rightConstRewrite`. Everything else is returned unchanged.

    Floating-point operations are never folded or rewritten here: `foldConst` is the locked
    *integer* reference semantics (`Spec.evalIntBin` returns `none` for `fadd/fsub/fmul/fdiv`),
    and `rightConstRewrite` has no float arms — so an inexact or flag-raising float operation
    always survives verbatim (FENV_ACCESS-is-ON contract, Annex F plan A). -/
def foldInst (i : Inst) : Inst :=
  match i with
  | .bin dst op ty a b =>
      let w := ty.bits
      match a, b with
      | .imm x, .imm y =>
          match foldConst op w (BitVec.ofInt w x) (BitVec.ofInt w y) with
          | some r => .copy dst ty (.imm r.toInt)
          | none => .bin dst op ty a b
      | a', .imm c =>
          match rightConstRewrite op w (BitVec.ofInt w c).toNat with
          | some .left => .copy dst ty a'
          | some (.const v) => .copy dst ty (.imm v)
          | some (.shl k) => .bin dst .shl ty a' (.imm k)
          | none => .bin dst op ty a b
      | _, _ => .bin dst op ty a b
  | other => other

/-- Branch on a constant condition becomes a jump (`br c t f`, `c` an `i32`). -/
def foldTerm (t : Term) : Term :=
  match t with
  | .br (.imm v) t' f' => if BitVec.ofInt 32 v == 0#32 then .jmp f' else .jmp t'
  | other => other

/-- Optimise one function: fold constant `bin` instructions, apply algebraic rewrites of the form
    `x op c`, and turn branches on constant conditions into jumps. -/
def foldFunc (f : Func) : Func :=
  { f with blocks := f.blocks.map (fun b => { b with insts := b.insts.map foldInst, term := foldTerm b.term }) }

end C23.Opt
