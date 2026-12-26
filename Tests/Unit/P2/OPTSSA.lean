/-
  Tests.Unit.P2.OPTSSA — unit tests of task PH2-OPT-SSA (group "p2-optssa", phase 2 / ELEC-500):
  Opt.SSA — promotion of non-escaping scalar stack slots (mem2reg), copy propagation, sparse
  conditional constant propagation and dead-code elimination.
  Every equivalence case runs the IR interpreter on the module before and after applying
  `ssaOptimize` to every function and requires the same exit code and stdout; structural cases
  additionally require that the expected rewrite actually happened (a no-op pass would fail
  them), and every optimized module must pass `IR.verifyModule`.
  Case names must start with the prefix "p2-optssa:" (verify_task selects the cases by group).
-/
import C23
import C23.Test.Unit
import C23.IR.Interp
import C23.IR.Verify
namespace Tests.Unit.P2.OPTSSA
open C23 C23.Test C23.IR C23.Opt

/-! ### Constructors -/

def im (v : Int) : Val := .imm v
def rg (n : Nat) : Val := .reg n
def glob (s : String) : Val := .global s 0
def slotv (s : Nat) : Val := .slot s 0
def blkOf (l : Label) (is : List Inst) (t : Term) : Block :=
  { label := l, insts := is.toArray, term := t }
def fnOf (name : String) (ps : List Param) (rt : RetKind) (bs : List Block)
    (nv : Nat) (sl : List Slot := []) (static : Bool := false) : Func :=
  { name := name, params := ps, ret := rt, blocks := bs.toArray, slots := sl.toArray,
    numVRegs := nv, isStatic := static }
def modOf (fs : List Func) (gs : List Global := []) (es : List String := []) : Module :=
  { globals := gs.toArray, funcs := fs.toArray, externs := es }
def callOf (dst : VReg) (sym : String) (args : List Arg) : Inst :=
  .call (CallRet.scalar dst .i32) (glob sym) args false args.length
def callVoid (sym : String) (args : List Arg) : Inst :=
  .call CallRet.none (glob sym) args false args.length
def gZero4 : Global := { name := "g", size := 4, align := 4, init := none }

/-! ### case drivers -/

/-- Apply the scalar pass to every function of the module. -/
def optMod (m : Module) : Module := { m with funcs := m.funcs.map ssaOptimize }

def findFn (m : Module) (name : String) : Option Func :=
  m.funcs.find? (fun f => f.name == name)

/-- Interpreter result before and after the scalar pass must agree
    (both sides failing, e.g. on a constant UB trap, also counts as agreement). -/
def sameCase (name : String) (m : Module) : Case :=
  check name (fun _ =>
    match interpMain m 200000, interpMain (optMod m) 200000 with
    | .ok a, .ok b => a.exitCode == b.exitCode && a.stdout == b.stdout
    | .error a, .error b => a == b
    | _, _ => false)
    "interpreter result changed by the scalar pass"

/-- Same result, both sides defined, and the optimized module passes IR verification. -/
def okCase (name : String) (m : Module) : Case :=
  check name (fun _ =>
    match interpMain m 200000, interpMain (optMod m) 200000, verifyModule (optMod m) with
    | .ok a, .ok b, .ok () => a.exitCode == b.exitCode && a.stdout == b.stdout
    | _, _, _ => false)
    "optimized module diverges or fails IR verification"

/-- Structural predicate on the optimized version of one function. -/
def fnOfMod (m : Module) (opt : Func → Func) (fn : String) : Option Func :=
  findFn { m with funcs := m.funcs.map opt } fn

/-- Structural predicate on the optimized version of one function. -/
def fnCase (name : String) (m : Module) (fn : String) (p : Func → Bool) (msg : String) : Case :=
  check name (fun _ =>
    match findFn (optMod m) fn with
    | some f => p f
    | none => false)
    msg

/-- Like `fnCase`, but against a chosen optimizer (`gvnOptimize`, `loopOptimize`, …). -/
def optCase (name : String) (m : Module) (opt : Func → Func) (fn : String)
    (p : Func → Bool) (msg : String) : Case :=
  check name (fun _ =>
    match fnOfMod m opt fn with
    | some f => p f
    | none => false)
    msg

/-! ### inst classification predicates -/

def isBin : Inst → Bool
  | .bin _ _ _ _ _ => true | _ => false
