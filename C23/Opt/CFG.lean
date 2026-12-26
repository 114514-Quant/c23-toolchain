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

/-- Label→index table over the blocks of one function (O(1) label lookups; the passes below
    would be quadratic or worse if every lookup scanned the block list). -/
def blockIdxOf (bs : List Block) : Array (Option Nat) :=
  let arr : Array Block := bs.toArray
  let maxL := arr.foldl (fun m b => max m b.label) 0
  (List.range arr.size).foldl
    (fun a i => a.setIfInBounds arr[i]!.label (some i))
    (Array.mkArray (maxL + 1) none)

/-! ### Jump threading -/

/-- Ultimate jump target of `l`: follow blocks that are empty and only jump.
    `visited` breaks cycles; `fuel` bounds the recursion (this file avoids `partial def`). -/
def ultA : Nat → Array Block → Array (Option Nat) → List Label → Label → Label
  | 0, _, _, _, l => l
  | n + 1, arr, l2i, visited, l =>
    if visited.contains l then l
    else match l2i.getD l none with
      | some j => match arr[j]!.term with
        | .jmp m => if arr[j]!.insts.isEmpty then ultA n arr l2i (l :: visited) m else l
        | _ => l
      | none => l

/-- `ult` on the block list directly (kept for the W2-OPTCFG unit tests). -/
def ult (fuel : Nat) (bs : List Block) (visited : List Label) (l : Label) : Label :=
  ultA fuel bs.toArray (blockIdxOf bs) visited l

/-- Rewrite every `jmp` to its ultimate target. -/
def threadBlock (arr : Array Block) (l2i : Array (Option Nat)) (b : Block) : Block :=
  match b.term with
  | .jmp l => { b with term := .jmp (ultA (arr.size + 1) arr l2i [] l) }
  | _ => b

def threadPass (bs : List Block) : List Block :=
  let arr : Array Block := bs.toArray
  let l2i := blockIdxOf bs
  arr.toList.map (threadBlock arr l2i)

/-! ### Unreachable-block removal -/

/-- Largest label mentioned anywhere in `bs` (block labels and terminator targets). -/
def maxLabel (bs : List Block) : Nat :=
  bs.foldl (fun a b => (termTargets b.term).foldl (fun a t => max a t) (max a b.label)) 0

/-- For each label, the indices of the blocks carrying it (duplicate labels — invalid IR the
    `simplifyFunc` guard rejects later — keep the old by-label propagation by contributing
    every copy). -/
