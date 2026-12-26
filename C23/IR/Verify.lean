/-
  C23.IR.Verify — IR well-formedness checker, run on every compilation (translation validation):
  unique block labels, entry block exists, branch targets exist, every vreg < numVRegs, vregs are
  defined before use on every path (dataflow), operand types consistent with instruction types,
  slots referenced exist, `ret` value presence matches `RetKind`, `vaStart` only in variadic
  functions, symbols referenced are defined or in `externs`.

  OWNER: task W2-IRVERIFY.
  The label/target checks use the LOCKED reference predicates `Spec.labelsUnique` /
  `Spec.branchTargetsExist` directly, so `verifyFunc = .ok` implies them by construction
  (proofs in C23/Proofs/IRVerify.lean, obligations `Obl.verify_targets` / `Obl.verify_unique`).
-/
import C23.Core.IR
import C23.Spec.IRSem

namespace C23.IR

/-! ### Instruction shape -/

/-- The vreg an instruction defines, with its type (`cmp` yields `i32`, `alloca` an `i64`
    address; aggregate call results and `vaArgAgg` write through a `Val`, no vreg). -/
def instDef : Inst → Option (VReg × Ty)
  | .bin d _ ty _ _ => some (d, ty)
  | .un d _ ty _ => some (d, ty)
  | .cmp d _ _ _ _ => some (d, .i32)
  | .conv d _ _ ty _ => some (d, ty)
  | .copy d ty _ => some (d, ty)
  | .load d ty _ => some (d, ty)
  | .alloca d _ _ => some (d, .i64)
  | .vaArg d ty _ => some (d, ty)
  | .call r _ _ _ _ =>
      match r with
      | .scalar d ty => some (d, ty)
      | _ => none
  -- phase 2
  | .atomicLoad d ty _ => some (d, ty)
  | .atomicRMW d _ ty _ _ => some (d, ty)
  | .cmpxchg d ty _ _ _ => some (d, ty)
  | .tlsAddr d _ _ => some (d, .i64)
  | .frameAddr d _ => some (d, .i64)
  | .retAddr d _ => some (d, .i64)
  | _ => none

/-- Phase 2: every vreg an instruction defines (an inline `asm` block may define several). -/
def instDefs (i : Inst) : List (VReg × Ty) :=
  match i with
  | .asm a => a.outputs.filterMap (fun o => o.dst.map (fun d => (d, o.ty)))
  | _ => (instDef i).toList

/-- Expected type of each `Val` position of a call argument. -/
def argUses : Arg → List (Val × Ty)
  | .scalar ty v => [(v, ty)]
  | .agg addr _ => [(addr, .i64)]

/-- All `Val` positions of an instruction, each with the type expected there (addresses are
    `i64`; immediates carry no type and are never checked). -/
def instUses : Inst → List (Val × Ty)
  | .bin _ _ ty a b => [(a, ty), (b, ty)]
  | .un _ _ ty a => [(a, ty)]
  | .cmp _ _ ty a b => [(a, ty), (b, ty)]
  | .conv _ _ ft _ a => [(a, ft)]
  | .copy _ ty a => [(a, ty)]
  | .load _ _ addr => [(addr, .i64)]
  | .store ty addr v => [(addr, .i64), (v, ty)]
  | .memcpy d s _ => [(d, .i64), (s, .i64)]
  | .memzero d _ => [(d, .i64)]
  | .call r c args _ _ =>
      (c, .i64) :: (match r with
        | .agg d _ => [(d, .i64)]
        | _ => []) ++ args.flatMap argUses
  | .alloca _ s _ => [(s, .i64)]
  | .vaStart ap => [(ap, .i64)]
  | .vaArg _ _ ap => [(ap, .i64)]
  | .vaArgAgg d _ ap => [(d, .i64), (ap, .i64)]
  | .vaCopy d s => [(d, .i64), (s, .i64)]
  | .trap => []
  -- phase 2
  | .atomicLoad _ _ addr => [(addr, .i64)]
  | .atomicStore ty addr v => [(addr, .i64), (v, ty)]
  | .atomicRMW _ _ ty addr v => [(addr, .i64), (v, ty)]
  | .cmpxchg _ ty addr e d => [(addr, .i64), (e, ty), (d, ty)]
  | .fence _ => []
  | .tlsAddr _ _ _ => []
  | .dbgLoc _ => []
  | .asm a =>
      (a.inputs ++ a.outputs).flatMap (fun o =>
        (match o.val with | some v => [(v, o.ty)] | none => []) ++
        (match o.addr with | some v => [(v, .i64)] | none => []))
  | .frameAddr _ _ => []
  | .retAddr _ _ => []

/-- All `Val` positions of a terminator other than `ret` (checked against `RetKind` separately). -/
def termUses : Term → List (Val × Ty)
  | .br c _ _ => [(c, .i32)]
  | .switch v ty _ _ => [(v, ty)]
  | _ => []

/-- Is `s` known to the module (a defined global, a defined function, or an extern)? -/
def knownSym (m : Module) (s : String) : Bool :=
  m.globals.any (fun g => g.name == s) || m.funcs.any (fun fn => fn.name == s) ||
    m.externs.contains s