def isCmp : Inst → Bool
  | .cmp _ _ _ _ _ => true | _ => false
def isCopy : Inst → Bool
  | .copy _ _ _ => true | _ => false
def isLoad : Inst → Bool
  | .load _ _ _ => true | _ => false
def isStore : Inst → Bool
  | .store _ _ _ => true | _ => false
def isAtomic : Inst → Bool
  | .atomicLoad _ _ _ => true
  | .atomicStore _ _ _ => true
  | .atomicRMW _ _ _ _ _ => true
  | .cmpxchg _ _ _ _ _ => true
  | _ => false
def isDbg : Inst → Bool
  | .dbgLoc _ => true | _ => false
def isFence : Inst → Bool
  | .fence _ => true | _ => false

def countInst (f : Func) (p : Inst → Bool) : Nat :=
  f.blocks.foldl (fun n b => n + b.insts.foldl (fun m i => if p i then m + 1 else m) 0) 0

def hasBr : Func → Bool :=
  fun f => f.blocks.any (fun b => match b.term with | .br _ _ _ => true | _ => false)

def countSwitch (f : Func) : Nat :=
  f.blocks.foldl (fun n b => match b.term with | .switch _ _ _ _ => n + 1 | _ => n) 0

def totalInst (f : Func) : Nat :=
  f.blocks.foldl (fun n b => n + b.insts.size) 0

/-! ### straight-line constant folding -/

def mFold : Module := modOf [
  fnOf "main" [] (.scalar .i32)
    [blkOf 0 [.bin 1 .add .i32 (im 2) (im 3)] (.ret (some (rg 1)))] 2]

def mCmpBr : Module := modOf [
  fnOf "main" [] (.scalar .i32)
    [blkOf 0 [.cmp 1 .eq .i32 (im 3) (im 3)] (.br (rg 1) 1 2),
     blkOf 1 [] (.ret (some (im 10))),
     blkOf 2 [] (.ret (some (im 20)))] 2]

def mBrImm : Module := modOf [
  fnOf "main" [] (.scalar .i32)
    [blkOf 0 [] (.br (im 0) 1 2),
     blkOf 1 [] (.ret (some (im 1))),
     blkOf 2 [] (.ret (some (im 2)))] 3]

def mSwitch : Module := modOf [
  fnOf "main" [] (.scalar .i32)
    [blkOf 0 [] (.switch (im 2) .i32 [(1, 1), (2, 2), (3, 3)] 0),
     blkOf 1 [] (.ret (some (im 11))),
     blkOf 2 [] (.ret (some (im 22))),
     blkOf 3 [] (.ret (some (im 33)))] 4]

def mSwitchDflt : Module := modOf [
  fnOf "main" [] (.scalar .i32)
    [blkOf 0 [] (.switch (im 9) .i32 [(1, 1), (2, 2)] 3),
     blkOf 1 [] (.ret (some (im 11))),
     blkOf 2 [] (.ret (some (im 22))),
     blkOf 3 [] (.ret (some (im 33)))] 4]

def fSwitch : Func :=
  fnOf "sw" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [] (.switch (rg 0) .i32 [(1, 1), (2, 2)] 3),
     blkOf 1 [] (.ret (some (im 10))),
     blkOf 2 [] (.ret (some (im 20))),
     blkOf 3 [] (.ret (some (im 30)))] 1

def mSwitchVar : Module := modOf [fSwitch, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 1 "sw" [Arg.scalar .i32 (im 2)]] (.ret (some (rg 1)))] 2]

/-! ### slot promotion -/

/-- `sum x`: accumulator and countdown held in two scalar slots. -/
def fSum : Func :=
  fnOf "sum" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.store .i32 (slotv 1) (rg 0), .copy 1 .i32 (im 0),
              .store .i32 (slotv 0) (rg 1)] (.jmp 1),
     blkOf 1 [.load 2 .i32 (slotv 1), .cmp 3 .ne .i32 (rg 2) (im 0)] (.br (rg 3) 2 3),
     blkOf 2 [.load 4 .i32 (slotv 0), .bin 5 .add .i32 (rg 4) (rg 2),
              .bin 6 .sub .i32 (rg 2) (im 1),
              .store .i32 (slotv 0) (rg 5), .store .i32 (slotv 1) (rg 6)] (.jmp 1),
     blkOf 3 [.load 7 .i32 (slotv 0)] (.ret (some (rg 7)))] 8 [⟨4, 4⟩, ⟨4, 4⟩] true

