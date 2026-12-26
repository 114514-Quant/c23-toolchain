/-
  C23.Opt.Loop — natural-loop detection, loop-invariant code motion (pure instructions, hoisted
  to a new preheader) and simple strength reduction (phase 2, ELEC-500; docs/PHASE2.md
  §Optimisation).

  Natural loops: a back edge `l → h` is an edge whose target `h` dominates its source `l`; the
  loop body is `h` plus every block that reaches `l` without passing through `h`.  Loops with the
  same header are merged; the smallest body (innermost loop) is transformed first.

  LICM is conservative, and the IR is *not* SSA:

  * Only pure instructions (`bin`/`un`/`cmp`/`conv`/`copy`) are hoisted — loads, stores, calls,
    atomics, asm and `va_*` never move.
  * Divisions/remainder/shifts are hoisted only when the possibly-trapping operand is a constant
    that cannot trap (non-zero divisor, divisor ≠ -1 for signed division, shift count < width).
  * Every register operand must be defined outside the loop (loop-invariant), and the result vreg
    must have exactly one definition in the whole function: then the hoisted definition in the
    preheader dominates the header (and hence the whole body), every use the original definition
    served is still dominated by a definition of the same value, and no other definition of the
    vreg can be bypassed.
  * Strength reduction rewrites `x * c` (integer `c > 2` decomposable into two powers of two, or
    `2^k - 1`) into shifts and add/sub inside loop bodies.

  The preheader is a fresh block that all out-of-loop predecessors of the header jump to; the
  entry block keeps its label and position, and no existing block label is reused, so
  branch-target existence and label uniqueness are preserved by construction.  The pipeline
  (Opt/Pipeline.lean) additionally translation-validates the result with `IR.verifyFunc`.

  OWNER: task PH2-OPT-LOOP-GVN. SEED STATUS: implemented.
-/
import C23.Core.IR
import C23.Opt.CFG
import C23.Opt.GVN

namespace C23.Opt
open C23.IR

set_option maxHeartbeats 4000000

/-! ### Natural loops -/

/-- Set union on unordered index lists. -/
def unionIdxs (xs ys : List Nat) : List Nat := xs ++ ys.filter (fun y => !xs.contains y)

/-- A natural loop: header index and body indices (into the reachable block list),
    header included. -/
structure NatLoop where
  headerIdx : Nat
  bodyIdxs : List Nat

/-- Back edges as index pairs (latch, header): an edge whose target dominates its source. -/
def backEdges (blocks : Array Block) (l2i : Array (Option Nat)) (dom : Array Nat) :
    List (Nat × Nat) :=
  (List.range blocks.size).flatMap (fun i =>
    (termTargets blocks[i]!.term).flatMap (fun t =>
      match l2i.getD t none with
      | some h => if Nat.land dom[i]! (1 <<< h) != 0 then [(i, h)] else []
      | none => []))

/-- Body of the natural loop of back edge `j → h` (indices): the header plus every block that
    reaches the latch without passing through the header. -/
def loopBodyIdx (preds : Array (Array Nat)) (h j : Nat) : List Nat :=
  let rec go : Nat → List Nat → List Nat → List Nat
    | 0, _, acc => acc
    | _ + 1, [], acc => acc
    | fuel + 1, x :: st, acc =>
      if acc.contains x then go fuel st acc
      else go fuel (preds[x]!.toList ++ st) (x :: acc)
  go (preds.size * preds.size + 2) [j] [h]

/-- All natural loops of the function (one entry per header; bodies of same-header loops
    merged). -/
def natLoops (blocks : Array Block) (l2i : Array (Option Nat)) (dom : Array Nat) :
    List NatLoop :=
    backEdges blocks l2i dom |>.foldl (fun acc e =>
      let body := loopBodyIdx (predsIdxOf blocks l2i) e.2 e.1
      match acc.find? (fun l => l.headerIdx == e.2) with
      | some _ => acc.map (fun l' =>
          if l'.headerIdx == e.2 then { l' with bodyIdxs := unionIdxs l'.bodyIdxs body } else l')
      | none => acc ++ [{ headerIdx := e.2, bodyIdxs := body }]) []

