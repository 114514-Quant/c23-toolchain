/-
  C23.Opt.SSA — scalar optimisations on one function (phase 2, ELEC-500; docs/PHASE2.md
  §Optimisation): promotion of non-escaping scalar stack slots to virtual registers
  (mem2reg), copy propagation, sparse conditional constant propagation (SCCP) and
  dead-code elimination.

  The IR of C23/Core/IR.lean is not in SSA form (a vreg may be assigned more than once),
  so a promoted slot needs no phi nodes: one fresh vreg, assigned at every former store
  position.  A slot is promoted only when

  * every occurrence of its address is the exact operand `slot s 0` of a load/store of
    one common type whose width equals the slot's size (the address never escapes, not
    through call arguments, `memcpy`-style ops or inline `asm` operands either),
  * the slot is not an aggregate parameter slot, and
  * the value is stored on every path before every load (a must-availability dataflow
    over the CFG; the entry block never has the value available).

  Constant environments are per-block arrays over vregs; immediates are interpreted
  modulo the width of their using instruction, so every constant stored in the
  environment is normalised to the width of the vreg's definition.  All passes are
  fuel-bounded structural recursions (this file is in `_no_partial`) and rewrite
  instructions in place only — atomics, `asm`, calls, stores to memory and `dbgLoc`
  markers are never removed or reordered.  The pipeline (Opt/Pipeline.lean)
  translation-validates every result with `IR.verifyFunc` and keeps the input
  otherwise.

  OWNER: task PH2-OPT-SSA.  CONTRACT STATUS: implemented (mem2reg + copy prop + SCCP + DCE).
-/
import C23.Core.IR
import C23.Spec.IRSem
import C23.IR.Verify
import C23.Opt.Fold
import C23.Opt.CFG

namespace C23.Opt
open C23.IR

/-! ### Generic `Val` rewriting -/

def mapArg (mv : Val → Val) : Arg → Arg
  | .scalar ty v => .scalar ty (mv v)
  | .agg a info => .agg (mv a) info

def mapCallRet (mv : Val → Val) : CallRet → CallRet
  | .none => .none
  | .scalar d ty => .scalar d ty
  | .agg d info => .agg (mv d) info

/-- Rewrite every `Val` position of an instruction.  Inline `asm` is left untouched. -/
def mapInst : (Val → Val) → Inst → Inst
  | mv, .bin d op ty a b => .bin d op ty (mv a) (mv b)
  | mv, .un d op ty a => .un d op ty (mv a)
  | mv, .cmp d op ty a b => .cmp d op ty (mv a) (mv b)
  | mv, .conv d op ft tt a => .conv d op ft tt (mv a)
  | mv, .copy d ty a => .copy d ty (mv a)
  | mv, .load d ty a => .load d ty (mv a)
  | mv, .store ty a v => .store ty (mv a) (mv v)
  | mv, .call r callee args va fixed =>
      .call (mapCallRet mv r) (mv callee) (args.map (mapArg mv)) va fixed
  | mv, .alloca d sz al => .alloca d (mv sz) al
  | _, other => other

def mapTerm (mv : Val → Val) : Term → Term
  | .ret v => .ret (v.map mv)
  | .br c t f => .br (mv c) t f
  | .switch v ty cs d => .switch (mv v) ty cs d
  | t => t

def mapBlock (mv : Val → Val) (b : Block) : Block :=
  { b with insts := b.insts.map (mapInst mv), term := mapTerm mv b.term }

/-! ### Generic uses scan (inline `asm` operands included) -/

/-- Does `v` mention slot `s`? -/
def valMentions (s : Nat) : Val → Bool
  | .slot i _ => i == s
  | _ => false

/-- Visit every `Val` position of an argument. -/
def scanArgVals {σ : Type} (f : Val → σ → σ) : Arg → σ → σ
  | .scalar _ v, s => f v s
  | .agg a _, s => f a s