def mSum : Module := modOf [fSum, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 0 "sum" [Arg.scalar .i32 (im 5)]] (.ret (some (rg 0)))] 1]

/-- `trip`: counts a slot up to 3 and returns the final value. -/
def fTrip : Func :=
  fnOf "trip" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.store .i32 (slotv 0) (rg 0)] (.jmp 1),
     blkOf 1 [.load 1 .i32 (slotv 0), .cmp 2 .slt .i32 (rg 1) (im 3)] (.br (rg 2) 2 3),
     blkOf 2 [.load 3 .i32 (slotv 0), .bin 4 .add .i32 (rg 3) (im 1),
              .store .i32 (slotv 0) (rg 4)] (.jmp 1),
     blkOf 3 [.load 5 .i32 (slotv 0)] (.ret (some (rg 5)))] 6 [⟨4, 4⟩] true

def mTrip : Module := modOf [fTrip, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 0 "trip" [Arg.scalar .i32 (im 0)]] (.ret (some (rg 0)))] 1]

/-- slot stored and loaded inside the entry block only -/
def fEntry : Func :=
  fnOf "f" [] (.scalar .i32)
    [blkOf 0 [.store .i32 (slotv 0) (im 42), .load 1 .i32 (slotv 0)]
      (.ret (some (rg 1)))] 2 [⟨4, 4⟩] true

def mEntry : Module := modOf [fEntry, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 0 "f" []] (.ret (some (rg 0)))] 1]

/-- param round-trips through a slot -/
def fParam : Func :=
  fnOf "f" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.store .i32 (slotv 0) (rg 0), .load 1 .i32 (slotv 0),
              .bin 2 .add .i32 (rg 1) (im 1)] (.ret (some (rg 2)))] 3 [⟨4, 4⟩] true

def mParam : Module := modOf [fParam, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 0 "f" [Arg.scalar .i32 (im 4)]] (.ret (some (rg 0)))] 1]

/-- slot stored then loaded: the last store must win -/
def fOverlap : Func :=
  fnOf "f" [] (.scalar .i32)
    [blkOf 0 [.store .i32 (slotv 0) (im 1), .store .i32 (slotv 0) (im 2),
              .load 1 .i32 (slotv 0)] (.ret (some (rg 1)))] 2 [⟨4, 4⟩] true

def mOverlap : Module := modOf [fOverlap, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 0 "f" []] (.ret (some (rg 0)))] 1]

/-! ### copy propagation and DCE -/

def mCopyChain : Module := modOf [
  fnOf "f" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.copy 1 .i32 (rg 0), .copy 2 .i32 (rg 1),
              .bin 3 .add .i32 (rg 2) (im 1)] (.ret (some (rg 3)))] 4 [],
  fnOf "main" [] (.scalar .i32)
    [blkOf 0 [callOf 0 "f" [Arg.scalar .i32 (im 5)]] (.ret (some (rg 0)))] 1]

def mCopy : Module := modOf [
  fnOf "main" [] (.scalar .i32)
    [blkOf 0 [.copy 1 .i32 (im 7), .bin 2 .add .i32 (rg 1) (rg 1)] (.ret (some (rg 2)))] 3]

def mDead : Module := modOf [
  fnOf "main" [] (.scalar .i32)
    [blkOf 0 [.bin 1 .add .i32 (im 1) (im 2), .copy 2 .i32 (im 3),
              .cmp 3 .eq .i32 (im 1) (im 1)] (.ret (some (im 9)))] 4]

def fInc : Func :=
  fnOf "inc" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.bin 1 .add .i32 (rg 0) (im 1)] (.ret (some (rg 1)))] 2 [] true

def mCall : Module := modOf [fInc, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 1 "inc" [Arg.scalar .i32 (im 40)],
            callOf 2 "inc" [Arg.scalar .i32 (rg 1)]] (.ret (some (rg 2)))] 3]

/-- the slot address is taken (stored into a global): the slot must not be promoted -/
def fEscape : Func :=
  fnOf "esc" [] (.scalar .i32)
    [blkOf 0 [.store .i32 (slotv 0) (im 7),
              .store .i32 (glob "g") (slotv 0),
              .load 1 .i32 (slotv 0)] (.ret (some (rg 1)))] 2 [⟨4, 4⟩] true

