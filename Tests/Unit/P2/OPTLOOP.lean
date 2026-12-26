/-
  Tests.Unit.P2.OPTLOOP — unit tests of task PH2-OPT-LOOP-GVN (group "p2-optloop", phase 2 / ELEC-500): Opt.GVN and Opt.Loop (interpreter-checked).
  Case names must start with the prefix "p2-optloop:" (verify_task selects the cases by group).
  Every equivalence case runs the IR interpreter on the module before and after the pass and
  requires the same exit code and stdout; structural cases additionally require that redundant
  instructions were actually removed / invariant instructions actually hoisted (a no-op pass
  would fail them), and soundness cases require that unsafe rewrites do NOT happen.
-/
import C23
import C23.Test.Unit
import C23.IR.Interp
import C23.IR.Verify
import C23.Opt.GVN
import C23.Opt.Loop

namespace Tests.Unit.P2.OPTLOOP
open C23 C23.Test C23.IR C23.Opt

/-! ### Constructors -/

def im (v : Int) : Val := .imm v
def rg (n : Nat) : Val := .reg n
def glob (s : String) : Val := .global s 0
def slotv (s : Nat) : Val := .slot s 0

def blkOf (l : Label) (is : List Inst) (t : Term) : Block :=
  { label := l, insts := is.toArray, term := t }

def fnOf (name : String) (rt : RetKind) (bs : List Block)
    (nv : Nat) (sl : List Slot := []) (static : Bool := false) : Func :=
  { name := name, params := [], ret := rt, blocks := bs.toArray, slots := sl.toArray,
    numVRegs := nv, isStatic := static }

def modOf (fs : List Func) (gs : List Global := []) : Module :=
  { globals := gs.toArray, funcs := fs.toArray, externs := [] }

def gZero4 : Global := { name := "g", size := 4, align := 4, init := .none }

def mainOf (m : Module) : Option Func :=
  m.funcs.toList.find? (fun f => f.name == "main")

/-- Replace `main` with `pass main`. -/
def mapMain (pass : Func → Func) (m : Module) : Module :=
  { m with funcs := m.funcs.map (fun f => if f.name == "main" then pass f else f) }

/-! ### Structural helpers -/

def isBinOp (o : BinOp) : Inst → Bool
  | .bin _ op _ _ _ => op == o
  | _ => false

def isLoadI : Inst → Bool
  | .load _ _ _ => true
  | _ => false

def isAtomicLoadI : Inst → Bool
  | .atomicLoad _ _ _ => true
  | _ => false

def isCopyTo (d : VReg) : Inst → Bool
  | .copy dst _ _ => dst == d
  | _ => false

def countI (p : Inst → Bool) (f : Func) : Nat :=
  f.blocks.foldl (fun a b => b.insts.foldl (fun a i => if p i then a + 1 else a) a) 0

def blkHas (f : Func) (l : Label) (p : Inst → Bool) : Bool :=
  match f.blocks.toList.find? (fun b => b.label == l) with
  | some b => b.insts.any p
  | none => false

/-- Interpreter result before/after the pass must agree, and `extra` must hold on the
    transformed `main`. -/
