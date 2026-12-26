/-
  C23.Opt.Inline — function inlining at -O2 (phase 2, ELEC-500; docs/PHASE2.md §Optimisation).
  Inlines direct calls of small non-recursive functions defined in the module (static or `inline`
  functions first; never variadic callees, callees using `alloca`/`vaStart`/inline asm, or
  `noinline` functions; `alwaysInline` ones whenever possible): renumbers callee vregs, labels and
  slots, maps parameters and the return value, keeps the callee if it is still referenced or has
  external linkage. The pipeline (Opt.Pipeline) translation-validates the module with
  `IR.verifyModule`, so a bug can only make the pass a no-op, never ill-formed IR.

  OWNER: task PH2-OPT-INLINE. CONTRACT STATUS: implemented.
-/
import C23.Core.IR
import C23.IR.Verify

namespace C23.Opt
open C23.IR

/-! ## Callee selection

A callee is eligible when it is defined in the module, not `noinline`, not variadic, uses no
instruction whose effect depends on the *callee's* frame (dynamic allocation, varargs support,
inline asm, frame/return address), and is not (transitively) recursive.  `static` and `inline`
functions are preferred: they get a larger size budget than other functions; `alwaysInline`
functions have no size limit.
-/

/-- Total number of instructions of a function. -/
def instCount (f : Func) : Nat :=
  f.blocks.foldl (fun a b => a + b.insts.size) 0

/-- Instructions whose effect depends on the callee's own frame or parameter area: dynamic stack
    allocation, varargs support, inline asm, frame/return-address queries.  Inlining would move
    them into the caller's frame, so such callees are never inlined. -/
def blocksInlining (i : Inst) : Bool :=
  match i with
  | .alloca _ _ _ => true
  | .vaStart _ | .vaArg _ _ _ | .vaArgAgg _ _ _ | .vaCopy _ _ => true
  | .asm _ => true
  | .frameAddr _ _ | .retAddr _ _ => true
  | _ => false

/-- Does the function use any instruction that blocks inlining? -/
def hasFrameLikeInst (f : Func) : Bool :=
  f.blocks.any (fun b => b.insts.any blocksInlining)

/-- Size budget: `static`/`inline` callees are preferred (larger budget than other functions);
    `alwaysInline` callees are always small enough. -/
def sizeOk (g : Func) : Bool :=
  if g.alwaysInline then true
  else
    let preferred := g.isStatic || g.isInline
    instCount g ≤ (if preferred then 40 else 16) && g.blocks.size ≤ (if preferred then 8 else 4)

/-- May `g` be inlined at all (independently of the call site)?  `recursive` lists the functions
    that can reach themselves through direct calls.  Weak definitions are never inlined: a call
    through the weak symbol must keep resolving to whatever strong definition the linker picks,
    and alias targets keep their symbol (the alias refers to it by name). -/
def inlineExcluded (m : Module) (g : Func) : Bool :=
  g.isWeak || m.aliases.any (fun p => p.2 == g.name)

def inlinableCallee (m : Module) (recursive : List String) (g : Func) : Bool :=
  !g.noinline && !g.variadic && !hasFrameLikeInst g && !recursive.contains g.name &&
    !g.blocks.isEmpty && sizeOk g && !inlineExcluded m g

/-- The direct callee of a call instruction: a plain symbol address (`Val.global sym 0`). -/
def directCallee (v : Val) : Option String :=
  match v with
  | .global sym a => if a == 0 then some sym else none
  | _ => none

/-- Names directly called by `f` (duplicates kept; only used for reachability). -/
def calledNames (f : Func) : List String :=
  f.blocks.foldl (fun acc b =>
    acc ++ b.insts.toList.filterMap (fun i =>
      match i with
      | .call _ callee _ _ _ => directCallee callee
      | _ => none)) []