/-- Visit every `Val` position of an instruction, inline `asm` operands included. -/
def scanInstVals {σ : Type} (f : Val → σ → σ) : Inst → σ → σ
  | .bin _ _ _ a b, s => f b (f a s)
  | .un _ _ _ a, s => f a s
  | .cmp _ _ _ a b, s => f b (f a s)
  | .conv _ _ _ _ a, s => f a s
  | .copy _ _ a, s => f a s
  | .load _ _ a, s => f a s
  | .store _ a v, s => f v (f a s)
  | .call r c args _ _, s =>
      let s := f c s
      let s := match r with | .agg d _ => f d s | _ => s
      args.foldl (fun s a => scanArgVals f a s) s
  | .memcpy d src _, s => f src (f d s)
  | .memzero d _, s => f d s
  | .alloca _ sz _, s => f sz s
  | .vaStart ap, s => f ap s
  | .vaArg _ _ ap, s => f ap s
  | .vaArgAgg _ _ ap, s => f ap s
  | .vaCopy d src, s => f src (f d s)
  | .atomicLoad _ _ a, s => f a s
  | .atomicStore _ a v, s => f v (f a s)
  | .atomicRMW _ _ _ a v, s => f v (f a s)
  | .cmpxchg _ _ a e d, s => f d (f e (f a s))
  | .asm a, s =>
      (a.outputs ++ a.inputs).foldl (fun s o =>
        let s := match o.val with | some v => f v s | none => s
        match o.addr with | some v => f v s | none => s) s
  | _, s => s

/-- Visit every `Val` position of a terminator. -/
def scanTermVals {σ : Type} (f : Val → σ → σ) : Term → σ → σ
  | .ret v, s => match v with | some v => f v s | none => s
  | .br c _ _, s => f c s
  | .switch v _ _ _, s => f v s
  | _, s => s

/-- Does any `Val` position of the instruction mention slot `s`? -/
def instMentions (s : Nat) (i : Inst) : Bool := scanInstVals (fun v acc => acc || valMentions s v) i false

/-- Does any `Val` of the terminator mention slot `s`? -/
def termMentions (s : Nat) (t : Term) : Bool := scanTermVals (fun v acc => acc || valMentions s v) t false

/-! ### Slot promotion (mem2reg) -/

/-- One access to a slot: its type and whether it writes. -/
structure SlotUse where
  ty : Ty
  isStore : Bool

/-- How instruction `i` accesses slot `s`: `none` = it mentions the slot in any other
    position (disqualifying), `some uses` = every mention is the exact address operand
    `slot s 0` of one of the listed accesses. -/
def instSlotAcc (s : Nat) (i : Inst) : Option (List SlotUse) :=
  if instMentions s i then
    match i with
    | .load _ ty a => if a == .slot s 0 then some [{ ty := ty, isStore := false }] else none
    | .store ty a v =>
        if a == .slot s 0 && !(valMentions s v) then
          some [{ ty := ty, isStore := true }]
        else none
    | _ => none
  else some []

/-- A terminator mentioning slot `s` disqualifies it. -/
def termSlotOk (s : Nat) (t : Term) : Bool := !(termMentions s t)

/-- One step of the per-slot scan over the instructions of a block: `none` = disqualified,
    `some (sawStore, sawLoad, ty)` = so far only exact load/store accesses of one type. -/
def slotStep (s : Nat) : Option (Bool × Bool × Option Ty) → Inst → Option (Bool × Bool × Option Ty)
  | none, _ => none
  | some (saw, ld, ty), i =>
    match instSlotAcc s i with
    | none => none
    | some uses =>
      some (saw || uses.any (·.isStore), ld || uses.any (!·.isStore),
            uses.foldl (fun acc u =>
              match acc with
              | none => some u.ty
              | some t => if t == u.ty then some t else none) ty)

/-- Scan one block (instructions then terminator). -/
def slotBlock (s : Nat) (st : Option (Bool × Bool × Option Ty)) (b : Block) :
    Option (Bool × Bool × Option Ty) :=
  match b.insts.foldl (slotStep s) st with
  | none => none
  | some acc => if termSlotOk s b.term then some acc else none