def mEscape : Module := modOf [fEscape, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 0 "esc" []] (.ret (some (rg 0)))] 1] [gZero4]

/-- slot stored through only one arm: the load after the join must stay -/
def fPartial : Func :=
  fnOf "part" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.cmp 1 .eq .i32 (rg 0) (im 0)] (.br (rg 1) 2 3),
     blkOf 2 [.store .i32 (slotv 0) (im 5)] (.jmp 3),
     blkOf 3 [.load 4 .i32 (slotv 0)] (.ret (some (rg 4)))] 5 [⟨4, 4⟩] true

def mPartial : Module := modOf [fPartial, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 0 "part" [Arg.scalar .i32 (im 0)]] (.ret (some (rg 0)))] 1]

/-- same constant produced on both arms: the join folds -/
def fMeet : Func :=
  fnOf "meet" [Param.scalar 0 .i32] (.scalar .i32)
    [blkOf 0 [.cmp 1 .eq .i32 (rg 0) (im 0)] (.br (rg 1) 2 3),
     blkOf 2 [.copy 4 .i32 (im 7)] (.jmp 4),
     blkOf 3 [.copy 4 .i32 (im 7)] (.jmp 4),
     blkOf 4 [] (.ret (some (rg 4)))] 5
def mMeet : Module := modOf [fMeet, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 0 "meet" [Arg.scalar .i32 (im 2)]] (.ret (some (rg 0)))] 1]
def fTwoRound : Func := fnOf "twoRound" [] (.scalar .i32)
  [blkOf 0 [.copy 1 .i32 (im 5)] (.jmp 1),
   blkOf 1 [.copy 2 .i32 (rg 1)] (.ret (some (rg 2)))] 3
def mTwoRound : Module := modOf [fTwoRound, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 0 "twoRound" []] (.ret (some (rg 0)))] 1]
def fUlt : Func := fnOf "ult" [] (.scalar .i32)
  [blkOf 0 [.cmp 1 .ult .i32 (im (-1)) (im 1)] (.ret (some (rg 1)))] 2
def mUlt : Module := modOf [fUlt, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 0 "ult" []] (.ret (some (rg 0)))] 1]
def fDivUB : Func := fnOf "divUB" [] (.scalar .i32)
  [blkOf 0 [.bin 1 .sdiv .i32 (im 5) (im 0)] (.ret (some (rg 1)))] 2
def mDivUB : Module := modOf [fDivUB, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 0 "divUB" []] (.ret (some (rg 0)))] 1]
def fShlUB : Func := fnOf "shlUB" [] (.scalar .i32)
  [blkOf 0 [.bin 1 .shl .i32 (im 1) (im 32)] (.ret (some (rg 1)))] 2
def mShlUB : Module := modOf [fShlUB, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 0 "shlUB" []] (.ret (some (rg 0)))] 1]
def fAtomic : Func := fnOf "atom" [] (.scalar .i32)
  [blkOf 0 [.atomicStore .i32 (slotv 0) (im 1),
            .atomicLoad 1 .i32 (slotv 0),
            .fence true] (.ret (some (rg 1)))] 2 [⟨4, 4⟩]
def mAtomic : Module := modOf [fAtomic, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 0 "atom" []] (.ret (some (rg 0)))] 1]
def fDbg : Func := fnOf "dbg" [] (.scalar .i32)
  [blkOf 0 [.dbgLoc { file := "t.c", line := 3, col := 1 },
            .copy 1 .i32 (im 9)] (.ret (some (rg 1)))] 2
def mDbg : Module := modOf [fDbg, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 0 "dbg" []] (.ret (some (rg 0)))] 1]
def isCall : Inst → Bool
  | .call _ _ _ _ _ => true | _ => false

/-! ### volatile accesses (task PH2-FIX-VOLATILE) -/

def isAtomicLoad : Inst → Bool
  | .atomicLoad _ _ _ => true | _ => false
def isAtomicStore : Inst → Bool
  | .atomicStore _ _ _ => true | _ => false

/-- A volatile object: the lowering emits `atomicLoad`/`atomicStore` on the stack slot.
    The scalar pass must keep the slot in memory (no promotion to vregs) and keep every
    access — two reads of the same volatile object are two loads, not one. -/
