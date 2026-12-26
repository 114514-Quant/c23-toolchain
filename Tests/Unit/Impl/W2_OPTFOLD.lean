/-
  Tests.Unit.Impl.W2_OPTFOLD — implementer-owned unit tests of task W2-OPTFOLD (group "impl-w2-optfold").
  Add focused tests for your own code here (test-driven). Every case must pass.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_OPTFOLD
open C23 C23.IR C23.Test

/-! ### Helpers -/

def im (v : Int) : Val := .imm v
def rg (n : Nat) : Val := .reg n

def blkOf (l : Label) (is : List Inst) (t : Term) : Block :=
  { label := l, insts := is.toArray, term := t }

def fnOf (name : String) (rt : RetKind) (bs : List Block) (nv : Nat) : Func :=
  { name := name, params := [], ret := rt, blocks := bs.toArray, slots := #[], numVRegs := nv }

/-- `Opt.foldConst` on two's-complement operands, rendered as `Option Int`. -/
def fc (op : BinOp) (w : Nat) (x y : Int) : Option Int :=
  match Opt.foldConst op w (BitVec.ofInt w x) (BitVec.ofInt w y) with
  | some r => some r.toInt
  | none => none

/-- First instruction of the first block after `Opt.foldFunc`. -/
def firstInst (f : Func) : Inst :=
  match f.blocks[0]? with
  | some b => match b.insts[0]? with
    | some i => i
    | none => .trap
  | none => .trap

/-- Terminator of block `l` after `Opt.foldFunc`. -/
def termOf (f : Func) (l : Label) : Term :=
  match f.blocks.find? (fun b => b.label == l) with
  | some b => b.term
  | none => .unreachable

/-! ### Test functions -/

def fConstBin : Func := fnOf "f" .void [blkOf 0 [.bin 1 .add .i32 (im 1) (im 2)] (.ret none)] 2
def fVarBin : Func := fnOf "f" .void [blkOf 0 [.bin 1 .add .i32 (rg 0) (im 2)] (.ret none)] 1
def fAddZero : Func := fnOf "f" .void [blkOf 0 [.bin 1 .add .i32 (rg 0) (im 0)] (.ret none)] 1
def fMul8 : Func := fnOf "f" .void [blkOf 0 [.bin 1 .mul .i32 (rg 0) (im 8)] (.ret none)] 1
def fDivUB : Func := fnOf "f" .void [blkOf 0 [.bin 1 .sdiv .i32 (rg 0) (im 0)] (.ret none)] 1
def fBrTrue : Func := fnOf "f" .void
  [blkOf 0 [] (.br (im 5) 1 2), blkOf 1 [] (.ret none), blkOf 2 [] (.ret none)] 1
def fBrFalse : Func := fnOf "f" .void
  [blkOf 0 [] (.br (im 0) 1 2), blkOf 1 [] (.ret none), blkOf 2 [] (.ret none)] 1
def fBrVar : Func := fnOf "f" .void
  [blkOf 0 [] (.br (rg 0) 1 2), blkOf 1 [] (.ret none), blkOf 2 [] (.ret none)] 1

def cases : List Case := [
  -- foldConst: concrete values (two's complement, wrapping)
  eq "impl fc add" (fun _ => fc .add 32 1 2) (some 3),
  eq "impl fc add wrap w8" (fun _ => fc .add 8 200 100) (some 44),
  eq "impl fc sub" (fun _ => fc .sub 32 5 8) (some (-3)),
  eq "impl fc mul" (fun _ => fc .mul 32 7 6) (some 42),
  eq "impl fc and" (fun _ => fc .and 32 12 10) (some 8),
  eq "impl fc or" (fun _ => fc .or 32 12 10) (some 14),
  eq "impl fc xor" (fun _ => fc .xor 32 12 10) (some 6),
  eq "impl fc lshr" (fun _ => fc .lshr 32 (-1) 28) (some 15),
  eq "impl fc ashr" (fun _ => fc .ashr 32 (-16) 2) (some (-4)),
  eq "impl fc udiv" (fun _ => fc .udiv 32 100 7) (some 14),
  eq "impl fc urem" (fun _ => fc .urem 32 100 7) (some 2),
  eq "impl fc sdiv trunc" (fun _ => fc .sdiv 32 (-7) 2) (some (-3)),
  eq "impl fc srem" (fun _ => fc .srem 32 (-7) (-2)) (some (-1)),
  -- UB / non-folding cases
  eq "impl fc sdiv 0" (fun _ => fc .sdiv 32 7 0) none,
  eq "impl fc udiv 0" (fun _ => fc .udiv 32 7 0) none,
  eq "impl fc srem 0" (fun _ => fc .urem 32 7 0) none,
  eq "impl fc sdiv INT_MIN/-1" (fun _ => fc .sdiv 32 (-2147483648) (-1)) none,
  eq "impl fc shl >= w" (fun _ => fc .shl 32 1 32) none,
  eq "impl fc lshr >= w" (fun _ => fc .lshr 32 1 32) none,
  eq "impl fc ashr >= w" (fun _ => fc .ashr 32 1 32) none,
  eq "impl fc float op" (fun _ => fc .fadd 32 1 2) none,
  -- rightConstRewrite
  eq "impl rw add 0" (fun _ => Opt.rightConstRewrite .add 32 0) (some .left),
  eq "impl rw sub 0" (fun _ => Opt.rightConstRewrite .sub 32 0) (some .left),
  eq "impl rw mul 8" (fun _ => Opt.rightConstRewrite .mul 32 8) (some (.shl 3)),
  eq "impl rw mul 1" (fun _ => Opt.rightConstRewrite .mul 32 1) (some .left),
  eq "impl rw mul 0" (fun _ => Opt.rightConstRewrite .mul 32 0) (some (.const 0)),
  eq "impl rw and 0" (fun _ => Opt.rightConstRewrite .and 32 0) (some (.const 0)),
  eq "impl rw and 5 none" (fun _ => Opt.rightConstRewrite .and 32 5) none,
  eq "impl rw or 0" (fun _ => Opt.rightConstRewrite .or 32 0) (some .left),
  eq "impl rw xor 0" (fun _ => Opt.rightConstRewrite .xor 32 0) (some .left),
  eq "impl rw shl 0" (fun _ => Opt.rightConstRewrite .shl 32 0) (some .left),
  eq "impl rw sdiv 1" (fun _ => Opt.rightConstRewrite .sdiv 32 1) (some .left),
  eq "impl rw udiv 1" (fun _ => Opt.rightConstRewrite .udiv 32 1) (some .left),
  eq "impl rw sdiv 1 w1" (fun _ => Opt.rightConstRewrite .sdiv 1 1) none,
  eq "impl rw add 5" (fun _ => Opt.rightConstRewrite .add 32 5) none,
  eq "impl rw mul 3" (fun _ => Opt.rightConstRewrite .mul 32 3) none,
  eq "impl rw sub 1" (fun _ => Opt.rightConstRewrite .sub 32 1) none,
  -- Rewrite.apply
  eq "impl apply shl" (fun _ =>
    (Opt.Rewrite.apply (.shl 3) (BitVec.ofInt 32 12345)).toInt) 98760,
  eq "impl apply left" (fun _ =>
    (Opt.Rewrite.apply .left (BitVec.ofInt 32 12345)).toInt) 12345,
  eq "impl apply const 0" (fun _ =>
    (Opt.Rewrite.apply (.const 0) (BitVec.ofInt 32 12345)) == 0#32) true,
  -- fold through foldFunc
  eq "impl func folds const bin" (fun _ => firstInst (Opt.foldFunc fConstBin))
    (Inst.copy 1 .i32 (im 3)),
  eq "impl func keeps var bin" (fun _ => firstInst (Opt.foldFunc fVarBin))
    (Inst.bin 1 .add .i32 (rg 0) (im 2)),
  eq "impl func folds add 0" (fun _ => firstInst (Opt.foldFunc fAddZero))
    (Inst.copy 1 .i32 (rg 0)),
  eq "impl func folds mul 8" (fun _ => firstInst (Opt.foldFunc fMul8))
    (Inst.bin 1 .shl .i32 (rg 0) (im 3)),
  eq "impl func keeps sdiv 0" (fun _ => firstInst (Opt.foldFunc fDivUB))
    (Inst.bin 1 .sdiv .i32 (rg 0) (im 0)),
  eq "impl func folds br true" (fun _ => termOf (Opt.foldFunc fBrTrue) 0) (Term.jmp 1),
  eq "impl func folds br false" (fun _ => termOf (Opt.foldFunc fBrFalse) 0) (Term.jmp 2),
  eq "impl func keeps var br" (fun _ => termOf (Opt.foldFunc fBrVar) 0)
    (Term.br (rg 0) 1 2),
  -- structure preserved
  eq "impl func keeps name" (fun _ => (Opt.foldFunc fConstBin).name) "f",
  eq "impl func keeps numVRegs" (fun _ => (Opt.foldFunc fConstBin).numVRegs) 2,
  eq "impl func keeps blocks" (fun _ => (Opt.foldFunc fConstBin).blocks.size) 1,
  eq "impl func idempotent" (fun _ => Opt.foldFunc (Opt.foldFunc fConstBin) == Opt.foldFunc fConstBin) true
]

def group : Group := { name := "impl-w2-optfold", cases := cases }

end Tests.Unit.Impl.W2_OPTFOLD