/-! ### Vreg types -/

/-- Type of each vreg; `none` = defined nowhere (rejected by the dataflow check). -/
abbrev TyMap := VReg → Option Ty

/-- Build the vreg type map from the parameters and every instruction definition; fails on
    out-of-range vregs, out-of-range parameter slots and conflicting redefinitions. -/
def tyMapOf (f : Func) : CResult TyMap := do
  let n := f.numVRegs
  let addDef (tm : TyMap) (d : VReg) (t : Ty) : CResult TyMap :=
    if d < n then
      match tm d with
      | none => .ok fun r => if r == d then some t else tm r
      | some t' =>
          if t' == t then .ok tm
          else .error { msg := s!"IR verify: {f.name}: vreg {d} defined as both {repr t'} and {repr t}" }
    else
      .error { msg := s!"IR verify: {f.name}: vreg {d} out of range (numVRegs = {n})" }
  let tm0 : TyMap := fun _ => none
  let tm1 ← f.params.foldlM (fun tm p =>
    match p with
    | .scalar r ty => addDef tm r ty
    | .agg s _ =>
        if s < f.slots.size then .ok tm
        else .error { msg := s!"IR verify: {f.name}: parameter slot {s} out of range" }) tm0
  let tm ← f.blocks.foldlM (fun tm b =>
    b.insts.foldlM (fun tm i =>
      (instDefs i).foldlM (fun tm (d, t) => addDef tm d t) tm) tm) tm1
  .ok tm

/-! ### Defined-before-use dataflow -/

/-- Vreg sets: `true` = defined. Every set has size `numVRegs`. -/
abbrev VSet := Array Bool

/-- Vregs defined by the instructions of one block. -/
def blockDefs (n : Nat) (b : Block) : VSet :=
  b.insts.foldl (fun s i =>
    (instDefs i).foldl (fun s (d, _) => if d < n then s.setIfInBounds d true else s) s)
    (Array.mkArray n false)

/-- Vregs defined at function entry (scalar parameters). -/
def paramDefs (n : Nat) (ps : List Param) : VSet :=
  ps.foldl (fun s p =>
    match p with
    | .scalar r _ => if r < n then s.setIfInBounds r true else s
    | .agg _ _ => s) (Array.mkArray n false)

/-- Successor labels of a terminator. -/
def termTargets : Term → List Label
  | .jmp l => [l]
  | .br _ t f => [t, f]
  | .switch _ _ cs d => d :: cs.map (fun p => p.2)
  | _ => []

/-- Map from a block label to its index in `f.blocks`. -/
def labelToIdx (f : Func) : Array (Option Nat) :=
  (List.range f.blocks.size).foldl
    (fun a i => a.setIfInBounds f.blocks[i]!.label (some i))
    (Array.mkArray (f.blocks.foldl (fun m b => max m b.label) 0 + 1) none)

/-- Predecessor block indices of every block index. -/
def predsOf (f : Func) : Array (List Nat) :=
  let l2i := labelToIdx f
  (List.range f.blocks.size).foldl (fun ps b =>
    (termTargets f.blocks[b]!.term).foldl (fun ps l =>
      match l2i.getD l none with
      | some i => ps.setIfInBounds i (b :: ps.getD i [])
      | none => ps) ps)
  (Array.mkArray f.blocks.size [])

/-- Propagate "vreg `r` is not defined on every path to the block's entry" through the CFG:
    from an undefined block `p` the vreg is undefined at a successor `b` exactly when `p`
    does not define it.  Breadth-first with a visited array, so every block is queued at
    most once; the fuel bounds the number of pops. -/
def undefBfs (succs : Array (List Nat)) (defs : Array VSet) (r : Nat)
    (marked : List Nat) (work : List Nat) (fuel : Nat) : List Nat :=
  match fuel with
  | 0 => marked
  | n + 1 =>
      match work with
      | [] => marked
      | p :: rest =>
          let acc := (succs.getD p []).foldl (fun acc b =>
            let m := acc.1
            let w := acc.2
            if b == 0 || m.contains b then (m, w)
            else if !((defs[p]? : Option VSet).getD (Array.mkArray 0 false)).getD r false then
              (b :: m, b :: w)
            else (m, w)) (marked, rest)
          undefBfs succs defs r acc.1 acc.2 n

/-- The vregs NOT defined on every path to each block's entry, as one list per block
    (sparse: most blocks have few undefined vregs).  `r` is undefined at the entry of `b`
    iff some predecessor `p` of `b` has `r` undefined at its own entry and does not define
    it; blocks without predecessors accept everything, and the entry block's undefined list
    (the non-parameters) is supplied by the caller.  This is the complement of the
    must-be-defined fixpoint that `dfSweep`/`dfFix` used to compute, obtained per vreg by
    breadth-first propagation in O(numVRegs * (blocks + edges)). -/