/-! ### Loop-invariant code motion -/

/-- vregs defined inside the loop body. -/
def bodyDefs (rb : List Block) (body : List Nat) : List VReg :=
  body.flatMap (fun i => rb[i]!.insts.toList.flatMap (fun inst =>
    (C23.IR.instDefs inst).map (·.1)))

/-- A division/shift is hoisted only when the possibly-trapping operand is a constant that
    cannot trap (zero divisor, `INT_MIN / -1`, shift count ≥ width); a non-constant operand
    keeps the instruction inside the loop. -/
def trapSafe (ty : Ty) (op : BinOp) (b : Val) : Bool :=
  match op, b with
  | .sdiv, .imm v => v != 0 && v != -1
  | .srem, .imm v => v != 0 && v != 0 - 1
  | .udiv, .imm v => v != 0
  | .urem, .imm v => v != 0
  | .shl, .imm v => 0 ≤ v && v < (ty.bits : Int)
  | .lshr, .imm v => 0 ≤ v && v < (ty.bits : Int)
  | .ashr, .imm v => 0 ≤ v && v < (ty.bits : Int)
  | .sdiv, _ | .srem, _ | .udiv, _ | .urem, _
  | .shl, _ | .lshr, _ | .ashr, _ => false
  | _, _ => true

/-- The vregs whose register the backend clobbers when an atomic store executes:
    `atomicStore` lowers to `xchg mem, reg` (the old memory value ends up in the
    value's register) and `atomicRMW` to `xchg`/`lock xadd` (the result ends up
    there).  A definition feeding such an operand must stay inside the loop, so the
    clobbered register is re-defined before every store (see `C23.CG.Atomic`). -/
def atomicStoredVals (bs : List Block) : List VReg :=
  bs.flatMap (fun b =>
    b.insts.toList.flatMap (fun inst =>
      match inst with
      | .atomicStore _ _ (.reg r) => [r]
      | .atomicRMW _ _ _ _ (.reg r) => [r]
      | _ => []))

/-- Whether the pure instruction can be hoisted out of a loop with body definitions
    `defsInLoop`, global read set `used`, single-definition predicate `single`, and
    atomic-store value operands `clob` (its destination must not be one).
    A floating-point arithmetic/comparison/conversion instruction is never hoisted
    (`instFloaty`): executing it may raise an IEC 60559 exception flag or its result may
    depend on the current rounding direction, and the loop may be entered zero times or
    call `fesetround` — the optimiser treats FENV_ACCESS as always ON (Annex F plan A). -/
def hoistable (defsInLoop : List VReg) (used : List VReg) (single : VReg → Bool)
    (clob : List VReg) : Inst → Bool
  | i =>
    if instFloaty i then false
    else
      let inv := (instUses i).all (fun r => !defsInLoop.contains r)
      let dstOk := match C23.IR.instDef i with
        | some (d, _) => single d && used.contains d && !clob.contains d
        | none => false
      match i with
      | .bin _ op ty _ b => inv && dstOk && trapSafe ty op b
      | .un _ _ _ _ | .cmp _ _ _ _ _ | .conv _ _ _ _ _ | .copy _ _ _ => inv && dstOk
      | _ => false

/-- Retarget every branch of the terminator that jumps to `h` so it jumps to `L` instead. -/
def retargetTerm (h L : Label) (t : Term) : Term :=
  match t with
  | .jmp l => .jmp (if l == h then L else l)
  | .br c x y => .br c (if x == h then L else x) (if y == h then L else y)
  | .switch v ty cs d =>
      .switch v ty (cs.map (fun p => (p.1, if p.2 == h then L else p.2)))
        (if d == h then L else d)
  | other => other


/-- The (index, instruction) pairs of one block's instructions that can be hoisted.  Hoisting
    removes by *position*: two body blocks can hold structurally identical instructions (e.g.
    the same `copy` of a multi-definition vreg), and removing by structural equality would
    delete the twin that stays behind. -/
