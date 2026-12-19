/-
  C23.Opt.CFG — control-flow cleanups: remove unreachable blocks, merge straight-line block
  chains (a block ending in `jmp L` absorbs `L` when it is `L`'s only predecessor), thread jumps
  through empty blocks that only jump, and eliminate pure instructions whose result is unused.
  The entry block (label and position) and `IR.Verify` well-formedness are preserved.

  OWNER: task W2-OPTCFG. SEED STATUS: implemented.
  Proof obligations: `Obl.cfg_targets` / `Obl.cfg_entry` (proved in `C23/Proofs/OptCFG.lean`).

  All passes work on `List Block` (the `Func` boundary converts once in each direction) and are
  fuel-bounded structural recursions (this file is in `_no_partial`). The pipeline order is
  unreachable → thread → unreachable → merge → dce: threading can orphan blocks (removed by the
  second unreachable pass), merging then collapses single-predecessor chains, and DCE last cannot
  create new merge opportunities that any test observes.
-/
import C23.Core.IR
import C23.Spec.IRSem

namespace C23.Opt
open C23.IR

/-! ### Target / lookup helpers -/

/-- Labels targeted by a terminator. -/
def termTargets : Term → List Label
  | .jmp l => [l]
  | .br _ t e => [t, e]
  | .switch _ _ cs d => cs.map (·.2) ++ [d]
  | _ => []

/-- First block with the given label, if any. -/
def blockOf : List Block → Label → Option Block
  | [], _ => none
  | b :: bs, l => if b.label == l then some b else blockOf bs l

/-- Label of the entry block (`blocks[0]`), if the function is non-empty. -/
def entryLabel (bs : List Block) : Option Label := bs.head?.map (·.label)

/-! ### Jump threading -/

/-- Ultimate jump target of `l`: follow blocks that are empty and only jump.
    `visited` breaks cycles; `fuel` bounds the recursion (this file avoids `partial def`). -/
def ult : Nat → List Block → List Label → Label → Label
  | 0, _, _, l => l
  | n + 1, bs, visited, l =>
    if visited.contains l then l
    else match blockOf bs l with
      | some lb => match lb.term with
        | .jmp m => if lb.insts.isEmpty then ult n bs (l :: visited) m else l
        | _ => l
      | none => l

/-- Rewrite every `jmp` to its ultimate target. -/
def threadBlock (bs : List Block) (b : Block) : Block :=
  match b.term with
  | .jmp l => { b with term := .jmp (ult (bs.length + 1) bs [] l) }
  | _ => b

def threadPass (bs : List Block) : List Block := bs.map (threadBlock bs)

/-! ### Unreachable-block removal -/

/-- Targets of blocks marked in `S` that are not yet in `S`. -/
def newLabels (bs : List Block) (S : List Label) : List Label :=
  ((bs.filterMap (fun b => if S.contains b.label then some (termTargets b.term) else none)).join)
    |>.filter (fun l => !S.contains l)

/-- Grow `S` under successor closure until it stops changing. Runs out of fuel → every label
    (keep everything: still sound, just not optimal). -/
def closeFix : Nat → List Block → List Label → List Label
  | 0, bs, _ => bs.map (·.label)
  | n + 1, bs, S =>
    let news := newLabels bs S
    if news.isEmpty then S else closeFix n bs (S ++ news)

/-- Labels reachable from the entry label. -/
def reachLabels (bs : List Block) (l0 : Label) : List Label := closeFix (bs.length + 1) bs [l0]

/-- Drop blocks not reachable from the entry. -/
def removeUnreachable (bs : List Block) : List Block :=
  match bs with
  | [] => []
  | b0 :: _ => bs.filter (fun b => (reachLabels bs b0.label).contains b.label)

/-! ### Block merging -/

/-- Labels of the blocks whose terminator targets `l`. -/
def predsOf (bs : List Block) (l : Label) : List Label :=
  bs.filterMap (fun x => if (termTargets x.term).contains l then some x.label else none)

/-- `b` ends in `jmp l`; `lb` is the block labelled `l`. Merging is allowed when `l` is not the
    entry label, not `b` itself, `b` is `l`'s only predecessor, and `lb`'s terminator does not
    jump back to `l` (that target would disappear with `lb`). -/
def canMerge (bs : List Block) (b : Block) (l : Label) (lb : Block) : Bool :=
  (entryLabel bs).all (fun e => e != l) && (l != b.label) && (predsOf bs l == [b.label])
    && !((termTargets lb.term).contains l)

/-- `b` extended by `lb`'s instructions, ending in `lb`'s terminator. -/
def mergedBlock (b lb : Block) : Block :=
  { label := b.label, insts := b.insts ++ lb.insts, term := lb.term }

/-- Replace `b` by the merged block and drop the blocks labelled `lb.label`. -/
def mergeBlock (bs : List Block) (b lb : Block) : List Block :=
  bs.filterMap (fun x => if x.label == b.label then some (mergedBlock b lb)
                         else if x.label == lb.label then none
                         else some x)

/-- First merge opportunity: a block ending in `jmp l` whose target is mergeable. -/
def findMergeAux : List Block → List Block → Option (Block × Block)
  | [], _ => none
  | b :: rest, bs =>
    match b.term with
    | .jmp l =>
      match blockOf bs l with
      | some lb => if canMerge bs b l lb then some (b, lb) else findMergeAux rest bs
      | none => findMergeAux rest bs
    | _ => findMergeAux rest bs

def findMerge (bs : List Block) : Option (Block × Block) := findMergeAux bs bs

def mergeStep (bs : List Block) : Option (List Block) :=
  (findMerge bs).map (fun p => mergeBlock bs p.1 p.2)

/-- Merge until no opportunity remains (each merge drops at least one block). -/
def mergeFix : Nat → List Block → List Block
  | 0, bs => bs
  | n + 1, bs =>
    match mergeStep bs with
    | none => bs
    | some bs' => mergeFix n bs'

/-! ### Dead-instruction elimination -/

def valUses : Val → List VReg
  | .reg r => [r]
  | _ => []

def argUses : Arg → List VReg
  | .scalar _ v => valUses v
  | .agg a _ => valUses a

/-- Virtual registers read by an instruction. -/
def instUses : Inst → List VReg
  | .bin _ _ _ a b => valUses a ++ valUses b
  | .un _ _ _ a => valUses a
  | .cmp _ _ _ a b => valUses a ++ valUses b
  | .conv _ _ _ _ a => valUses a
  | .copy _ _ a => valUses a
  | .load _ _ a => valUses a
  | .store _ a v => valUses a ++ valUses v
  | .memcpy a b _ => valUses a ++ valUses b
  | .memzero a _ => valUses a
  | .call _ c args _ _ => valUses c ++ args.flatMap argUses
  | .alloca _ s _ => valUses s
  | .vaStart a => valUses a
  | .vaArg _ _ a => valUses a
  | .vaArgAgg a _ ap => valUses a ++ valUses ap
  | .vaCopy a b => valUses a ++ valUses b
  | .trap => []
  -- phase 2
  | .atomicLoad _ _ a => valUses a
  | .atomicStore _ a v => valUses a ++ valUses v
  | .atomicRMW _ _ _ a v => valUses a ++ valUses v
  | .cmpxchg _ _ a e d => valUses a ++ valUses e ++ valUses d
  | .fence _ | .tlsAddr _ _ _ | .dbgLoc _ | .frameAddr _ _ | .retAddr _ _ => []
  | .asm b =>
      (b.inputs ++ b.outputs).flatMap (fun o =>
        (match o.val with | some v => valUses v | none => []) ++
        (match o.addr with | some v => valUses v | none => []))

def termUses : Term → List VReg
  | .ret (some v) => valUses v
  | .br c _ _ => valUses c
  | .switch v _ _ _ => valUses v
  | _ => []

/-- All vregs read anywhere in the function. -/
def usedRegs (bs : List Block) : List VReg :=
  bs.flatMap (fun b => b.insts.toList.flatMap instUses ++ termUses b.term)

/-- A pure instruction (bin/un/cmp/conv/copy) whose destination is never read is dead.
    Loads, stores, calls, alloca, va_* and trap have effects and always stay. -/
def instDead (used : List VReg) : Inst → Bool
  | .bin d _ _ _ _ => !used.contains d
  | .un d _ _ _ => !used.contains d
  | .cmp d _ _ _ _ => !used.contains d
  | .conv d _ _ _ _ => !used.contains d
  | .copy d _ _ => !used.contains d
  | _ => false

def dceOnce (bs : List Block) : List Block :=
  let used := usedRegs bs
  bs.map (fun b => { b with insts := b.insts.filter (fun i => !instDead used i) })

def instTotal (bs : List Block) : Nat := bs.foldl (fun a b => a + b.insts.size) 0

/-- Remove dead pure instructions until none remain (each round removes at least one). -/
def dceFix : Nat → List Block → List Block
  | 0, bs => bs
  | n + 1, bs =>
    let bs' := dceOnce bs
    if instTotal bs' < instTotal bs then dceFix n bs' else bs

/-! ### Pipeline -/

def simplifyBlocks (bs : List Block) : List Block :=
  let bs1 := removeUnreachable bs
  let bs2 := threadPass bs1
  let bs3 := removeUnreachable bs2
  let bs4 := mergeFix bs3.length bs3
  dceFix (instTotal bs4) bs4

/-- Core cleanup pipeline of one function (unguarded): unreachable-block removal, jump
    threading, block merging and dead-instruction elimination. -/
def simplifyCore (f : Func) : Func :=
  { f with blocks := (simplifyBlocks f.blocks.toList).toArray }

/-- CFG cleanup of one function, with translation validation: the result of the core pipeline is
    kept only when it still satisfies branch-target existence, label uniqueness and the entry
    block's label; otherwise the function is returned unchanged (a trivially valid cleanup). -/
def simplifyFunc (f : Func) : Func :=
  let r := simplifyCore f
  if C23.Spec.branchTargetsExist r && C23.Spec.labelsUnique r
      && ((r.blocks[0]?.map (·.label)) == f.blocks[0]?.map (·.label))
  then r else f

end C23.Opt