def undefSets (f : Func) (params : VSet) (defs : Array VSet) : Array (List Nat) :=
  let nb := f.blocks.size
  let l2i := labelToIdx f
  let succs : Array (List Nat) :=
    (List.range nb).foldl (fun acc b =>
      (termTargets f.blocks[b]!.term).foldl (fun (acc : Array (List Nat)) l =>
        match l2i.getD l none with
        | some i => acc.modify i (fun s => b :: s)
        | none => acc) acc) (Array.mkArray nb [])
  let edges := f.blocks.foldl (fun a b => a + (termTargets b.term).length) 0
  (List.range f.numVRegs).foldl (fun acc r =>
    let marked := undefBfs succs defs r []
      (if params.getD r false then [] else [0]) (nb + edges + 8)
    marked.foldl (fun acc b => acc.setIfInBounds b (r :: acc.getD b [])) acc)
    (Array.mkArray nb [])

/-! ### The checks -/

/-- Check one `Val` position: vreg in range, defined on every path, type matching the expected
    type; slot in range; symbol known to the module. Immediates are never checked. -/
def valOk (m : Module) (f : Func) (tm : TyMap) (und : List Nat) (v : Val) (expect : Ty) : Bool :=
  match v with
  | .reg r =>
      r < f.numVRegs && !und.contains r &&
        (match tm r with
        | some t => t == expect
        | none => true)
  | .slot i _ => i < f.slots.size
  | .global sym _ => knownSym m sym
  | _ => true

/-- Check the instructions of one block: every use must be defined on every path (the block's
    entry undefined-list `und0` minus the definitions seen so far), operand types must match,
    slots/symbols must exist, and `vaStart` may only appear in variadic functions. Returns the
    list of vregs still undefined at the end of the block. -/
def checkBlock (m : Module) (f : Func) (tm : TyMap) (b : Block) (und0 : List Nat) :
    CResult (List Nat) :=
  b.insts.foldlM (fun und i =>
    let usesOk := (instUses i).all (fun p => valOk m f tm und p.1 p.2)
    let vaOk := match i with
      | .vaStart _ => f.variadic
      | _ => true
    if usesOk && vaOk then
      .ok ((instDefs i).foldl (fun und (d, _) => und.filter (· != d)) und)
    else
      .error { msg := s!"IR verify: {f.name}: ill-formed instruction {repr i}" }) und0

/-- Check a block terminator: its uses must be defined, and `ret` must agree with the function's
    `RetKind` (void returns nothing; scalar returns a value of that type; aggregate returns the
    `i64` address of the object). -/
def checkTerm (m : Module) (f : Func) (tm : TyMap) (b : Block) (und : List Nat) : CResult Unit :=
  if (termUses b.term).all (fun p => valOk m f tm und p.1 p.2) then
    match b.term, f.ret with
    | .ret none, .void => .ok ()
    | .ret none, _ => .error { msg := s!"IR verify: {f.name}: missing return value" }
    | .ret (some _), .void => .error { msg := s!"IR verify: {f.name}: return value in void function" }
    | .ret (some v), .scalar ty =>
        if valOk m f tm und v ty then .ok ()
        else .error { msg := s!"IR verify: {f.name}: return value type mismatch" }
    | .ret (some v), .agg _ =>
        if valOk m f tm und v .i64 then .ok ()
        else .error { msg := s!"IR verify: {f.name}: return value type mismatch" }
    | _, _ => .ok ()
  else
    .error { msg := s!"IR verify: {f.name}: ill-formed terminator {repr b.term}" }

/-- All checks that need the module context: vreg types and ranges, defined-before-use dataflow,
    slot ranges, symbol references, `ret`/`RetKind` agreement and `vaStart` placement. -/
def checkBody (m : Module) (f : Func) : CResult Unit := do
  let tm ← tyMapOf f
  let n := f.numVRegs
  let nb := f.blocks.size
  let defs := f.blocks.map (blockDefs n)
  let params := paramDefs n f.params
  -- per-block lists of vregs NOT defined on every path to the block's entry
  let undB := undefSets f params defs
  let und0 : List Nat := (List.range n).filter (fun r => !(params.getD r false))
  (List.range nb).foldlM (fun _ b => do
    let blk := f.blocks[b]!
    let und ← checkBlock m f tm blk (if b == 0 then und0 else undB.getD b [])
    checkTerm m f tm blk und) ()

/-- Structural checks. The label and branch-target predicates are the LOCKED reference
    definitions from `C23.Spec`, so a successful check implies them by construction. -/
def checkStructure (f : Func) : CResult Unit :=
  if f.blocks.isEmpty then
    .error { msg := s!"IR verify: {f.name}: function has no entry block" }
  else if Spec.labelsUnique f then
    if Spec.branchTargetsExist f then
      .ok ()
    else
      .error { msg := s!"IR verify: {f.name}: branch target does not exist" }
  else
    .error { msg := s!"IR verify: {f.name}: duplicate block label" }

/-- Verify one function of a module (translation validation; run on every compilation). -/
def verifyFunc (m : Module) (f : Func) : CResult Unit :=
  match checkStructure f with
  | .ok () => checkBody m f
  | .error e => .error e

def verifyModule (m : Module) : CResult Unit := do
  for f in m.funcs do verifyFunc m f

end C23.IR
