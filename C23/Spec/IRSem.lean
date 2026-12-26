/-
  C23.Spec.IRSem — LOCKED reference semantics (Leader-owned) for IR integer operations on
  `BitVec w`, and structural predicates on IR functions used by proof obligations.
  `IR.Interp` must implement integer `bin` instructions exactly as `evalIntBin`.
-/
import C23.Core.IR

namespace C23.Spec
open C23.IR

/-- Integer binary operation of width `w`; `none` = undefined behaviour
    (division by zero, signed overflow of `sdiv/srem` (INT_MIN / -1), shift count ≥ w). -/
def evalIntBin (op : BinOp) (w : Nat) (x y : BitVec w) : Option (BitVec w) :=
  match op with
  | .add => some (x + y)
  | .sub => some (x - y)
  | .mul => some (x * y)
  | .and => some (x &&& y)
  | .or => some (x ||| y)
  | .xor => some (x ^^^ y)
  | .shl => if y.toNat < w then some (x <<< y.toNat) else none
  | .lshr => if y.toNat < w then some (x >>> y.toNat) else none
  | .ashr => if y.toNat < w then some (x.sshiftRight y.toNat) else none
  | .udiv => if y == 0 then none else some (x / y)
  | .urem => if y == 0 then none else some (x % y)
  | .sdiv =>
    if y == 0 then none
    else if w > 0 && x == BitVec.intMin w && y == BitVec.allOnes w then none
    else some (x.sdiv y)
  | .srem =>
    if y == 0 then none
    else if w > 0 && x == BitVec.intMin w && y == BitVec.allOnes w then none
    else some (x.srem y)
  | _ => none

/-- Every branch target of every block names an existing block label. -/
def branchTargetsExist (f : Func) : Bool :=
  let labels := f.blocks.toList.map (·.label)
  f.blocks.toList.all (fun b =>
    match b.term with
    | .jmp l => labels.contains l
    | .br _ t e => labels.contains t && labels.contains e
    | .switch _ _ cs d => labels.contains d && cs.all (fun (_, l) => labels.contains l)
    | _ => true)

/-- Block labels are pairwise distinct. -/
def labelsUnique (f : Func) : Bool :=
  let labels := f.blocks.toList.map (·.label)
  labels.eraseDups.length == labels.length

end C23.Spec