/-- Must-availability of slot `s`'s value at every block entry: `avail_in(b) = ∧` over
    predecessors `p` of `(avail_in(p) || block p stores s)`; the entry block never has the
    value available.  Greatest fixpoint from an all-available start, fuel-bounded. -/
def slotAvailFix (fuel : Nat) (blocks : Array Block) (preds : Array (List Nat)) (s : Nat)
    (acc : Array Bool) : Array Bool :=
  match fuel with
  | 0 => acc
  | n + 1 =>
    let acc' := (List.range blocks.size).foldl (fun acc bi =>
      let avail := if bi == 0 then false
        else ((preds[bi]?).getD []).foldl (fun a p =>
          a && ((acc[p]?).getD false || (blocks[p]!.insts.any (fun i =>
            match i with
            | .store _ a _ => a == .slot s 0
            | _ => false)))) true
      acc.setIfInBounds bi avail) acc
    if acc' == acc then acc else slotAvailFix n blocks preds s acc'

/-- Is the slot's value available (stored on every path) before every load? -/
def slotAvailOk (blocks : Array Block) (preds : Array (List Nat)) : Nat → Bool := fun s =>
  let acc := slotAvailFix (blocks.size + 2) blocks preds s
    ((Array.mkArray blocks.size true).setIfInBounds 0 false)
  (blocks.toList.zip (List.range blocks.size)).all (fun p =>
    let b := p.1
    let have0 := (acc[p.2]?).getD false
    ((b.insts.foldl (fun st i =>
      match st with
      | none => none
      | some (ok, hv) =>
        match instSlotAcc s i with
        | none => none
        | some uses =>
          some (ok && uses.all (fun u => u.isStore || hv), hv || uses.any (·.isStore)))
      (some (true, have0))).getD
    (false, false)).1)

/-- Is `s` the private stack slot of an aggregate parameter? -/
def isAggParamSlot (f : Func) (s : Nat) : Bool :=
  f.params.any (fun p => match p with | .agg sl _ => sl == s | _ => false)

/-- All promotable slots with their common access type.  A slot must be accessed only as
    exact `load`/`store` of one integer type, be stored at least once (nothing to promote
    otherwise) and loaded at least once (a store-only slot gains nothing from promotion).
    Floating-point slots are never promoted: the IR does not model FP exception flags, so a
    dead store whose value comes from trapping arithmetic (e.g. `fdiv` raising FE_DIVBYZERO
    for a `volatile` result) must keep both the store and the computation feeding it. -/
def promotableSlots (f : Func) (blocks : Array Block) (preds : Array (List Nat)) :
    List (Nat × Ty) :=
  (List.range f.slots.size).filterMap (fun s =>
    if isAggParamSlot f s then none
    else
      match blocks.foldl (slotBlock s) (some (false, false, none)) with
      | some (true, true, some t) =>
          if !t.isFloat && slotAvailOk blocks preds s && f.slots[s]!.size == t.size then
            some (s, t) else none
      | _ => none)

/-- Rewrite the accesses of promoted slot `s` (common type `ty`, fresh vreg `v`). -/
def promInst (s : Nat) (ty : Ty) (v : Nat) (i : Inst) : Inst :=
  match i with
  | .load d t a => if a == .slot s 0 then .copy d ty (.reg v) else .load d t a
  | .store t a x => if a == .slot s 0 then .copy v t x else .store t a x
  | _ => i

def promBlock (s : Nat) (ty : Ty) (v : Nat) (b : Block) : Block :=
  { b with insts := b.insts.map (promInst s ty v) }

/-- Promote every promotable slot to a fresh virtual register (one per slot). -/
def promote (f : Func) : Func :=
  let preds := C23.IR.predsOf f
  (promotableSlots f f.blocks preds).foldl (fun f p =>
    let (s, ty) := p
    let v := f.numVRegs
    { f with numVRegs := f.numVRegs + 1, blocks := f.blocks.map (promBlock s ty v) }) f

/-! ### Copy propagation -/