def fVolatileSlot : Func := fnOf "v" [] (.scalar .i32)
  [blkOf 0 [.atomicStore .i32 (slotv 0) (im 1),
            .atomicLoad 1 .i32 (slotv 0),
            .atomicLoad 2 .i32 (slotv 0),
            .bin 3 .add .i32 (rg 1) (rg 2)] (.ret (some (rg 3)))] 4 [⟨4, 4⟩]

/-- Two identical volatile loads of a global in one block: GVN must not CSE them
    (the plain-load contrast below shows the pass does merge when it may). -/
def fVolatileCse : Func := fnOf "cse" [] (.scalar .i32)
  [blkOf 0 [.atomicLoad 1 .i32 (glob "g"),
            .atomicLoad 2 .i32 (glob "g"),
            .bin 3 .add .i32 (rg 1) (rg 2)] (.ret (some (rg 3)))] 4
def fPlainCse : Func := fnOf "plain" [] (.scalar .i32)
  [blkOf 0 [.load 1 .i32 (glob "g"),
            .load 2 .i32 (glob "g"),
            .bin 3 .add .i32 (rg 1) (rg 2)] (.ret (some (rg 3)))] 4

/-- A volatile load inside a loop body: LICM must not hoist it into the preheader. -/
def fVolatileLoop : Func := fnOf "loop" [Param.scalar 0 .i32] (.scalar .i32)
  [blkOf 0 [.store .i32 (slotv 0) (rg 0)] (.jmp 1),
   blkOf 1 [.atomicLoad 2 .i32 (glob "g"),
            .load 5 .i32 (slotv 0),
            .cmp 4 .sgt .i32 (rg 2) (im 0)] (.br (rg 4) 2 5),
   blkOf 2 [.load 6 .i32 (slotv 0),
            .bin 7 .sub .i32 (rg 6) (im 1),
            .store .i32 (slotv 0) (rg 7)] (.jmp 1),
   blkOf 5 [.load 8 .i32 (slotv 0)] (.ret (some (rg 8)))] 9 [⟨4, 4⟩]

def mVolatileSlot : Module := modOf [fVolatileSlot, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 0 "v" []] (.ret (some (rg 0)))] 1]
def mVolatileCse : Module := modOf [fVolatileCse, fPlainCse, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 0 "cse" [], callOf 1 "plain" []] (.ret (some (rg 1)))] 2] [gZero4]
def mVolatileLoop : Module := modOf [fVolatileLoop, fnOf "main" [] (.scalar .i32)
  [blkOf 0 [callOf 0 "loop" [Arg.scalar .i32 (im 3)]] (.ret (some (rg 0)))] 1] [gZero4]