def hoistPick (defs : List VReg) (used : List VReg) (single : VReg → Bool)
    (clob : List VReg) : List Inst → Nat → List (Nat × Inst)
  | [], _ => []
  | i :: is, k =>
    let rest := hoistPick defs used single clob is (k + 1)
    if hoistable defs used single clob i then (k, i) :: rest else rest

/-- Keep the instructions whose index is not in `rm` (indices counted from 0). -/
def keepNotIdx (rm : List Nat) : List Inst → Nat → List Inst
  | [], _ => []
  | i :: is, k =>
    if rm.contains k then keepNotIdx rm is (k + 1)
    else i :: keepNotIdx rm is (k + 1)


/-- One hoist from loop `l` into the loop's preheader, if it can have one (the header is
    not the entry and has an out-of-loop predecessor).  The preheader is, in order of
    preference: the one created by an earlier hoist of the same fixpoint (`pre`), or an
    existing block that already is the loop's only out-of-loop predecessor and ends in an
    unconditional jump to the header; otherwise a fresh block is created and every
    out-of-loop branch to the header is retargeted to it.  Reusing one preheader per loop
    keeps the function small instead of growing a block per hoisted instruction.  The
    body's instructions are read from the *current* function -- labels are stable, so a
    repeated hoist sees what earlier hoists left behind and can move instructions that only
    became invariant through them.  `ds` are vregs defined in preheaders created earlier in
    the same round; their blocks are not in the recorded body, but they do sit inside the
    loop, so they count as loop definitions.  Returns the new function, the vregs defined
    by the moved instructions, and the preheader used (for the next hoist to reuse). -/