/-- Number of definitions of every vreg (parameters count once). -/
def ssaDefCounts (f : Func) : Array Nat :=
  let pd := C23.IR.paramDefs f.numVRegs f.params
  let init : Array Nat := (List.range f.numVRegs).foldl
    (fun a r => if (pd[r]?).getD false then a.setIfInBounds r 1 else a)
    (Array.mkArray f.numVRegs 0)
  f.blocks.foldl (fun a b =>
    b.insts.foldl (fun a i =>
      (C23.IR.instDefs i).foldl (fun a p => a.setIfInBounds p.1 ((a[p.1]?).getD 0 + 1)) a) a) init

/-- First definition of every vreg when it is a `copy` (elsewhere `none`). -/
def firstCopyOf (f : Func) : Array (Option (Ty × Val)) :=
  f.blocks.foldl (fun a b =>
    b.insts.foldl (fun a i =>
      match i with
      | .copy d ty s => match a.getD d (none : Option (Ty × Val)) with
        | none => a.setIfInBounds d (some (ty, s))
        | some _ => a
      | _ => a) a) (Array.mkArray f.numVRegs (none : Option (Ty × Val)))

/-- Vregs whose register the backend clobbers when storing atomically: `atomicStore`
    lowers to `xchg mem, reg`, which leaves the OLD memory value in the value's
    register, and `atomicRMW` lowers to `xchg`/`lock xadd`, which leaves the result
    there (see `C23.CG.Atomic` and `clobberRegs` in `C23.Opt.GVN`).  A use of such a
    vreg after the atomic instruction must not be forwarded to it, so copy
    propagation keeps any copy standing between the use and the clobbered source. -/
def clobberedVals (f : Func) : Array Bool :=
  let mark : Array Bool → Inst → Array Bool := fun a i =>
    match i with
    | .atomicStore _ _ (.reg r) | .atomicRMW _ _ _ _ (.reg r) =>
      a.setIfInBounds r true
    | _ => a
  f.blocks.foldl (fun a b => b.insts.foldl mark a) (Array.mkArray f.numVRegs false)

/-- Resolve the ultimate source of the value in vreg `r` (single-def copies only;
    `none` = leave the use alone).  `clob` marks vregs whose register an atomic
    store overwrites: the chain stops there, keeping the copy that captured the
    value before the store. -/
def resolveSrc (clob : Array Bool) (counts : Array Nat)
    (firstCopy : Array (Option (Ty × Val))) : Nat → Val → Option Val
  | 0, _ => none
  | fuel + 1, v =>
    match v with
    | .reg d =>
      if (counts[d]?).getD 0 == 1 then
        match firstCopy[d]? with
        | some (some (_, src)) =>
          -- Only propagate when the source keeps the same value: a multi-def
          -- source vreg (e.g. a promoted loop variable) may be redefined
          -- between this copy and the use, so substituting it would change
          -- the value. Non-reg sources (immediates, globals, slot addresses)
          -- are pure and always safe.
          match src with
          | .reg s =>
            if clob.getD s false then some v
            else if (counts[s]?).getD 0 == 1 then resolveSrc clob counts firstCopy fuel src
            else some v
          | _ => resolveSrc clob counts firstCopy fuel src
        | _ => some v
      else some v
    | _ => some v

/-- Copy propagation: replace uses of single-def copies by their ultimate source. -/
def copyProp (f : Func) : Func :=
  let clob := clobberedVals f
  let counts := ssaDefCounts f
  let fc := firstCopyOf f
  let mv : Val → Val := fun v =>
    match resolveSrc clob counts fc (f.numVRegs + 1) v with
    | some v' => v'
    | none => v
  { f with blocks := f.blocks.map (mapBlock mv) }

/-! ### Sparse conditional constant propagation -/

/-- Lattice value of one vreg in one block's constant environment. -/
inductive CV where
  | top
  | konst (v : Int)
  | vary
deriving BEq, DecidableEq, Inhabited

/-- Meet of two lattice values (`top` = no information yet). -/
def cvMeet : CV → CV → CV
  | .top, x => x
  | x, .top => x
  | .konst a, .konst b => if a == b then .konst a else .vary
  | _, _ => .vary