def passCheck (name : String) (pass : Func → Func) (m : Module)
    (extra : Func → Bool) (msg : String) : Case :=
  check name (fun _ =>
    let m' := mapMain pass m
    match interpMain m 200000, interpMain m' 200000 with
    | .ok a, .ok b =>
      a.exitCode == b.exitCode && a.stdout == b.stdout &&
      (match mainOf m' with | some f => extra f | none => false)
    | _, _ => false) msg

/-- The transformed module passes the IR verifier. -/
def verifyCheck (name : String) (pass : Func → Func) (m : Module) : Case :=
  check name (fun _ =>
    match verifyModule (mapMain pass m) with
    | .ok _ => true | .error _ => false)
    "optimised module must pass IR.verifyModule"

def idemCheck (name : String) (m : Module) : Case :=
  check name (fun _ =>
    match mainOf m with
    | some f => gvnOptimize (gvnOptimize f) == gvnOptimize f
    | none => false) "gvn is idempotent"

/-! ### Test modules -/

/-- `t1 = x+5; t2 = x+5; t3 = t1+t2; return t3` — same-block CSE.  Result 12. -/
def mGvn1 : Module :=
  modOf [fnOf "main" (.scalar .i32)
    [blkOf 0 [.store .i32 (slotv 0) (im 1),
              .load 1 .i32 (slotv 0),
              .bin 2 .add .i32 (rg 1) (im 5),
              .bin 3 .add .i32 (rg 1) (im 5),
              .bin 4 .add .i32 (rg 2) (rg 3)]
      (.ret (some (rg 4)))] 5 [⟨4, 4⟩]]

/-- Branch: the arm recomputes an expression the entry already computed. -/
def gvnDom : Module :=
  modOf [fnOf "main" (.scalar .i32)
    [blkOf 0 [.store .i32 (slotv 0) (im 7),
              .load 1 .i32 (slotv 0),
              .bin 2 .add .i32 (rg 1) (im 3),
              .cmp 3 .slt .i32 (rg 1) (im 10)] (.br (rg 3) 1 2),
     blkOf 1 [.bin 4 .add .i32 (rg 1) (im 3)] (.ret (some (rg 4))),
     blkOf 2 [] (.ret (some (im 0)))] 5 [⟨4, 4⟩]]

/-- Diamond: both arms recompute `x*3` from the entry. -/
def gvnDiamond : Module :=
  modOf [fnOf "main" (.scalar .i32)
    [blkOf 0 [.store .i32 (slotv 0) (.imm 5),
              .load 1 .i32 (slotv 0),
              .bin 2 .mul .i32 (rg 1) (.imm 3),
              .cmp 3 .slt .i32 (rg 1) (.imm 10)] (.br (rg 3) 1 2),
     blkOf 1 [.bin 4 .mul .i32 (rg 1) (.imm 3)] (.ret (some (rg 4))),
     blkOf 2 [.bin 5 .mul .i32 (rg 1) (.imm 3)] (.ret (some (rg 5)))] 6 [⟨4, 4⟩]]

/-- Two loads of the same address with no intervening effect → one load. -/
def gvnLoad : Module :=
  modOf [fnOf "main" (.scalar .i32)
    [blkOf 0 [.store .i32 (slotv 0) (im 42),
              .load 1 .i32 (slotv 0),
              .load 2 .i32 (slotv 0),
              .bin 3 .add .i32 (rg 1) (rg 2)]
      (.ret (some (rg 3)))] 4 [⟨4, 4⟩]]

/-- Two loads separated by a store to the same slot → both stay. -/
def gvnEffect : Module :=
  modOf [fnOf "main" (.scalar .i32)
    [blkOf 0 [.store .i32 (slotv 0) (im 1),
              .load 1 .i32 (slotv 0),
              .store .i32 (slotv 0) (im 2),
              .load 2 .i32 (slotv 0),
              .bin 3 .add .i32 (rg 1) (rg 2)]
      (.ret (some (rg 3)))] 4 [⟨4, 4⟩]]

/-- Two loads separated by a call that writes the global → both stay. -/
def gvnCall : Module :=
  modOf [fnOf "set" .void
           [blkOf 0 [.store .i32 (glob "g") (im 7)] (.ret .none)] 0 [] true,
         fnOf "main" (.scalar .i32)
           [blkOf 0 [.load 1 .i32 (glob "g"),
                     .call .none (glob "set") [] false 0,
                     .load 2 .i32 (glob "g"),
                     .bin 3 .add .i32 (rg 1) (rg 2)]
             (.ret (some (rg 3)))] 4 []]
    [gZero4]

/-- The same key `r1+7` appears twice, but `r1` is redefined in between → no merge. -/
def gvnMultiDef : Module :=
  modOf [fnOf "main" (.scalar .i32)
    [blkOf 0 [.copy 1 .i32 (im 100),
              .bin 2 .add .i32 (rg 1) (im 7),
              .copy 1 .i32 (im (-107)),
              .bin 3 .add .i32 (rg 1) (im 7),
              .bin 4 .add .i32 (rg 2) (rg 3)]
      (.ret (some (rg 4)))] 5 [⟨4, 4⟩]]

/-- `s += n*2` ten times with `n` fixed before the loop: the multiply is invariant. -/
def licmLoop : Module :=
  modOf [fnOf "main" (.scalar .i32)
    [blkOf 0 [.store .i32 (slotv 0) (im 0),
              .store .i32 (slotv 1) (im 0),
              .copy 1 .i32 (im 10)] (.jmp 1),
     blkOf 1 [.load 2 .i32 (slotv 0),
              .cmp 3 .slt .i32 (rg 2) (rg 1)] (.br (rg 3) 2 3),
     blkOf 2 [.load 4 .i32 (slotv 1),
              .bin 5 .mul .i32 (rg 1) (im 2),
              .bin 6 .add .i32 (rg 4) (rg 5),
              .store .i32 (slotv 1) (rg 6),
              .load 7 .i32 (slotv 0),
              .bin 8 .add .i32 (rg 7) (im 1),
              .store .i32 (slotv 0) (rg 8)] (.jmp 1),
     blkOf 3 [.load 9 .i32 (slotv 1)] (.ret (some (rg 9)))] 10
    [⟨4, 4⟩, ⟨4, 4⟩, ⟨4, 4⟩]]

/-- Zero-trip loop with an invariant signed division by a register: the division must
    stay in the body (hoisting it would trap on paths where the body never ran). -/
def zeroTrip : Module :=
  modOf [fnOf "main" (.scalar .i32)
    [blkOf 0 [.copy 1 .i32 (im 20),
              .copy 2 .i32 (im 4),
              .copy 3 .i32 (im 0)] (.jmp 1),
     blkOf 1 [.cmp 4 .slt .i32 (rg 3) (im 0)] (.br (rg 4) 2 3),
     blkOf 2 [.bin 5 .sdiv .i32 (rg 1) (rg 2),
              .bin 6 .add .i32 (rg 3) (rg 5),
              .copy 3 .i32 (rg 6)] (.jmp 1),
     blkOf 3 [] (.ret (some (rg 3)))] 7 [⟨4, 4⟩, ⟨4, 4⟩, ⟨4, 4⟩]]

/-- Function without loops: the loop pass must be the identity. -/
def noLoop : Module :=
  modOf [fnOf "main" (.scalar .i32)
    [blkOf 0 [.copy 1 .i32 (im 5)] (.ret (some (rg 1)))] 2 [⟨4, 4⟩]]

/-- Loop body multiplies the loaded accumulator by 3: strength-reduced to shift+sub. -/
def srLoop : Module :=
  modOf [fnOf "main" (.scalar .i32)
    [blkOf 0 [.store .i32 (slotv 0) (im 1),
              .store .i32 (slotv 1) (im 0)] (.jmp 1),
     blkOf 1 [.load 2 .i32 (slotv 1),
              .cmp 3 .slt .i32 (rg 2) (im 5)] (.br (rg 3) 2 3),
     blkOf 2 [.load 4 .i32 (slotv 0),
              .bin 5 .mul .i32 (rg 4) (im 3),
              .bin 6 .add .i32 (rg 4) (rg 5),
              .store .i32 (slotv 0) (rg 6),
              .load 7 .i32 (slotv 1),
              .bin 8 .add .i32 (rg 7) (im 1),
              .store .i32 (slotv 1) (rg 8)] (.jmp 1),
     blkOf 3 [.load 9 .i32 (slotv 0)] (.ret (some (rg 9)))]
    10 [⟨4, 4⟩, ⟨4, 4⟩]]

/-- `s = s*11` twice: 11 is not a power-of-two form, so the multiply stays. -/
def srLoop11 : Module :=
  modOf [fnOf "main" (.scalar .i32)
    [blkOf 0 [.store .i32 (slotv 0) (im 1),
              .store .i32 (slotv 1) (im 0)] (.jmp 1),
     blkOf 1 [.load 2 .i32 (slotv 1),
              .cmp 3 .slt .i32 (rg 2) (im 2)] (.br (rg 3) 2 3),
     blkOf 2 [.load 4 .i32 (slotv 0),
              .bin 5 .mul .i32 (rg 4) (im 11),
              .store .i32 (slotv 0) (rg 5),
              .load 6 .i32 (slotv 1),
              .bin 7 .add .i32 (rg 6) (im 1),
              .store .i32 (slotv 1) (rg 7)] (.jmp 1),
     blkOf 3 [.load 8 .i32 (slotv 0)] (.ret (some (rg 8)))]
    9 [⟨4, 4⟩, ⟨4, 4⟩]]

/-! ### Idempotence of the loop pass -/

def idemLoopCheck (name : String) (m : Module) : Case :=
  check name (fun _ =>
    match mainOf m with
    | some f => loopOptimize f == loopOptimize (loopOptimize f)
    | none => false) "loopOptimize is idempotent"

/-- Two atomic loads of the same object with an atomic store between them: the first load's
    value must not be forwarded to the second (the sub yields 2, not 0). -/
def atomicStoreBetween : Module :=
  modOf [fnOf "main" (.scalar .i32)
    [blkOf 0 [.atomicStore .i32 (slotv 0) (im 5),
              .atomicLoad 1 .i32 (slotv 0),
              .atomicStore .i32 (slotv 0) (im 7),
              .atomicLoad 2 .i32 (slotv 0),
              .bin 3 .sub .i32 (rg 2) (rg 1)]
      (.ret (some (rg 3)))] 4 [⟨4, 4⟩]]

/-- Two atomic loads back to back: atomic loads must not be CSE'd,
    both must remain (the sub yields 0). -/
def atomicNoCse : Module :=
  modOf [fnOf "main" (.scalar .i32)
    [blkOf 0 [.atomicStore .i32 (slotv 0) (im 5),
               .atomicLoad 1 .i32 (slotv 0),
               .atomicLoad 2 .i32 (slotv 0),
               .bin 3 .sub .i32 (rg 2) (rg 1)]
      (.ret (some (rg 3)))] 4 [⟨4, 4⟩]]

/-- GVN must not reuse a copy entry across a redefinition of the copy's destination:
    `r2 = copy r1` records an entry, but `r2` is redefined before the second sub, so the
    second sub must compute `r2 - r4 = 4`, not be CSE'd to the first sub's `0`. -/
def gvnCopyRedef : Module :=
  modOf [fnOf "main" (.scalar .i32)
    [blkOf 0 [.copy 1 .i32 (im 5),
              .copy 4 .i32 (rg 1),
              .copy 2 .i32 (rg 1),
              .bin 6 .sub .i32 (rg 2) (rg 4),
              .copy 2 .i32 (im 9),
              .bin 7 .sub .i32 (rg 2) (rg 4)]
      (.ret (some (rg 7)))] 8 []]

/-- Loop with two body blocks: block 2 holds the hoistable `r7 = copy r2` while block 3
    holds a structurally identical dead copy `r5 = copy r2` (r5 is never used, so it is
    not hoistable).  Hoisting must remove only the hoisted instance; the twins must
    survive in their blocks. -/
def licmTwins : Module :=
  modOf [fnOf "main" (.scalar .i32)
    [blkOf 0 [.store .i32 (slotv 0) (im 0),
              .store .i32 (slotv 1) (im 0),
              .copy 1 .i32 (im 10),
              .copy 2 .i32 (im 1),
              .copy 2 .i32 (im 2)] (.jmp 1),
     blkOf 1 [.load 3 .i32 (slotv 1),
              .cmp 4 .slt .i32 (rg 3) (rg 1)] (.br (rg 4) 2 4),
     blkOf 2 [.load 6 .i32 (slotv 0),
              .copy 7 .i32 (rg 2),
              .copy 5 .i32 (rg 2),
              .bin 8 .add .i32 (rg 6) (rg 7),
              .store .i32 (slotv 0) (rg 8)] (.jmp 3),
     blkOf 3 [.copy 5 .i32 (rg 2),
              .bin 9 .add .i32 (rg 3) (im 1),
              .store .i32 (slotv 1) (rg 9)] (.jmp 1),
     blkOf 4 [.load 10 .i32 (slotv 0)] (.ret (some (rg 10)))] 11
    [⟨4, 4⟩, ⟨4, 4⟩, ⟨4, 4⟩]]

/-- `x = x + x*12` five times: 12 = 2^3 + 2^2, so the multiply must become two shifts
    and an add of the two shift results (not a re-use of the first shift's result). -/
def srAddShift : Module :=
  modOf [fnOf "main" (.scalar .i32)
    [blkOf 0 [.store .i32 (slotv 0) (im 1),
              .store .i32 (slotv 1) (im 0)] (.jmp 1),
     blkOf 1 [.load 2 .i32 (slotv 1),
              .cmp 3 .slt .i32 (rg 2) (im 5)] (.br (rg 3) 2 3),
     blkOf 2 [.load 4 .i32 (slotv 0),
              .bin 5 .mul .i32 (rg 4) (im 12),
              .bin 6 .add .i32 (rg 4) (rg 5),
              .store .i32 (slotv 0) (rg 6),
              .bin 7 .add .i32 (rg 2) (im 1),
              .store .i32 (slotv 1) (rg 7)] (.jmp 1),
     blkOf 3 [.load 8 .i32 (slotv 0)] (.ret (some (rg 8)))]
    9 [⟨4, 4⟩, ⟨4, 4⟩]]

/-! ### The case list -/

def cases : List Case :=
  [ -- GVN / CSE
    passCheck "p2-optloop:same-block" gvnOptimize mGvn1
      (fun f => countI (isBinOp .add) f == 2)
      "one of the three adds must be CSE'd away",
    passCheck "p2-optloop:dominator" gvnOptimize gvnDom
      (fun f => countI (isBinOp .add) f == 1)
      "the arm's recompute of x+3 must be CSE'd away",
    passCheck "p2-optloop:diamond" gvnOptimize gvnDiamond
      (fun f => countI (isBinOp .mul) f == 1)
      "both arms' recomputes of x*3 must be CSE'd away",
    passCheck "p2-optloop:load" gvnOptimize gvnLoad
      (fun f => countI isLoadI f == 1)
      "the second load must be merged into the first",
    passCheck "p2-optloop:effect-store" gvnOptimize gvnEffect
      (fun f => countI isLoadI f == 2)
      "a store between the loads must keep both loads",
    passCheck "p2-optloop:effect-call" gvnOptimize gvnCall
      (fun f => countI isLoadI f == 2)
      "a call between the loads must keep both loads",
    passCheck "p2-optloop:multi-def" gvnOptimize gvnMultiDef
      (fun f => countI (isBinOp .add) f == 3)
      "redefining r1 between the two adds must keep all three adds",
    passCheck "p2-optloop:gvn-copy-redef" gvnOptimize gvnCopyRedef
      (fun f => f.blocks.size == 1)
      "a stale copy entry must not rewrite uses across a redefinition",
    -- atomics must not be value-numbered
    passCheck "p2-optloop:atomic-store-between" gvnOptimize atomicStoreBetween
      (fun f => countI isAtomicLoadI f == 2)
      "an atomic store between two atomic loads must keep both loads",
    passCheck "p2-optloop:atomic-load-no-cse" gvnOptimize atomicNoCse
      (fun f => countI isAtomicLoadI f == 2)
      "two atomic loads of the same object must not be CSE'd",
    -- loop optimizations
    passCheck "p2-optloop:hoist" loopOptimize licmLoop
      (fun f => countI (isBinOp .mul) f == 1 && !blkHas f 2 (isBinOp .mul))
      "the invariant multiply must leave the loop body",
    passCheck "p2-optloop:zero-trip" loopOptimize zeroTrip
      (fun f => blkHas f 2 (isBinOp .sdiv))
      "a trapping invariant division must stay in the body",
    passCheck "p2-optloop:strength" loopOptimize srLoop
      (fun f => countI (isBinOp .mul) f == 0 && countI (isBinOp .shl) f >= 1)
      "mul by 3 must be strength-reduced to shift+sub",
    passCheck "p2-optloop:sr-addshift" loopOptimize srAddShift
      (fun f => countI (isBinOp .mul) f == 0 && countI (isBinOp .shl) f >= 2)
      "mul by 12 = 2^3+2^2 must add the two distinct shift results",
    passCheck "p2-optloop:keep-mul" loopOptimize srLoop11
      (fun f => countI (isBinOp .mul) f == 1)
      "mul by 11 must not be rewritten",
    passCheck "p2-optloop:none" loopOptimize noLoop
      (fun f => f.blocks.size == 1)
      "a function without loops must be unchanged",
    passCheck "p2-optloop:licm-twins" loopOptimize licmTwins
      (fun f => countI (isCopyTo 5) f == 2 && countI (isCopyTo 7) f == 1
        && !blkHas f 2 (isCopyTo 7))
      "hoisting must not delete structurally identical twin copies",
    -- verifier + idempotence
    verifyCheck "p2-optloop:gvn-diamond" gvnOptimize gvnDiamond,
    verifyCheck "p2-optloop:gvn-multidef" gvnOptimize gvnMultiDef,
    verifyCheck "p2-optloop:gvn-copy-redef" gvnOptimize gvnCopyRedef,
    verifyCheck "p2-optloop:licm" loopOptimize licmLoop,
    verifyCheck "p2-optloop:licm-zerotrip" loopOptimize zeroTrip,
    verifyCheck "p2-optloop:licm-twins" loopOptimize licmTwins,
    idemCheck "p2-optloop:gvn-diamond" gvnDiamond,
    idemLoopCheck "p2-optloop:licm" licmLoop,
    idemLoopCheck "p2-optloop:licm-twins" licmTwins]

def group : Group := { name := "p2-optloop", cases := cases }

end Tests.Unit.P2.OPTLOOP
