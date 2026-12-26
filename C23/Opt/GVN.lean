/-
  C23.Opt.GVN — global value numbering / common-subexpression elimination over the dominator tree
  (pure instructions and loads not separated by stores, calls or atomics) (phase 2, ELEC-500;
  docs/PHASE2.md §Optimisation).

  The IR is *not* SSA (a vreg may be assigned more than once), so the pass is conservative:

  * Only pure instructions (`bin`/`un`/`cmp`/`conv`/`copy`) and `load` are candidates.  A redundant
    candidate is replaced by `copy dst ty (reg src)` — the destination keeps its type and its
    definition point, so `IR.Verify` def-before-use still holds.
  * The dominator tree is walked depth-first and the value table is threaded from dominators to
    dominated blocks, so a table entry always *dominates* the point where it is reused.
  * An expression is only reused (and only recorded) when every vreg involved — its result *and*
    all of its register operands — has exactly one definition in the whole function.  A
    single-definition vreg keeps its value from its unique definition to every point that
    definition dominates, which makes syntactically equal keys value-equal and makes the recorded
    source still valid at the reuse point.  Multi-definition vregs are never CSE'd.
  * Loads are value-numbered only within one basic block, and the block-local load entries are
    dropped at any instruction that may write memory or act as a barrier (store, memcpy, memzero,
    call, atomic, fence, asm, va_*).  Pure-expression entries survive those: a pure expression
    depends only on its (single-definition) operands, which memory effects cannot change.
  * Atomic stores / RMWs / compare-exchanges drop *every* table entry: their lowering exchanges
    the register holding the value operand with memory, so no vreg may gain a new use after them
    through CSE.  Atomic loads are never value-numbered at all.
  * Copies of values are likewise only reused within one basic block: repeating a one-instruction
    copy costs less than keeping its source vreg alive across the function.
  * Identical-operand integer ops are folded on the spot (`x ^ x = 0`, `x - x = 0`, `x & x = x`,
    `x | x = x`, operands looked through the block's copy entries), so no redundant ALU op and no
    same-register byte op reaches the backend.

  The pass never touches terminators, block labels or the block order, so branch-target existence,
  label uniqueness and the entry block are preserved by construction; the pipeline
  (Opt/Pipeline.lean) additionally translation-validates the result with `IR.verifyFunc`.

  OWNER: task PH2-OPT-LOOP-GVN. SEED STATUS: implemented.
-/
import C23.Core.IR
import C23.Opt.CFG
import C23.Spec.IRSem
import C23.IR.Verify

namespace C23.Opt
open C23.IR

set_option maxHeartbeats 4000000

/-! ### Single-definition vregs -/

/-- How many times each vreg is defined in the function (parameters count as one definition). -/
def defCounts (f : Func) : Array Nat :=
  let base : Array Nat := Array.mkArray f.numVRegs 0
  let withParams := f.params.foldl (fun a p =>
    match p with
    | .scalar r _ => if r < a.size then a.modify r (· + 1) else a
    | .agg _ _ => a) base
  f.blocks.foldl (fun a b => b.insts.foldl (fun a i =>
    (C23.IR.instDefs i).foldl (fun a d => if d.1 < a.size then a.modify d.1 (· + 1) else a)
    a) a) withParams

/-- A vreg defined exactly once in the whole function keeps its value from that definition to
    every point the definition dominates. -/
def isSingleDef (counts : Array Nat) (r : VReg) : Bool :=
  r < counts.size && counts[r]! == 1

/-! ### Dominator sets (shared with Opt.Loop) -/

/-- Reachable blocks in discovery order (entry first): one DFS collects the reachable labels,
    then the block list is filtered against it.  (Re-running the reachability closure once per
    block would make this O(n^4) on functions with many blocks.) -/
def reachBlocks (bs : List Block) : List Block :=
  match bs with
  | [] => []
  | b0 :: _ =>
    let succ : Label → List Label := fun l =>
      match blockOf bs l with | some b => termTargets b.term | none => []
    let rec go : Nat → List Label → List Label → List Label
      | _, [], acc => acc
      | 0, _, _ => bs.map (·.label)
      | fuel + 1, l :: st, acc =>
        if acc.contains l then go fuel st acc
        else go fuel (succ l ++ st) (l :: acc)
    let reach := go (bs.length * bs.length + 2) [b0.label] []
    bs.filter (fun b => reach.contains b.label)

/-- Index of the block labelled `l` in `bs`. -/
def blockIdx (bs : List Block) (l : Label) : Option Nat :=
  bs.findIdx? (fun b => b.label == l)

/-- Predecessor index lists of a block array (`preds[i]` = indices of the blocks whose
    terminator targets block `i`), via the label→index table. -/
def predsIdxOf (blocks : Array Block) (l2i : Array (Option Nat)) : Array (Array Nat) :=
  (List.range blocks.size).foldl (fun acc i =>
    (termTargets blocks[i]!.term).foldl (fun acc t =>
      match l2i.getD t none with
      | some j => acc.modify j (fun l => l.push i)
      | none => acc) acc) (Array.mkArray blocks.size (Array.mkArray 0 0))

/-- Reachability membership over block indices (DFS from the entry block, index 0). -/
def reachIdxOf (blocks : Array Block) (l2i : Array (Option Nat)) : Array Bool :=
  let rec go : Nat → List Nat → Array Bool → Array Bool
    | 0, _, reach => reach
    | _, [], reach => reach
    | fuel + 1, i :: st, reach =>
      if reach.getD i false then go fuel st reach
      else
        go fuel
          ((termTargets blocks[i]!.term).filterMap (l2i.getD · none) ++ st)
          (reach.setIfInBounds i true)
  go (blocks.size * blocks.size + 2) [0] (Array.mkArray blocks.size false)

/-- One dataflow step of the dominator-set computation (bit masks over block indices).
    Only reachable predecessors are considered, so unreachable predecessors cannot pollute
    the intersection.  Predecessor index lists and the reachability membership array are
    precomputed (`predsIdxOf` / `reachIdxOf`), so the fixpoint below does O(1) lookups per
    predecessor instead of rescanning the block list (which made it cubic on long chains). -/
def domStep (bs : List Block) (preds : Array (Array Nat)) (reach : Array Bool)
    (dom : Array Nat) : Array Nat :=
  let full := (2 ^ bs.length) - 1
  (List.range bs.length).toArray.map (fun i =>
    if i = 0 then dom[0]!
    else
      let m := (preds.getD i #[]).foldl (fun acc p =>
        if reach.getD p false then Nat.land acc (dom.getD p full) else acc) full
      Nat.lor m (1 <<< i))

/-- Iterate `domStep` until fixpoint (fuel bounds the iteration; the dataflow converges in at
    most the dominator-tree depth rounds, so `n * n + 2` is always enough). -/
def domFix : Nat → List Block → Array (Array Nat) → Array Bool → Array Nat → Array Nat
  | 0, _, _, _, dom => dom
  | n + 1, bs, preds, reach, dom =>
    let dom' := domStep bs preds reach dom
    if dom' == dom then dom else domFix n bs preds reach dom'

/-- Initial dominator sets: the entry dominates itself, everything else is optimistic. -/
def domInit (n : Nat) : Array Nat :=
  let full := (2 ^ n) - 1
  (List.range n).toArray.map (fun i => if i = 0 then 1 else full)

/-- Index of the immediate dominator of block `i` (`none` for the entry): the strict dominator
    whose own dominator set equals the set of strict dominators (strict dominators form a chain). -/
def idomOf (n : Nat) (dom : Array Nat) (i : Nat) : Option Nat :=
  if i = 0 then none
  else
    let strict := dom[i]! - (1 <<< i)
    (List.range n).find? (fun d =>
      Nat.land strict (1 <<< d) != 0 && dom[d]! == strict)

/-- Children of each block in the dominator tree (indexed like the reachable block list). -/
def domChildren (n : Nat) (dom : Array Nat) : Array (List Nat) :=
  let base : Array (List Nat) := Array.mkArray n []
  (List.range n).foldl (fun acc i =>
    match idomOf n dom i with
    | some j => if j < acc.size then acc.modify j (fun ch => ch ++ [i]) else acc
    | none => acc) base

/-! ### Value numbering -/

/-- Value-numbering key of a CSE candidate. -/
inductive ExprKey where
  | bin (op : BinOp) (ty : Ty) (a b : Val)
  | un (op : UnOp) (ty : Ty) (a : Val)
  | cmp (op : CmpOp) (ty : Ty) (a b : Val)
  | cpy (ty : Ty) (a : Val)
  | cnv (op : ConvOp) (ft tt : Ty) (a : Val)
  | ld (ty : Ty) (a : Val)
  deriving Repr, BEq, DecidableEq, Hashable

def ExprKey.isLoad : ExprKey → Bool
  | .ld _ _ => true
  | _ => false

/-- Copy entries are only valid inside the block that recorded them: threading a copy's source
    vreg into dominated blocks would keep that vreg — and with it the materialised constant —
    live across the whole function for no real win (a copy is one `mov`, cheaper to repeat than
    to keep a register alive for). -/
def ExprKey.isCpy : ExprKey → Bool
  | .cpy _ _ => true
  | _ => false

/-- The copy source recorded in the table for `v`, i.e. the source of the copy whose destination
    is `v` (table entries map a `.cpy` key — the source — to the copy's destination vreg). -/
def copySrcOf (table : List (ExprKey × VReg)) (v : VReg) : Option VReg :=
  match table.find? (fun e => e.2 == v && e.1.isCpy) with
  | some (.cpy _ (.reg s), _) => some s
  | _ => none

/-- Rewrite an operand through the table's copy entries (same-block copy propagation), so that
    `and %16, 1` and `and %15, 1` are recognised as the same value when `%16 = copy %15`. -/
def canonVal (table : List (ExprKey × VReg)) : Val → Val
  | .reg v => match copySrcOf table v with | some s => .reg s | none => .reg v
  | v => v

/-- Canonicalise a whole key's operands through the table's copy entries. -/
def canonKey (table : List (ExprKey × VReg)) : ExprKey → ExprKey
  | .bin op ty a b => .bin op ty (canonVal table a) (canonVal table b)
  | .un op ty a => .un op ty (canonVal table a)
  | .cmp op ty a b => .cmp op ty (canonVal table a) (canonVal table b)
  | .cpy ty a => .cpy ty (canonVal table a)
  | .cnv op ft tt a => .cnv op ft tt (canonVal table a)
  | .ld ty a => .ld ty (canonVal table a)

/-- Algebraic identities for identical integer operands (looked through the block's copy
    entries): `x ^ x = 0`, `x - x = 0`, `x & x = x`, `x | x = x`.  Folding the op away — instead
    of leaving a same-operand ALU op for the backend — also keeps byte-wide ALU ops with
    high-byte-requiring register operands out of the instruction stream. -/
def selfFold (table : List (ExprKey × VReg)) : Inst → Option Inst
  | .bin dst op ty a b =>
    if ty.isFloat then none
    else
      let a := canonVal table a
      let b := canonVal table b
      if a == b then
        match op with
        | .xor | .sub => some (.copy dst ty (.imm 0))
        | .and | .or => some (.copy dst ty a)
        | _ => none
      else none
  | _ => none

/-- The value-numbering key and result type of a CSE candidate (`none` = not a candidate).
    Floating-point instructions are not value-numbered: the pass is conservative about float
    semantics (a redundant float op is cheap, and keeping it avoids re-materialising a value
    that a later float instruction may have to recompute bit-exactly). -/
def keyOf : Inst → Option (ExprKey × Ty)
  | .bin _ op ty a b => if ty.isFloat then none else some (.bin op ty a b, ty)
  | .un _ op ty a => if ty.isFloat then none else some (.un op ty a, ty)
  | .cmp _ op ty a b => if ty.isFloat then none else some (.cmp op ty a b, .i32)
  | .copy _ ty a => if ty.isFloat then none else some (.cpy ty a, ty)
  | .conv _ op ft tt a => if ft.isFloat || tt.isFloat then none else some (.cnv op ft tt a, tt)
  | .load _ ty a => if ty.isFloat then none else some (.ld ty a, ty)
  | _ => none

/-- The vregs read by a key (all of them must be single-definition for CSE to apply). -/
def keyRegs : ExprKey → List VReg
  | .bin _ _ a b => valUses a ++ valUses b
  | .un _ _ a => valUses a
  | .cmp _ _ a b => valUses a ++ valUses b
  | .cpy _ a => valUses a
  | .cnv _ _ _ a => valUses a
  | .ld _ a => valUses a

/-- Whether the instruction ends block-local load value numbering (may write memory or act as a
    compiler barrier).  Pure-expression entries survive it. -/
def clobbersLoads : Inst → Bool
  | .store _ _ _ | .memcpy _ _ _ | .memzero _ _ => true
  | .call _ _ _ _ _ => true
  | .vaStart _ | .vaArg _ _ _ | .vaArgAgg _ _ _ | .vaCopy _ _ => true
  | .atomicLoad _ _ _ | .atomicStore _ _ _ | .atomicRMW _ _ _ _ _
  | .cmpxchg _ _ _ _ _ => true
  | .fence _ | .asm _ | .trap => true
  | _ => false

/-- Atomic instructions whose lowering writes the register that holds their value operand
    (`xchg` / `lock xadd` exchange the register with memory, so after them the register holds
    the *old* memory value, not the value the IR still attributes to it).  No table entry may
    survive them: CSE must not create a new use of any vreg after such an instruction. -/
def clobberRegs : Inst → Bool
  | .atomicStore _ _ _ | .atomicRMW _ _ _ _ _ | .cmpxchg _ _ _ _ _ => true
  | _ => false

/-- Drop every table entry a redefinition of `ds` invalidates: entries *reading* a redefined
    vreg (the expression's value changed) and entries *recording* a redefined vreg as their
    value (copy propagation through it would see the old value).  Multi-definition vregs make
    this mandatory: `single`-gating alone cannot keep a stale entry alive across a redefinition
    that the table never saw.
    Every recorded entry only references single-definition vregs (both recording paths gate on
    `single`), so a redefinition of a single-definition vreg can never match an entry: the
    filter only runs when a multi-definition vreg is redefined *and* the table actually
    mentions it, keeping the common case allocation-free. -/
def killRedefined (single : VReg → Bool) (ds : List VReg) (table : List (ExprKey × VReg)) :
    List (ExprKey × VReg) :=
  if ds.isEmpty || !(ds.any (fun d => !single d)) then table
  else
    if ds.any (fun d => table.any (fun e => e.2 == d || (keyRegs e.1).contains d)) then
      table.filter (fun e =>
        !(ds.any (fun d => (keyRegs e.1).contains d)) && !ds.contains e.2)
    else table

/-- Value-number one block's instructions against the inherited table (in order).
    Returns the new instructions and the table for the dominator-tree children. -/
def gvnInsts (single : VReg → Bool) :
    List (ExprKey × VReg) → List Inst → List Inst × List (ExprKey × VReg)
  | table, [] => ([], table)
  | table, i :: rest =>
    let table := killRedefined single ((C23.IR.instDefs i).map (·.1)) table
    let i := (selfFold table i).getD i
    match keyOf i with
    | some (k0, ty) =>
      let dst := (C23.IR.instDef i).map (·.1)
      let k := canonKey table k0
      let dstR := dst.getD 0
      let okRegs := (keyRegs k).all single
      let found := table.find? (fun e => e.1 == k)
      let useSrc : Option VReg :=
        match dst, found with
        | some d, some (_, src) =>
            if okRegs && single src && src != d then some src else none
        | _, _ => none
      let (here, tab') :=
        match useSrc with
        -- remember the replacement as a copy entry so later operands canonicalise through it
        | some src =>
            -- the copy entry is only recorded for a single-definition destination: a
            -- multi-def dstR could be redefined later in the block, leaving the entry stale
            ([.copy dstR ty (.reg src)],
             if single dstR then (.cpy ty (.reg src), dstR) :: table else table)
        | none =>
          let tab2 :=
            if clobbersLoads i then table.filter (fun e => !e.1.isLoad)
            else match found with
              | some _ => table
              | none => if dst.isSome && single dstR && okRegs then (k, dstR) :: table else table
          ([i], tab2)
      let (rest', tabFinal) := gvnInsts single tab' rest
      (here ++ rest', tabFinal)
    | none =>
      let tab' :=
        if clobberRegs i then []
        else if clobbersLoads i then table.filter (fun e => !e.1.isLoad) else table
      let (rest', tabFinal) := gvnInsts single tab' rest
      (i :: rest', tabFinal)

/-- DFS over the dominator tree, threading the value table from dominators to dominated blocks.
    Load entries and copy entries are *not* threaded: a load entry is only valid inside the block
    that recorded it (a store on some other path could change the value), and a copy entry is not
    worth keeping a vreg alive across blocks for.  Constant-like entries (no register operands at
    all) are likewise not threaded: they are cheaper to re-materialise than to keep a register
    alive for.  Pure-expression entries survive: they depend only on single-definition vregs,
    which memory effects cannot change. -/
def gvnDfs (rb : List Block) (children : Array (List Nat)) (single : VReg → Bool) :
    Nat → Nat → List (ExprKey × VReg) → List (Label × Block)
  | 0, _, _ => []
  | fuel + 1, i, table =>
    let b := rb[i]!
    let (is, tab) := gvnInsts single table b.insts.toList
    let tab := tab.filter (fun e =>
      !e.1.isLoad && !e.1.isCpy && !(keyRegs e.1).isEmpty)
    (b.label, { b with insts := is.toArray }) ::
      (children[i]!).flatMap (fun c => gvnDfs rb children single fuel c tab)

/-- GVN/CSE of one function (unguarded).  Labels, terminators and block order are unchanged. -/
def gvnCore (f : Func) : Func :=
  let bs := f.blocks.toList
  match bs with
  | [] => f
  | b0 :: _ =>
    let rb := reachBlocks bs
    let blocks : Array Block := rb.toArray
    let l2i := blockIdxOf bs
    let n := rb.length
    let dom := domFix (n * n + 2) rb (predsIdxOf blocks l2i)
      (reachIdxOf blocks l2i) (domInit n)
    let children := domChildren n dom
    let single : VReg → Bool := isSingleDef (defCounts f)
    let rewritten := gvnDfs rb children single n 0 []
    { f with blocks := (bs.map (fun b =>
      match rewritten.find? (fun p => p.1 == b.label) with
      | some (_, b') => b'
      | none => b)).toArray }

/-- GVN/CSE of one function.  The result is kept only when it still satisfies branch-target
    existence, label uniqueness and the entry block (all preserved by construction; the guard
    makes the pass safe even on malformed input). -/
def gvnOptimize (f : Func) : Func :=
  let r := gvnCore f
  if C23.Spec.branchTargetsExist r && C23.Spec.labelsUnique r
      && ((r.blocks[0]?.map (·.label)) == f.blocks[0]?.map (·.label))
  then r else f

end C23.Opt