def hoistOnce (f : Func) (rb : List Block) (l : NatLoop) (pre : Option Label)
    (used : List VReg) (single : VReg → Bool) (ds : List VReg) :
    Option (Func × List VReg × Label) :=
  let bs := f.blocks.toList
  let clob := atomicStoredVals bs
  let h := rb[l.headerIdx]!
  let bodyLbls := l.bodyIdxs.map (fun i => rb[i]!.label)
  let outs := (predsOf bs h.label).filter (fun p => !bodyLbls.contains p)
  let preB : Option Block := match pre with
    | some L => bs.find? (fun b => b.label == L)
    | none => none
  if preB.isNone && (outs.isEmpty || h.label == bs[0]!.label) then none
  else
    let curBody := bodyLbls.filterMap (fun l2 => bs.find? (fun b => b.label == l2))
    let defs := ds ++ curBody.flatMap (fun b =>
      b.insts.toList.flatMap (fun inst => (C23.IR.instDefs inst).map (·.1)))
    let perBlock : List (Label × List (Nat × Inst)) :=
      curBody.map (fun b => (b.label, hoistPick defs used single clob b.insts.toList 0))
    let hoisted := perBlock.flatMap (fun p => p.2.map (·.2))
    if hoisted.isEmpty then none
    else
      let newDefs := hoisted.flatMap (fun inst => (C23.IR.instDefs inst).map (·.1))
      let strip (b : Block) : Block :=
        match perBlock.find? (fun p => p.1 == b.label) with
        | some (_, rm) =>
            { b with insts := (keepNotIdx (rm.map (·.1)) b.insts.toList 0).toArray }
        | none => b
      match preB with
      | some P =>
        let pl := P.label
        let upd : Block → Block := fun b =>
          if b.label == pl then { b with insts := b.insts ++ hoisted.toArray }
          else if bodyLbls.contains b.label then strip b
          else b
        some ({ f with blocks := (bs.map upd).toArray }, newDefs, pl)
      | none =>
        let lbl := (bs.foldl (fun m b => max m b.label) 0) + 1
        let preBlk : Block := { label := lbl, insts := hoisted.toArray, term := .jmp h.label }
        let bs' := bs.map (fun b =>
          if bodyLbls.contains b.label then strip b
          else { b with term := retargetTerm h.label lbl b.term })
        some ({ f with blocks := (bs' ++ [preBlk]).toArray }, newDefs, lbl)

/-- Hoist out of loop `l` until nothing more can move (each successful hoist removes at
    least one instruction from the body, so `fuel` bounds the work).  Returns the function,
    the number of hoists performed and the vregs defined by the created preheaders. -/
def hoistFix (ds : List VReg) (rb : List Block) (l : NatLoop)
    (used : List VReg) (single : VReg → Bool) (pre : Option Label) :
    Nat → Func → Func × Nat × List VReg
  | 0, f => (f, 0, [])
  | k + 1, f =>
    match hoistOnce f rb l pre used single ds with
    | none => (f, 0, [])
    | some (g, ds', L) =>
      let (g', c, ds'') := hoistFix ds rb l used single (some L) k g
      (g', c + 1, ds'' ++ ds')

/-! ### Simple strength reduction on loop bodies -/

/-- Shape of a decomposable constant multiply: `x * c` as shifts and add/sub. -/
inductive SRForm where
  | shift (k : Nat)
  | addShift (i j : Nat)
  | subShift (k : Nat)

/-- Decompose `c > 2` into `2^k`, `2^i + 2^j` (`i > j ≥ 0`) or `2^k - 1`. -/
def srForm (c : Int) : Option SRForm :=
  if c ≤ 2 then none
  else
    let n := c.toNat
    let i := Nat.log2 n
    let r := n - 2 ^ i
    if r == 0 then some (.shift i)
    else if r == 1 then some (.addShift i 0)
    else if r == 2 ^ Nat.log2 r then some (.addShift i (Nat.log2 r))
    else if n + 1 == 2 ^ Nat.log2 (n + 1) then some (.subShift (Nat.log2 (n + 1)))
    else none

/-- Strength-reduce one instruction with fresh vregs from `fr`; `none` = keep as is. -/
def srInst (fr : Nat) : Inst → Option (List Inst × Nat)
  | .bin dst .mul ty a b =>
      if !ty.isInt then none
      else
        let x : Val := match a with | .imm _ => b | _ => a
        let c : Int := match a with
          | .imm v => v
          | _ => match b with | .imm v => v | _ => 0
        match srForm c with
        | some (.shift k) => some ([.bin dst .shl ty x (.imm k)], fr)
        | some (.addShift i 0) =>
            some ([.bin fr .shl ty x (.imm i),
                   .bin dst .add ty x (.reg fr)], fr + 1)
        | some (.addShift i j) =>
            some ([.bin fr .shl ty x (.imm i),
                   .bin (fr + 1) .shl ty x (.imm j),
                   .bin dst .add ty (.reg fr) (.reg (fr + 1))], fr + 2)
        | some (.subShift k) =>
            some ([.bin fr .shl ty x (.imm k),
                   .bin dst .sub ty (.reg fr) x], fr + 1)
        | none => none
  | _ => none

/-- Strength-reduce one block's instructions (fresh vregs from `fr`). -/
def srBlock (fr : Nat) (is : List Inst) : List Inst × Nat :=
  is.foldl (fun acc i =>
    match srInst acc.2 i with
    | some (new, fr') => (acc.1 ++ new, fr')
    | none => (acc.1 ++ [i], acc.2)) ([], fr)

/-- Strength-reduce one loop's body, reading the body's instructions from the *current*
    function (earlier transformations may have changed them).  Returns the rewritten
    function and the fresh-vreg high-water mark, or none when nothing reduced. -/
def srLoop (f : Func) (rb : List Block) (l : NatLoop) (fr0 : Nat) : Option (Func × Nat) :=
  let bs := f.blocks.toList
  let bodyLbls := l.bodyIdxs.map (fun i => rb[i]!.label)
  let curBody := bodyLbls.filterMap (fun l2 => bs.find? (fun b => b.label == l2))
  let (blocks, fr) :=
    curBody.foldl (fun acc b =>
      let (is, fr') := srBlock acc.2 b.insts.toList
      (acc.1 ++ [(b.label, is)], fr')) ([], fr0)
  if fr > fr0 then
    let bs' := bs.map (fun b =>
      match blocks.find? (fun q => q.1 == b.label) with
      | some (_, is) => { b with insts := is.toArray }
      | none => b)
    some ({ f with blocks := bs'.toArray, numVRegs := fr }, fr)
  else none

def insertBySize (l : NatLoop) : List NatLoop → List NatLoop
  | [] => [l]
  | x :: xs => if l.bodyIdxs.length ≤ x.bodyIdxs.length then l :: x :: xs
               else x :: insertBySize l xs

def loopsBySize : List NatLoop → List NatLoop
  | [] => []
  | l :: ls => insertBySize l (loopsBySize ls)

/-- DFS over the reachable CFG (grey/black colouring, explicit visit/exit stack): `true` when a
    back edge to a grey node exists, i.e. the CFG has a cycle.  A cycle is a necessary condition
    for a natural loop, so an acyclic function cannot be transformed by any round and the
    dominator analysis is skipped entirely. -/
def cycleDfs (bs : List Block) : Nat → List (Nat × Bool) → List Nat → List Nat → Bool
  | 0, _, _, _ => false
  | _, [], _, _ => false
  | fuel + 1, (i, ex) :: rest, grey, black =>
    if ex then cycleDfs bs fuel rest grey (i :: black)
    else if black.contains i then cycleDfs bs fuel rest grey black
    else if grey.contains i then true
    else
      let succs := (termTargets bs[i]!.term).filterMap (blockIdx bs ·)
      cycleDfs bs fuel ((succs.map (·, false)) ++ [(i, true)] ++ rest) (i :: grey) black

/-- The reachable CFG of `f` has a cycle (so it may contain natural loops). -/
def mayHaveLoop (f : Func) : Bool :=
  match f.blocks.toList with
  | [] => false
  | bs => cycleDfs bs (bs.length * bs.length + 2) [(0, false)] [] []

/-- One round: run the CFG analysis once, then transform every loop innermost-first -- hoist
    to the loop's own fixpoint, then strength-reduce.  Sharing the analysis across loops of a
    round keeps the pass linear in the number of loops instead of re-deriving it per
    transformation.  Functions whose reachable CFG is acyclic are skipped without the
    dominator analysis (a cycle is necessary for a natural loop). -/
def loopRound (f : Func) : Func × Nat × Nat :=
  match f.blocks.toList with
  | [] => (f, 0, f.numVRegs)
  | bs =>
    if !mayHaveLoop f then (f, 0, f.numVRegs)
    else
    let rb := reachBlocks bs
    let n := rb.length
    let blocks : Array Block := rb.toArray
    let l2i := blockIdxOf bs
    let preds := predsIdxOf blocks l2i
    let dom := domFix (n * n + 2) rb preds (reachIdxOf blocks l2i) (domInit n)
    let used := usedRegs bs
    let single : VReg → Bool := isSingleDef (defCounts f)
    let fuel := (rb.foldl (fun a b => a + b.insts.size) 0) + 2
    let ls := loopsBySize (natLoops blocks l2i dom)
        let res := ls.foldl (fun acc l =>
      let (g, c, fr, ds) := acc
      let (g1, c1, ds1) := hoistFix ds rb l used single none fuel g
      match srLoop g1 rb l fr with
      | some (g2, fr2) => (g2, c + c1 + 1, fr2, ds ++ ds1)
      | none => (g1, c1, fr, ds ++ ds1)) (f, 0, f.numVRegs, [])
    let (g, c, fr, _) := res
    (g, c, fr)

def loopIter : Nat → Func → Func
  | 0, f => f
  | n + 1, f =>
    let (g, c, _) := loopRound f
    if c == 0 then f else loopIter n g

/-- Loop optimisations of one function: LICM into fresh preheaders plus simple strength
    reduction, repeated while a round transforms anything (bounded: each round either
    transforms something or stops).  The result is kept only when it still satisfies
    branch-target existence, label uniqueness and the entry block. -/
def loopOptimize (f : Func) : Func :=
  let r := loopIter 8 f
  if C23.Spec.branchTargetsExist r && C23.Spec.labelsUnique r
      && ((r.blocks[0]?.map (·.label)) == f.blocks[0]?.map (·.label))
  then r else f

end C23.Opt
