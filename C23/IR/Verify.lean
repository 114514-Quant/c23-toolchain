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

def vsUnion (a b : VSet) : VSet := a.zipWith b (fun x y => x || y)
def vsInter (a b : VSet) : VSet := a.zipWith b (fun x y => x && y)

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

/-- Map from a block label to its index in `f.blocks`. Labels are unique but their values carry
    no relationship to block positions, so every label→block lookup must go through this table. -/
def labelToIdx (f : Func) : Array (Option Nat) :=
  let maxL := f.blocks.foldl (fun m b => max m b.label) 0
  (List.range f.blocks.size).foldl
    (fun a i => a.setIfInBounds f.blocks[i]!.label (some i))
    (Array.mkArray (maxL + 1) none)

/-- Predecessor block indices of every block index. Terminator targets are labels and are
    translated through `labelToIdx`; targets that name no block are ignored. -/
def predsOf (f : Func) : Array (List Nat) :=
  let nb := f.blocks.size
  let l2i := labelToIdx f
  (List.range nb).foldl (fun ps b =>
    (termTargets f.blocks[b]!.term).foldl (fun ps l =>
      match l2i.getD l none with
      | some i => ps.modify i (fun p => b :: p)
      | none => ps) ps)
  (Array.mkArray nb [])

/-- One sweep of the must-be-defined dataflow: the in-set of block `b` is the intersection over
    predecessors of (in-set ∪ defs) — the vregs defined on EVERY path to `b`'s entry. The entry
    block's in-set is the parameter set; blocks without predecessors accept everything (vacuously,
    no path can use an undefined vreg). -/
def dfSweep (f : Func) (preds : Array (List Nat)) (defs : Array VSet) (params : VSet)
    (ins : Array VSet) : Array VSet :=
  let top : VSet := Array.mkArray f.numVRegs true
  let nb := f.blocks.size
  (List.range nb).foldl (fun acc b =>
    acc.push (
      if b == 0 then params
      else
        (preds.getD b []).foldl
          (fun s p => vsInter s (vsUnion (ins.getD p top) (defs.getD p top))) top))
  #[]

/-- Iterate `dfSweep` to the greatest fixpoint. In-sets only shrink and their total size is at
    most `blocks.size * numVRegs`, so that many sweeps plus one reach the fixpoint. -/
def dfFix (f : Func) (preds : Array (List Nat)) (defs : Array VSet) (params : VSet)
    (fuel : Nat) (ins : Array VSet) : Array VSet :=
  match fuel with
  | 0 => ins
  | k + 1 =>
      let ins' := dfSweep f preds defs params ins
      if ins'.isEqv ins (fun a b => a == b) then ins
      else dfFix f preds defs params k ins'

/-! ### The checks -/

/-- Check one `Val` position: vreg in range, defined on every path, type matching the expected
    type; slot in range; symbol known to the module. Immediates are never checked. -/
def valOk (m : Module) (f : Func) (tm : TyMap) (s : VSet) (v : Val) (expect : Ty) : Bool :=
  match v with
  | .reg r =>
      r < f.numVRegs && s.getD r false &&
        (match tm r with
        | some t => t == expect
        | none => true)
  | .slot i _ => i < f.slots.size
  | .global sym _ => knownSym m sym
  | _ => true

/-- Check the instructions of one block: every use must be defined on every path (the block's
    entry set `s0` plus the definitions seen so far), operand types must match, slots/symbols
    must exist, and `vaStart` may only appear in variadic functions. Returns the set of vregs
    defined at the end of the block. -/
def checkBlock (m : Module) (f : Func) (tm : TyMap) (b : Block) (s0 : VSet) : CResult VSet :=
  b.insts.foldlM (fun s i =>
    let usesOk := (instUses i).all (fun p => valOk m f tm s p.1 p.2)
    let vaOk := match i with
      | .vaStart _ => f.variadic
      | _ => true
    if usesOk && vaOk then
      .ok ((instDefs i).foldl (fun s (d, _) => s.setIfInBounds d true) s)
    else
      .error { msg := s!"IR verify: {f.name}: ill-formed instruction {repr i}" }) s0

/-- Check a block terminator: its uses must be defined, and `ret` must agree with the function's
    `RetKind` (void returns nothing; scalar returns a value of that type; aggregate returns the
    `i64` address of the object). -/
def checkTerm (m : Module) (f : Func) (tm : TyMap) (b : Block) (s : VSet) : CResult Unit :=
  if (termUses b.term).all (fun p => valOk m f tm s p.1 p.2) then
    match b.term, f.ret with
    | .ret none, .void => .ok ()
    | .ret none, _ => .error { msg := s!"IR verify: {f.name}: missing return value" }
    | .ret (some _), .void => .error { msg := s!"IR verify: {f.name}: return value in void function" }
    | .ret (some v), .scalar ty =>
        if valOk m f tm s v ty then .ok ()
        else .error { msg := s!"IR verify: {f.name}: return value type mismatch" }
    | .ret (some v), .agg _ =>
        if valOk m f tm s v .i64 then .ok ()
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
  let top : VSet := Array.mkArray n true
  let preds := predsOf f
  let defs := f.blocks.map (blockDefs n)
  let params := paramDefs n f.params
  let ins := dfFix f preds defs params (nb * n + 1) (Array.mkArray nb top)
  (List.range nb).foldlM (fun _ b => do
    let blk := f.blocks[b]!
    let s ← checkBlock m f tm blk (ins.getD b top)
    checkTerm m f tm blk s) ()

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