def labelGroups (arr : Array Block) : Array (Array Nat) :=
  let g0 : Array (Array Nat) :=
    Array.mkArray (arr.foldl (fun m b => max m b.label) 0 + 1) (Array.mkArray 0 0)
  (List.range arr.size).foldl (fun g i =>
    let l := arr[i]!.label
    g.setIfInBounds l ((g.getD l #[]).push i)) g0

/-- Reachability worklist over labels: `seen` marks labels already queued, `reachL` marks
    labels reachable from the entry label — the same least fixpoint the old list-based
    `closeFix` computed.  Each label is queued at most once, so fuel `maxL + 2` suffices. -/
def reachFix : Array (Array Nat) → Array Block →
    Nat → Array Bool → Array Bool → List Label → Array Bool
  | _, _, 0, _, reachL, _ => reachL
  | _, _, _ + 1, _, reachL, [] => reachL
  | groups, arr, n + 1, seen, reachL, l :: rest =>
    let reachL := reachL.setIfInBounds l true
    let (seen, work) := (groups.getD l #[]).foldl (fun acc i =>
      (termTargets arr[i]!.term).foldl (fun acc t =>
        if acc.1.getD t false then acc
        else (acc.1.setIfInBounds t true, t :: acc.2)) acc) (seen, rest)
    reachFix groups arr n seen reachL work

/-- Labels reachable from the entry label (the set the old `closeFix` computed). -/
def reachLabels (bs : List Block) (l0 : Label) : List Label :=
  match bs with
  | [] => [l0]
  | _ :: _ =>
    let arr : Array Block := bs.toArray
    let maxL := maxLabel bs
    let reachL := reachFix (labelGroups arr) arr (maxL + 2)
      ((Array.mkArray (maxL + 1) false).setIfInBounds l0 true)
      (Array.mkArray (maxL + 1) false) [l0]
    (List.range (maxL + 1)).filter (fun l => reachL.getD l false)

/-- Drop blocks not reachable from the entry. -/
def removeUnreachable (bs : List Block) : List Block :=
  match bs with
  | [] => []
  | b0 :: _ =>
    let arr : Array Block := bs.toArray
    let maxL := maxLabel bs
    let reachL := reachFix (labelGroups arr) arr (maxL + 2)
      ((Array.mkArray (maxL + 1) false).setIfInBounds b0.label true)
      (Array.mkArray (maxL + 1) false) [b0.label]
    arr.toList.filter (fun b => reachL.getD b.label false)

/-! ### Block merging -/

/-- Labels of the blocks whose terminator targets `l`. -/
def predsOf (bs : List Block) (l : Label) : List Label :=
  bs.filterMap (fun x => if (termTargets x.term).contains l then some x.label else none)

/-- Per-label predecessor counts: `nPreds[l]` is the number of blocks whose terminator targets
    `l` (one entry per targeting block, matching `predsOf`). -/
def predCounts (arr : Array Block) : Array Nat :=
  let maxL := arr.foldl (fun m b => max m b.label) 0
  arr.foldl (fun c b =>
    let ts := termTargets b.term
    ts.foldl (fun c t =>
      if (ts.filter (· == t)).head? == some t then
        c.setIfInBounds t (c.getD t 0 + 1)
      else c) c)
    (Array.mkArray (maxL + 1) 0)

/-- `b` ends in `jmp l`; `lb` is the block labelled `l`.  Merging is allowed when `l` is not
    the entry label, not `b` itself, `b` is `l`'s only predecessor, and `lb`'s terminator does
    not jump back to `l` (that target would disappear with `lb`). -/
def canMerge (nPreds : Array Nat) (entry : Option Label) (b : Block) (l : Label) (lb : Block) :
    Bool :=
  entry.all (fun e => e != l) && l != b.label && nPreds.getD l 0 == 1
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
def findMergeAux (arr : Array Block) (l2i : Array (Option Nat)) (nPreds : Array Nat)
    (entry : Option Label) : List Block → Option (Block × Block)
  | [] => none
  | b :: rest =>
    match b.term with
    | .jmp l =>
      match l2i.getD l none with
      | some i =>
        let lb := arr[i]!
        if canMerge nPreds entry b l lb then some (b, lb)
        else findMergeAux arr l2i nPreds entry rest
      | none => findMergeAux arr l2i nPreds entry rest
    | _ => findMergeAux arr l2i nPreds entry rest

def findMerge (bs : List Block) : Option (Block × Block) :=
  let arr := bs.toArray
  findMergeAux arr (blockIdxOf bs) (predCounts arr) (entryLabel bs) bs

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

/-- A floating-point arithmetic, comparison or conversion instruction: executing it may raise
    an IEC 60559 exception flag (invalid / divbyzero / overflow / underflow / inexact) or its
    result may depend on the current rounding direction.  The optimiser treats FENV_ACCESS as
    always ON (Annex F plan A), so such an instruction is never deleted, moved or merged — not
    even when its result is unused, because the flags it raises stay observable through
    `fetestexcept`.  (Exact data movement — `copy` — is exempt: it raises no flag and its
    result is the same in every rounding mode.) -/
def instFloaty : Inst → Bool
  | .bin _ _ ty _ _ => ty.isFloat
  | .un _ _ ty _ => ty.isFloat
  | .cmp _ _ ty _ _ => ty.isFloat
  | .conv _ _ ft tt _ => ft.isFloat || tt.isFloat
  | _ => false

/-- Boolean table indexed by vreg number: is this vreg read anywhere in `bs`?  (Checking a
    list of used registers per instruction would make DCE quadratic in the function size.) -/
def usedSetOf (bs : List Block) : Array Bool :=
  let maxR := bs.foldl (fun a b =>
    b.insts.foldl (fun a i => (instUses i).foldl (fun a r => max a r) a)
      ((termUses b.term).foldl (fun a r => max a r) a)) 0
  let u : Array Bool := Array.mkArray (maxR + 1) false
  bs.foldl (fun u b =>
    let u := b.insts.foldl (fun u i => (instUses i).foldl (fun u r => u.setIfInBounds r true) u) u
    (termUses b.term).foldl (fun u r => u.setIfInBounds r true) u) u

/-- A pure instruction (bin/un/cmp/conv/copy) whose destination is never read is dead —
    except a floating-point arithmetic/comparison/conversion one, which may raise exception
    flags or depend on the rounding direction and always stays (see `instFloaty`).
    Loads, stores, calls, alloca, va_* and trap have effects and always stay. -/

def instDead (u : Array Bool) : Inst → Bool
  | i@(.bin d _ _ _ _) => !u.getD d false && !(instFloaty i)
  | i@(.un d _ _ _) => !u.getD d false && !(instFloaty i)
  | i@(.cmp d _ _ _ _) => !u.getD d false && !(instFloaty i)
  | i@(.conv d _ _ _ _) => !u.getD d false && !(instFloaty i)
  | .copy d _ _ => !u.getD d false
  | _ => false

def dceOnce (bs : List Block) : List Block :=
  let u := usedSetOf bs
  bs.map (fun b => { b with insts := b.insts.filter (fun i => !instDead u i) })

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