private def lookupAdj (adj : List (String × List String)) (k : String) : List String :=
  match adj with
  | [] => []
  | (a, ls) :: rest => if a == k then ls else lookupAdj rest k

/-- `true` when `cur` can reach `target` in the direct-call graph within `fuel` steps.  `visited`
    nodes are not revisited; a call graph with n nodes has cycles of length ≤ n. -/
def canReach (adj : List (String × List String)) :
    Nat → List String → String → String → Bool
  | 0, _, _, _ => false
  | fuel + 1, visited, target, cur =>
    (lookupAdj adj cur).any (fun c =>
      c == target || (!visited.contains c && canReach adj fuel (c :: visited) target c))

/-- Names of the functions of `m` that can reach themselves through direct calls: such functions
    are never inlined (the contract inlines non-recursive functions only). -/
def recursiveNames (m : Module) : List String :=
  let adj := m.funcs.toList.map (fun f => (f.name, calledNames f))
  m.funcs.toList.filterMap (fun f =>
    if canReach adj (m.funcs.size + 1) [f.name] f.name f.name then some f.name else none)

/-! ## Callee → caller renaming

The callee's vregs, labels and slots are renamed into fresh ranges of the caller: vreg `r` becomes
`vBase + r`, label `l` becomes `lBase + l`, slot `s` becomes `sBase + s`.  The caller's own vregs,
labels and slots are never touched.

L3-DBG2: the callee's `dbgVars` are NOT merged into the caller — the inlined body's variables
have no DWARF location in the caller's frame (their slots are renumbered by `sBase`, and the
callee's own subprogram DIE is gone), so dropping them keeps `Func.dbgVars` consistent with the
caller's final slot numbering.  The caller's own `dbgVars` are untouched: caller slots are never
renumbered by this pass.
-/

/-- Rename a `Val` from the callee's name space into the caller's. -/
def substVal (vBase sBase : Nat) (v : Val) : Val :=
  match v with
  | .reg n => .reg (vBase + n)
  | .imm x => .imm x
  | .fimm b => .fimm b
  | .global sym a => .global sym a
  | .slot s a => .slot (sBase + s) a

/-- Rename a call argument. -/
def substArg (vBase sBase : Nat) (a : Arg) : Arg :=
  match a with
  | .scalar ty v => .scalar ty (substVal vBase sBase v)
  | .agg addr info => .agg (substVal vBase sBase addr) info

/-- Rename the result destination of a call. -/
def substCallRet (vBase sBase : Nat) (r : CallRet) : CallRet :=
  match r with
  | .none => .none
  | .scalar d ty => .scalar (vBase + d) ty
  | .agg d info => .agg (substVal vBase sBase d) info

private def substAsmOperand (vBase sBase : Nat) (o : AsmOperand) : AsmOperand :=
  { o with dst := o.dst.map (fun d => vBase + d)
           val := o.val.map (substVal vBase sBase)
           addr := o.addr.map (substVal vBase sBase) }