def cases : List Case := [
  -- constant folding and copy propagation
  okCase "p2-optssa: fold add of copies" mCopy,
  fnCase "p2-optssa: constant add folds away" mCopy "main"
    (fun f => totalInst f < 2) "constant bin folded",
  okCase "p2-optssa: copy chain" mCopyChain,
  fnCase "p2-optssa: copy chain eliminated" mCopyChain "f"
    (fun f => countInst f isCopy == 0) "copies propagated",
  -- dead code elimination
  okCase "p2-optssa: dead insts" mDead,
  fnCase "p2-optssa: dead insts removed" mDead "main"
    (fun f => totalInst f == 0) "unused results removed",
  -- constant branches and switches
  okCase "p2-optssa: constant cmp branch" mCmpBr,
  fnCase "p2-optssa: constant branch folds" mCmpBr "main"
    (fun f => !hasBr f) "branch folded to jump",
  okCase "p2-optssa: immediate branch" mBrImm,
  fnCase "p2-optssa: immediate branch folds" mBrImm "main"
    (fun f => !hasBr f) "branch folded to jump",
  okCase "p2-optssa: constant switch" mSwitch,
  fnCase "p2-optssa: constant switch folds" mSwitch "main"
    (fun f => countSwitch f == 0) "switch folded to jump",
  okCase "p2-optssa: constant switch default" mSwitchDflt,
  fnCase "p2-optssa: default switch folds" mSwitchDflt "main"
    (fun f => countSwitch f == 0) "switch folded to jump",
  okCase "p2-optssa: variable switch" mSwitchVar,
  fnCase "p2-optssa: variable switch kept" mSwitchVar "sw"
    (fun f => countSwitch f == 1) "variable switch preserved",
  -- slot promotion
  okCase "p2-optssa: sum loop" mSum,
  fnCase "p2-optssa: sum slots promoted" mSum "sum"
    (fun f => countInst f isLoad == 0 && countInst f isStore == 0)
    "slots promoted to vregs",
  okCase "p2-optssa: trip loop" mTrip,
  fnCase "p2-optssa: trip slots promoted" mTrip "trip"
    (fun f => countInst f isLoad == 0 && countInst f isStore == 0)
    "slots promoted to vregs",
  okCase "p2-optssa: entry-block slot" mEntry,
  fnCase "p2-optssa: entry slot promoted" mEntry "f"
    (fun f => countInst f isLoad == 0 && countInst f isStore == 0)
    "entry-block slot promoted",
  okCase "p2-optssa: param round-trip" mParam,
  fnCase "p2-optssa: param slot promoted" mParam "f"
    (fun f => countInst f isLoad == 0 && countInst f isStore == 0)
    "param slot promoted",
  okCase "p2-optssa: overlapping stores" mOverlap,
  fnCase "p2-optssa: last store wins" mOverlap "f"
    (fun f => totalInst f <= 1) "overlapping stores collapsed",
  okCase "p2-optssa: escaping slot" mEscape,
  fnCase "p2-optssa: escaping slot kept" mEscape "esc"
    (fun f => countInst f isLoad > 0 && countInst f isStore > 0)
    "escaping slot not promoted",
  okCase "p2-optssa: partially stored slot" mPartial,
  fnCase "p2-optssa: partial slot load kept" mPartial "part"
    (fun f => countInst f isLoad > 0) "join load preserved",
  okCase "p2-optssa: meet of constants" mMeet,
  fnCase "p2-optssa: meet folds" mMeet "meet"
    (fun f => totalInst f == 1) "join of equal constants folds",
  okCase "p2-optssa: two-round propagation" mTwoRound,
  fnCase "p2-optssa: later block propagates" mTwoRound "twoRound"
    (fun f => totalInst f == 0) "copy from later block propagates",
  okCase "p2-optssa: unsigned compare" mUlt,
  fnCase "p2-optssa: unsigned compare folds" mUlt "ult"
    (fun f => totalInst f == 0) "unsigned compare folded",
  -- UB must not be introduced by folding
  sameCase "div by zero unchanged" mDivUB,
  sameCase "shl out of range unchanged" mShlUB,
  -- atomics and debug info are preserved
  okCase "atomics module" mAtomic,
  fnCase "atomics preserved" mAtomic "atom"
    (fun f => countInst f isAtomic == 2 && countInst f isFence == 1) "atomic ops kept",
  okCase "debug loc module" mDbg,
  fnCase "debug loc preserved" mDbg "dbg"
    (fun f => countInst f isDbg == 1) "debug marker kept",
  -- calls are never touched
  okCase "call module" mCall,
  fnCase "calls preserved" mCall "main"
    (fun f => countInst f isCall == 2) "calls kept",
  -- volatile accesses survive every pass (task PH2-FIX-VOLATILE)
  fnCase "p2-optssa: volatile slot not promoted" mVolatileSlot "v"
    (fun f => countInst f isAtomicLoad == 2 && countInst f isAtomicStore == 1
      && countInst f isLoad == 0 && countInst f isStore == 0)
    "volatile slot stays in memory, both loads kept",
  sameCase "p2-optssa: volatile slot unchanged" mVolatileSlot,
  sameCase "p2-optssa: volatile CSE module unchanged" mVolatileCse,
  optCase "p2-optssa: GVN keeps both volatile loads" mVolatileCse gvnOptimize "cse"
    (fun f => countInst f isAtomicLoad == 2) "volatile loads not CSEd",
  optCase "p2-optssa: GVN merges plain loads" mVolatileCse gvnOptimize "plain"
    (fun f => countInst f isLoad == 1) "plain loads CSEd",
  okCase "p2-optssa: volatile loop module" mVolatileLoop,
  optCase "p2-optssa: LICM keeps volatile load in loop" mVolatileLoop loopOptimize "loop"
    (fun f => match f.blocks.find? (fun b => b.label == 1) with
      | some b => b.insts.any isAtomicLoad
      | none => false)
    "volatile load not hoisted"
]

def group : Group := { name := "p2-optssa", cases := cases }

end Tests.Unit.P2.OPTSSA