/-- The constant environment of one block: one lattice value per vreg. -/
abbrev SS := Array CV

def initSS (n : Nat) : SS := Array.mkArray n .top

/-- Lattice value of a `Val` operand in environment `st`. -/
def cvOf (st : SS) : Val → CV
  | .reg r => (st[r]?).getD .top
  | .imm i => .konst i
  | _ => .vary

/-- Evaluate an integer binary operation on two known constants (`vary` when the operation
    is undefined — division by zero, signed overflow, bad shift — or a float operation). -/
def cvBin (op : BinOp) (w : Nat) (x y : CV) : CV :=
  match x, y with
  | .konst a, .konst b =>
      match Spec.evalIntBin op w (BitVec.ofInt w a) (BitVec.ofInt w b) with
      | some r => .konst r.toInt
      | none => .vary
  | _, _ => .vary

/-- Evaluate an integer comparison on two known constants (`konst 0/1`; float comparisons
    stay unknown). -/
def cvCmp (op : CmpOp) (w : Nat) (x y : CV) : CV :=
  match x, y with
  | .konst a, .konst b =>
      let xa : BitVec w := BitVec.ofInt w a
      let xb : BitVec w := BitVec.ofInt w b
      match op with
      | .eq => .konst (if xa == xb then 1 else 0)
      | .ne => .konst (if xa != xb then 1 else 0)
      | .slt => .konst (if xa.toInt < xb.toInt then 1 else 0)
      | .sle => .konst (if xa.toInt ≤ xb.toInt then 1 else 0)
      | .sgt => .konst (if xa.toInt > xb.toInt then 1 else 0)
      | .sge => .konst (if xa.toInt ≥ xb.toInt then 1 else 0)
      | .ult => .konst (if xa.toNat < xb.toNat then 1 else 0)
      | .ule => .konst (if xa.toNat ≤ xb.toNat then 1 else 0)
      | .ugt => .konst (if xa.toNat > xb.toNat then 1 else 0)
      | .uge => .konst (if xa.toNat ≥ xb.toNat then 1 else 0)
      | _ => .vary
  | _, _ => .vary

/-- Evaluate an integer unary operation on a known constant (`fneg` stays unknown). -/
def cvUn (op : UnOp) (x : CV) : CV :=
  match x, op with
  | .konst a, .neg => .konst (0 - a)
  | .konst a, .not => .konst (-a - 1)
  | _, _ => .vary

/-- Evaluate a conversion of a known constant (integer→integer only). -/
def cvConv (op : ConvOp) (fw tw : Nat) (x : CV) : CV :=
  match x with
  | .konst a =>
      let b : Nat := (BitVec.ofInt fw a).toNat
      match op with
      | .sext => .konst (BitVec.ofInt fw a).toInt
      | .zext => .konst (Int.ofNat b)
      | .trunc => .konst (BitVec.ofNat tw (b % 2 ^ tw)).toInt
      | .bitcast => .konst (BitVec.ofNat tw (b % 2 ^ tw)).toInt
      | _ => .vary
  | _ => .vary

/-- Lattice value of the vreg defined by `i` after executing it in environment `st`
    (`none` = `i` defines no trackable vreg; unknown values become `vary`, never `top`). -/
def cvDef (st : SS) (i : Inst) : Option (VReg × CV) :=
  match C23.IR.instDef i with
  | some (d, _) =>
      let v : CV :=
        match i with
        | .bin _ op t a b => cvBin op t.bits (cvOf st a) (cvOf st b)
        | .cmp _ op t a b => cvCmp op t.bits (cvOf st a) (cvOf st b)
        | .un _ op _ a => cvUn op (cvOf st a)
        | .conv _ op ft tt a => cvConv op ft.bits tt.bits (cvOf st a)
        | .copy _ _ a => cvOf st a
        | _ => .vary
      some (d, v)
  | none => none

/-- Simulate one block from environment `st`: the environment after its last instruction. -/
def cvBlock (st : SS) (b : Block) : SS :=
  b.insts.foldl (fun e i =>
    match cvDef e i with
    | some (d, v) => e.setIfInBounds d v
    | none => e) st