/-- Rename every name in one instruction (labels never appear on instructions). -/
def substInst (vBase sBase : Nat) (i : Inst) : Inst :=
  let sv : Val → Val := substVal vBase sBase
  match i with
  | .bin d op ty a b => .bin (vBase + d) op ty (sv a) (sv b)
  | .un d op ty a => .un (vBase + d) op ty (sv a)
  | .cmp d op ty a b => .cmp (vBase + d) op ty (sv a) (sv b)
  | .conv d op ft tt a => .conv (vBase + d) op ft tt (sv a)
  | .copy d ty a => .copy (vBase + d) ty (sv a)
  | .load d ty a => .load (vBase + d) ty (sv a)
  | .store ty a v => .store ty (sv a) (sv v)
  | .memcpy d s n => .memcpy (sv d) (sv s) n
  | .memzero d n => .memzero (sv d) n
  | .call r c args variadic fixed =>
      .call (substCallRet vBase sBase r) (sv c) (args.map (substArg vBase sBase)) variadic fixed
  | .alloca d s a => .alloca (vBase + d) (sv s) a
  | .vaStart a => .vaStart (sv a)
  | .vaArg d ty a => .vaArg (vBase + d) ty (sv a)
  | .vaArgAgg d info a => .vaArgAgg (sv d) info (sv a)
  | .vaCopy d s => .vaCopy (sv d) (sv s)
  | .dbgLoc loc => .dbgLoc loc
  | .asm a => .asm { a with outputs := a.outputs.map (substAsmOperand vBase sBase)
                            inputs := a.inputs.map (substAsmOperand vBase sBase) }
  | .atomicLoad d ty a => .atomicLoad (vBase + d) ty (sv a)
  | .atomicStore ty a v => .atomicStore ty (sv a) (sv v)
  | .atomicRMW d op ty a v => .atomicRMW (vBase + d) op ty (sv a) (sv v)
  | .cmpxchg d ty a e ds => .cmpxchg (vBase + d) ty (sv a) (sv e) (sv ds)
  | .fence signalOnly => .fence signalOnly
  | .tlsAddr d sym a => .tlsAddr (vBase + d) sym a
  | .frameAddr d level => .frameAddr (vBase + d) level
  | .retAddr d level => .retAddr (vBase + d) level
  | .trap => .trap

/-- Rename one terminator; `lBase` offsets the callee's labels into fresh ones. -/
def substTerm (vBase sBase lBase : Nat) (t : Term) : Term :=
  let sv : Val → Val := substVal vBase sBase
  match t with
  | .ret v => .ret (v.map sv)
  | .jmp l => .jmp (lBase + l)
  | .br c t f => .br (sv c) (lBase + t) (lBase + f)
  | .switch v ty cs d =>
      .switch (sv v) ty (cs.map (fun p => (p.1, lBase + p.2))) (lBase + d)
  | .unreachable => .unreachable
/-! ## Call-site checks -/

private def zipArgs : List Arg → List Param → List (Arg × Param)
  | a :: as, p :: ps => (a, p) :: zipArgs as ps
  | _, _ => []

/-- The call's result and argument shapes must match the callee's signature exactly, otherwise
    the site is left alone (the front end guarantees this; the check keeps a mismatched site from
    being turned into ill-formed IR). -/
def siteCompatible (g : Func) (res : CallRet) (variadic : Bool) (args : List Arg) : Bool :=
  variadic == g.variadic &&
  (match res, g.ret with
    | .none, .void => true
    | .scalar _ ty, .scalar ty' => ty == ty'
    | .agg _ info, .agg info' => info == info'
    | _, _ => false) &&
  args.length == g.params.length &&
  (zipArgs args g.params).all (fun p =>
    match p.1, p.2 with
    | .scalar ty _, .scalar _ ty' => ty == ty'
    | .agg _ info, .agg _ info' => info == info'
    | _, _ => false)

/-- Bind the call's arguments to the callee's parameters.  The argument values are caller
    values and are used as-is; the destinations are the callee's parameters renamed into the
    fresh ranges: scalar parameters become copies of the argument values, aggregate parameters
    are copied into the callee's (renamed) parameter slot. -/
private def bindArgs (vBase sBase : Nat) (ps : List Param) (args : List Arg) : List Inst :=
  (zipArgs args ps).filterMap (fun p =>
    match p.1, p.2 with
    | .scalar ty v, .scalar r ty' =>
        if ty == ty' then some (.copy (vBase + r) ty v) else none
    | .agg addr info, .agg slot info' =>
        if info == info' then
          some (.memcpy (.slot (sBase + slot) 0) addr info.size)
        else none
    | _, _ => none)

/-! ## Per-function inlining engine -/

/-- Largest label value used by a terminator. -/
def termMaxLabel : Term → Nat
  | .jmp l => l
  | .br _ t f => max t f
  | .switch _ _ cs d => cs.foldl (fun a p => max a p.2) d
  | _ => 0

/-- Largest label value used by a function (block labels and branch targets).  Fresh labels for
    inlined callees start above it. -/
def maxLabelOf (f : Func) : Nat :=
  f.blocks.foldl (fun a b => max a (max b.label (termMaxLabel b.term))) 0

/-- Accumulated output of the inliner for one function: finished blocks in order, the current
    block's instructions, its label, the next fresh label, the slot array and the vreg count. -/
private structure WS where
  blocks : List Block
  pending : Array Inst
  cur : Label
  nextL : Label
  slots : Array Slot
  nvr : Nat
  /-- Instructions emitted so far (original + spliced): the inliner stops growing a function
      beyond `growthBudget` instructions — huge functions make code generation superlinear. -/
  cnt : Nat := 0

/-- One callee block, renamed into the caller's name spaces.  A `ret` becomes a jump to the
    continuation label, after copying the returned value to the call's destination. -/
private def calleeBlock (vBase sBase lBase cont : Nat) (res : CallRet) (b : Block) : Block :=
  let b' : Block :=
    { label := lBase + b.label
      insts := b.insts.map (substInst vBase sBase)
      term := substTerm vBase sBase lBase b.term }
  match b'.term with
  | .ret v =>
      let extra : Array Inst :=
        match res, v with
        | .scalar d ty, some v' => #[.copy d ty v']
        | .scalar d _, none => #[.copy d .i32 (.imm 0)]
        | .agg d info, some v' => #[.memcpy d v' info.size]
        | .agg d _, none => #[.memcpy d (.imm 0) 0]
        | _, _ => #[]
      { b' with insts := b'.insts ++ extra, term := .jmp cont }
  | t => { b' with term := t }

/-- A function stops growing beyond this many instructions: code generation is superlinear in
    function size, so unbounded inlining into one caller (e.g. a tiny helper called at dozens of
    sites) would make compilation time explode.  Sites past the budget stay calls. -/
def growthBudget : Nat := 256

/-- Emit one call site: split the current block before the call, splice in the renamed callee
    (parameters bound to the arguments, returns jumping to a fresh continuation block) and
    continue in that continuation block. -/
private def spliceCallee (m : Module) (recursive : List String) (ws : WS)
    (res : CallRet) (callee : Val) (args : List Arg) (variadic : Bool) (fixed : Nat) : WS :=
  let keep : WS := { ws with pending := ws.pending.push (.call res callee args variadic fixed), cnt := ws.cnt + 1 }
  match directCallee callee with
  | none => keep
  | some name =>
    match m.funcs.find? (fun g => g.name == name) with
    | none => keep
    | some g =>
      let grow := instCount g + args.length
      if ws.cnt + grow ≤ growthBudget && inlinableCallee m recursive g && siteCompatible g res variadic args then
        let vBase := ws.nvr
        let sBase := ws.slots.size
        let lBase := ws.nextL
        let cont := lBase + maxLabelOf g + 1
        let entryL := lBase + g.blocks[0]!.label
        let pre : Block :=
          { label := ws.cur, insts := ws.pending ++ (bindArgs vBase sBase g.params args).toArray,
            term := .jmp entryL }
        let cbs := g.blocks.toList.map (calleeBlock vBase sBase lBase cont res)
        { blocks := ws.blocks ++ (pre :: cbs)
          pending := #[]
          cur := cont
          nextL := cont + 1
          cnt := ws.cnt + grow
          slots := ws.slots ++ g.slots
          nvr := ws.nvr + g.numVRegs }
      else keep

private def stepInst (m : Module) (recursive : List String) (ws : WS) (i : Inst) : WS :=
  match i with
  | .call res callee args variadic fixed => spliceCallee m recursive ws res callee args variadic fixed
  | _ => { ws with pending := ws.pending.push i, cnt := ws.cnt + 1 }

/-- Inline the eligible direct calls of one function.  Every original block keeps its label; a
    call splits it into the part before the call (ending in a jump to the callee's entry), the
    renamed callee blocks, and a fresh continuation block holding the rest. -/
 def inlineCallsInFunc (m : Module) (recursive : List String) (f : Func) : Func :=
   let ws0 : WS :=
     { blocks := [], pending := #[], cur := 0, nextL := maxLabelOf f + 1,
       slots := f.slots, nvr := f.numVRegs, cnt := instCount f }
  let ws := f.blocks.foldl (fun ws b =>
    let ws1 : WS := { ws with cur := b.label, pending := #[] }
    let ws2 := b.insts.foldl (stepInst m recursive) ws1
    { ws2 with blocks := ws2.blocks ++ [{ label := ws2.cur, insts := ws2.pending, term := b.term }] }) ws0
  { f with blocks := ws.blocks.toArray, slots := ws.slots, numVRegs := ws.nvr }

/-! ## Keeping or dropping the callee -/

private def valIsSym (v : Val) (name : String) : Bool :=
  match v with | .global s _ => s == name | _ => false

private def termValRefs : Term → String → Bool
  | .ret (some v), n => valIsSym v n
  | .br c _ _, n => valIsSym c n
  | .switch v _ _ _ , n => valIsSym v n
  | _, _ => false

/-- Does `hay` contain `needle` as a substring?  (Inline-asm text may reference a symbol by
    name; a conservative textual check keeps such callees alive.) -/
def hasSubstr (hay needle : String) : Bool :=
  let h := hay.data
  let n := needle.data
  (List.range (h.length - n.length + 1)).any (fun i => (h.drop i).take n.length == n)

/-- Does the symbol `name` still appear anywhere in `m`?  Checks every `Val.global` of every
    instruction and terminator, inline-asm text (which may reference symbols by name), global
    initializers, aliases, externs and undefined weak references. -/
def symReferenced (m : Module) (name : String) : Bool :=
  m.funcs.any (fun f =>
    f.blocks.any (fun b =>
      b.insts.any (fun i => (instUses i).any (fun p => valIsSym p.1 name) ||
        match i with | .asm a => hasSubstr a.template name | _ => false) ||
        termValRefs b.term name)) ||
  m.globals.any (fun g =>
    (g.init.getD []).any (fun it => match it with | .addr s _ _ => s == name | _ => false)) ||
  m.externs.contains name || m.weakRefs.contains name ||
  m.aliases.any (fun p => p.1 == name || p.2 == name) ||
  m.toplevelAsm.any (fun s => hasSubstr s name)


/-- Names that were eligible inline targets and are directly called somewhere in `m`: the
    callees this pass may have (partially) inlined. -/
def inlinedTargetNames (m : Module) (recursive : List String) : List String :=
  let targets := m.funcs.toList.filter (inlinableCallee m recursive) |>.map (·.name)
  (m.funcs.toList.flatMap calledNames).filter (targets.contains ·)

/-- Drop inlined callees that have become dead: internal (`static`), not `used`, and no longer
    referenced anywhere in the module.  Externally visible callees are always kept. -/
def pruneInlined (m : Module) (names : List String) : Module :=
  { m with funcs := m.funcs.filter (fun f =>
      !(names.contains f.name && f.isStatic && !f.isUsed && !symReferenced m f.name)) }

/-- Inline direct calls of small non-recursive functions defined in the module (phase 2, -O2;
    docs/PHASE2.md §Optimisation).  The pipeline translation-validates the result with
    `IR.verifyModule`. -/
def inlineModule (m : Module) : Module :=
  let recursive := recursiveNames m
  let m1 := { m with funcs := m.funcs.map (inlineCallsInFunc m recursive) }
  pruneInlined m1 (inlinedTargetNames m recursive)

end C23.Opt