/-- Componentwise meet of two constant environments. -/
def ssMeet (a b : SS) : SS :=
  (List.range a.size).foldl (fun r i =>
    r.setIfInBounds i (cvMeet ((a[i]?).getD .top) ((b[i]?).getD .top))) a

/-- Target label of a `switch` on a known constant (case selection as in the interpreter:
    the first case whose pattern matches modulo the switch type's width wins). -/
def switchTarget (ty : Ty) (x : Int) (cs : List (Int × Label)) (dflt : Label) : Label :=
  let pat := (BitVec.ofInt ty.bits x).toNat
  match cs.find? (fun p => (BitVec.ofInt ty.bits p.1).toNat == pat) with
  | some p => p.2
  | none => dflt

/-- Block indices made executable by executing terminator `t` in environment `st`. -/
def termExec (st : SS) (t : Term) (l2i : Array (Option Nat)) (exec : Array Bool) :
    Array Bool :=
  let mark (e : Array Bool) (l : Label) : Array Bool :=
    match l2i.getD l none with
    | some i => e.modify i (fun _ => true)
    | none => e
  match t with
  | .jmp l => mark exec l
  | .br c tt ff =>
      match cvOf st c with
      | .konst k => mark exec (if (BitVec.ofInt 32 k).toInt == 0 then ff else tt)
      | _ => mark (mark exec tt) ff
  | .switch v ty cs d =>
      match cvOf st v with
      | .konst k => mark exec (switchTarget ty k cs d)
      | _ => cs.foldl (fun e p => mark e p.2) (mark exec d)
  | _ => exec

/-- Working state of the SCCP fixpoint: the executable blocks and the constant
    environments at every block's entry and exit. -/
structure SccpState where
  exec : Array Bool
  envs : Array SS
  outs : Array SS
deriving BEq

def sccpInit (f : Func) : SccpState :=
  let nb := f.blocks.size
  let blank := initSS f.numVRegs
  { exec := (Array.mkArray nb false).setIfInBounds 0 true,
    envs := Array.mkArray nb blank,
    outs := Array.mkArray nb blank }

/-- Environment at function entry: parameters are unknown, everything else undefined. -/
def entryEnv (f : Func) : SS :=
  f.params.foldl (fun e p =>
    match p with
    | .scalar r _ => e.setIfInBounds r .vary
    | .agg _ _ => e) (Array.mkArray f.numVRegs .top)

/-- One round: recompute the entry environments of executable blocks from their executable
    predecessors, simulate them, and mark the targets of their terminators executable. -/
def sccpRound (f : Func) (preds : Array (List Nat)) (st : SccpState) : SccpState :=
  let nb := f.blocks.size
  let l2i := C23.IR.labelToIdx f
  let envs := (List.range nb).foldl (fun es bi =>
      if !(st.exec[bi]?.getD false) then es
      else es.setIfInBounds bi
        (if bi == 0 then entryEnv f
         else (preds[bi]?.getD []).foldl (fun e p =>
           if st.exec[p]?.getD false then
             ssMeet e ((st.outs[p]?).getD (initSS f.numVRegs))
           else e) (initSS f.numVRegs))) st.envs
  (List.range nb).foldl (fun st bi =>
      if !(st.exec[bi]?.getD false) then st
      else
        let b := f.blocks[bi]!
        let env := (st.envs[bi]?).getD (initSS f.numVRegs)
        { st with
          outs := st.outs.setIfInBounds bi (cvBlock env b),
          exec := termExec env b.term l2i st.exec }) { st with envs := envs }

/-- Iterate `sccpRound` to a fixpoint (environments only become less precise, so the
    iteration is monotone; fuel-bounded). -/
def sccpFix (fuel : Nat) (f : Func) (preds : Array (List Nat)) (st : SccpState) :
    SccpState :=
  match fuel with
  | 0 => st
  | n + 1 =>
      let st' := sccpRound f preds st
      if st' == st then st else sccpFix n f preds st'

/-- Replace uses of known-constant vregs by their immediates. -/
def ssaSubstVal (st : SS) : Val → Val
  | .reg r =>
      match (st[r]? : Option CV) with
      | some (.konst k) => .imm k
      | _ => .reg r
  | v => v

/-- Rewrite one executable block: substitute known constants instruction by instruction,
    maintaining the running environment. -/
def cvRewriteBlock (b : Block) (env : SS) : Block × SS :=
  let (env', insts) :=
    b.insts.foldl (fun acc i =>
      let (e, is) := acc
      let i' := mapInst (ssaSubstVal e) i
      let e := match cvDef e i' with
        | some (d, v) => e.setIfInBounds d v
        | none => e
      (e, is.push i')) (env, (#[] : Array Inst))
  ({ b with insts := insts }, env')

/-- Rewrite the terminator of an executable block: substitute known constants and fold
    `br`/`switch` on constants into jumps. -/
def rewriteTerm (st : SS) : Term → Term
  | .br c t f =>
      match ssaSubstVal st c with
      | .imm k => .jmp (if (BitVec.ofInt 32 k).toInt == 0 then f else t)
      | c' => .br c' t f
  | .switch v ty cs d =>
      match ssaSubstVal st v with
      | .imm k => .jmp (switchTarget ty k cs d)
      | v' => .switch v' ty cs d
  | .ret v => .ret (v.map (ssaSubstVal st))
  | t => t

/-- Sparse conditional constant propagation over one function: simulate the CFG under
    per-block constant environments, then substitute the discovered constants and fold
    constant branches and switches into jumps.  Blocks that the simulation proves
    unreachable keep their original form (the CFG cleanup removes them). -/
def sccpFunc (f : Func) : Func :=
  let preds := C23.IR.predsOf f
  let st := sccpFix (2 * f.blocks.size * f.numVRegs + f.blocks.size + 4) f preds
    (sccpInit f)
  let blocks := (List.range f.blocks.size).map (fun bi =>
    if st.exec[bi]?.getD false then
      let b := f.blocks[bi]!
      let env := (st.envs[bi]?).getD (initSS f.numVRegs)
      let (b, env) := cvRewriteBlock b env
      { b with term := rewriteTerm env b.term }
    else f.blocks[bi]!)
  { f with blocks := blocks.toArray }

/-! ### Driver -/

/-- One round of the scalar pipeline: copy propagation, sparse conditional constant
    propagation, dead-code elimination. -/
def ssaRound (f : Func) : Func :=
  let f1 := sccpFunc (copyProp f)
  { f1 with blocks := (dceFix (instTotal f1.blocks.toList + 1) f1.blocks.toList).toArray }

/-- Iterate the scalar pipeline to a fixpoint (at most `fuel` rounds). -/
def ssaRounds (fuel : Nat) (f : Func) : Func :=
  match fuel with
  | 0 => f
  | n + 1 =>
      let f' := ssaRound f
      if f' == f then f else ssaRounds n f'

/-- Does the function directly call `setjmp` (or one of its standard variants)?  Locals live
    across `setjmp` must stay in memory: `longjmp` restores the register state captured at
    the matching `setjmp`, so a promoted virtual register would revert to its stale value
    after a `longjmp` into the frame. -/
def callsSetjmp (f : Func) : Bool :=
  f.blocks.any (fun b => b.insts.any (fun i =>
    match i with
    | .call _ (.global sym 0) _ _ _ =>
        sym == "setjmp" || sym == "_setjmp" || sym == "sigsetjmp" || sym == "__sigsetjmp"
    | _ => false))

/-- Scalar optimisations of one function at `-O1`: promotion of non-escaping scalar stack
    slots to virtual registers, copy propagation, sparse conditional constant propagation
    and dead-code elimination.  Functions that call `setjmp` keep every slot in memory (see
    `callsSetjmp`); the remaining passes are safe there.  The pipeline translation-validates
    the result. -/
def ssaOptimize (f : Func) : Func :=
  if callsSetjmp f then simplifyFunc (ssaRounds 3 f)
  else simplifyFunc (ssaRounds 3 (promote f))

end C23.Opt
