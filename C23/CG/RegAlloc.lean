/-
  C23.CG.RegAlloc — register allocation: liveness analysis over the machine CFG (labels/jumps),
  linear-scan assignment of virtual GPRs to the allocatable registers and of virtual XMMs to
  xmm0–xmm15, respecting physical-register constraints (division rax/rdx, shifts rcx, argument
  registers around calls, caller-saved clobbers at calls), spilling to new frame slots,
  recording callee-saved registers used. Includes a checker (`checkAllocation`) that validates the
  result (no virtual registers remain; no two simultaneously live values share a register) — run
  on every compilation.

  OWNER: task W2-REGALLOC. Implemented: backward liveness fixpoint over the label/jump CFG,
  linear scan over live intervals (caller-saved pool first, callee-saved reserved for values
  live across calls and recorded in `MFunc.calleeSaved`), spilling to fresh 8-byte frame slots
  with %r10/%r11 (and xmm15) as scratch. `checkAllocation` re-derives liveness and validates
  every allocation before it leaves `allocate`.
-/
import C23.CG.Monad

namespace C23.CG
open C23.X86

/-! ### Pools and scratch registers -/

/-- Spill scratch registers: reserved for loading/storing spilled values around one instruction. -/
def scratchRegs : List Reg := [.r10, .r11]

/-- XMM registers reserved as spill scratch (not handed out by the allocator). Every spilled XMM
    operand of one instruction gets its own scratch register so that two spill loads around the
    same instruction do not overwrite each other. -/
def xmmScratchRegs : List Nat := [14, 15]

/-- Allocatable XMM registers (xmm14/xmm15 are the spill scratch pair). -/
def allocatableXMMs : List Nat := List.range 14

/-- Allocatable GPRs: every register except the stack/frame pointers and the spill scratch pair.
    Order matters: caller-saved registers come first so the callee-saved ones stay free for
    values that are live across calls (which cannot live in caller-saved registers). -/
def allocatableGPRs : List Reg :=
  [.rax, .rcx, .rdx, .rsi, .rdi, .r8, .r9, .rbx, .r12, .r13, .r14, .r15]

/-! ### Sorted-list helpers (live sets are kept sorted and duplicate-free) -/

private def insertNat (x : Nat) : List Nat → List Nat
  | [] => [x]
  | y :: ys => if x < y then x :: y :: ys else if x == y then y :: ys else y :: insertNat x ys

private def sortNat : List Nat → List Nat
  | [] => []
  | x :: xs => insertNat x (sortNat xs)

private def unionL : List Nat → List Nat → List Nat
  | [], ys => ys
  | xs, [] => xs
  | x :: xs, y :: ys =>
    if x < y then x :: unionL xs (y :: ys)
    else if x == y then x :: unionL xs ys
    else y :: unionL (x :: xs) ys

private def memberL (x : Nat) : List Nat → Bool
  | [] => false
  | y :: ys => if x == y then true else x > y && memberL x ys


private def idxOfL (x : Nat) : List Nat → Nat
  | [] => 0
  | y :: ys => if x == y then 0 else 1 + idxOfL x ys

private def diffL : List Nat → List Nat → List Nat
  | [], _ => []
  | xs, [] => xs
  | x :: xs, y :: ys =>
    if x < y then x :: diffL xs (y :: ys)
    else if x == y then diffL xs ys
    else diffL (x :: xs) ys

/-! ### XMM def/use -/

/-- XMM registers an operand mentions. -/
def opndXmms : Opnd → List XReg
  | .xmm x => [x]
  | _ => []

/-- XMM registers an instruction mentions (SSE and conversion instructions only). -/
def instrXmms : Instr → List XReg
  | .sse _ d s => opndXmms d ++ opndXmms s
  | .cvt _ _ d s => opndXmms d ++ opndXmms s
  | _ => []

/-- (defs, uses) of XMM registers; the destination of a two-address SSE operation is also
    counted as a use, which keeps the analysis conservative (longer live ranges). -/
def xmmDefUse (i : Instr) : List XReg × List XReg :=
  let xs := instrXmms i
  match i with
  | .sse _ d _ | .cvt _ _ d _ => (opndXmms d, xs)
  | _ => ([], xs)

/-! ### Per-item def/use information and the machine CFG -/

/-- Def/use of virtual registers, fixed physical-register positions and CFG successors of one
    item of the machine program. -/
structure ItemInfo where
  /-- Virtual GPRs written. -/
  gdef : List Nat := []
  /-- Virtual GPRs read. -/
  guse : List Nat := []
  /-- Virtual XMMs written. -/
  xdef : List Nat := []
  /-- Virtual XMMs read. -/
  xuse : List Nat := []
  /-- Physical GPRs read or written (implicit registers of division, shifts, syscalls, ...). -/
  fixedG : List Reg := []
  /-- Physical GPRs written by the item: kills a fixed live range of the register. -/
  fixedGKill : List Reg := []
  /-- Physical GPRs whose current value the item (or a later one) needs: starts a fixed live
      range.  An `asmDefs` marker (outputs + clobbers of an inline-asm block) only *reads*:
      the input value of a read-modify-write or pass-through output must survive the whole asm
      body, so the marker keeps its registers alive instead of killing them. -/
  fixedGGen : List Reg := []
  /-- Physical XMMs read or written. -/
  fixedX : List Nat := []
  /-- The item is a call: clobbers every caller-saved register. -/
  isCall : Bool := false
  /-- Indices of the successor items. -/
  succs : List Nat := []
  deriving Inhabited

private def virtsOf : List GPR → List Nat :=
  fun gs => gs.filterMap (fun g => match g with | .virt n => some n | _ => none)

private def physOf : List GPR → List Reg :=
  fun gs => gs.filterMap (fun g => match g with | .phys r => some r | _ => none)

private def virtXs : List XReg → List Nat :=
  fun xs => xs.filterMap (fun x => match x with | .virt n => some n | _ => none)

private def physXs : List XReg → List Nat :=
  fun xs => xs.filterMap (fun x => match x with | .phys n => some n | _ => none)

/-- Def/use and CFG information of every item of `f`. -/
def itemInfos (f : MFunc) : Array ItemInfo := Id.run do
  let items := f.items
  let n := items.size
  let mut lm : Std.HashMap String Nat := {}
  for i in [0:n] do
    if let .label l := items[i]! then lm := lm.insert l i
  let mut out : Array ItemInfo := Array.mkArray n default
  for i in [0:n] do
    let next : List Nat := if i + 1 < n then [i + 1] else []
    let info : ItemInfo :=
      match items[i]! with
      | .label _ => { succs := next }
      | .instr instr =>
        let (gd, gu) := instr.gprDefUse
        -- an `asmDefs` marker (outputs + clobbers of an inline-asm block) only *reads*: the
        -- input value of a read-modify-write or pass-through output must survive the whole
        -- asm body, so the marker keeps its registers alive instead of killing them
        let (fd, fu) : List Reg × List Reg :=
          match instr with | .asmDefs _ _ => ([], physOf gd) | _ => (physOf gd, physOf gu)
        let (xd, xu) := xmmDefUse instr
        let succs : List Nat :=
          match instr with
          | .ret => []
          | .jmp (.sym l) => (match lm.get? l with | some j => [j] | none => next)
          | .jmp _ => next                          -- indirect jump: fall through (conservative)
          -- a conditional branch has two successors: the target and the fall-through
          | .jcc _ l => (match lm.get? l with | some j => j :: next | none => next)
          | _ => next
        { gdef := sortNat (virtsOf gd), guse := sortNat (virtsOf gu)
          xdef := sortNat (virtXs xd), xuse := sortNat (virtXs xu)
          fixedG := fd ++ fu, fixedGKill := fd, fixedGGen := fu
          fixedX := physXs xd ++ physXs xu
          isCall := match instr with | .call _ => true | _ => false
          succs := succs }
    out := out.set! i info
  return out

/-! ### Live intervals -/

/-- One live interval: virtual register `v` occupies a register from item `start` to item `stop`
    (both inclusive). -/
structure Iv where
  v : Nat
  start : Nat
  stop : Nat
  deriving Repr, BEq, Inhabited

/-- Strict order of intervals by start (ties by virtual register number). -/
def ivBefore (a b : Iv) : Bool :=
  decide (a.start < b.start ∨ (a.start = b.start ∧ a.v < b.v))

/-! ### Liveness -/

/-- Backward liveness fixpoint over the machine CFG: `result[i]` is the set of virtual registers
    live immediately *before* item `i` (its uses, plus everything live after minus its defs). -/
def liveSets (infos : Array ItemInfo) (defOf useOf : ItemInfo → List Nat) : Array (List Nat) := Id.run do
  let n := infos.size
  let mut before : Array (List Nat) := Array.mkArray n []
  let mut changed := true
  for _ in [0:n + 8] do
    if !changed then break
    changed := false
    for k in [0:n] do
      let i := n - 1 - k
      let info := infos[i]!
      let mut after : List Nat := []
      for s in info.succs do
        if h : s < before.size then after := unionL after before[s]
      let nb := unionL (diffL after (defOf info)) (useOf info)
      if nb != before[i]! then
        before := before.set! i nb
        changed := true
  return before

/-- Backward liveness fixpoint over the machine CFG for the *physical* GPRs of fixed code
    (inline-asm operand registers, implicit registers of division, shifts, syscalls, ...):
    a register is live-in at an item when the item reads it, or when some path from it reads
    it before fixed code redefines it.  Byte-width repair must not clobber a register in this
    set — unlike the def-to-next-use ranges of `fixedGPRRanges` this also sees a register that
    fixed code only *reads* (an inline-asm input) between its last write and a later read. -/
private def liveSetsFixed (infos : Array ItemInfo) : Array (List Reg) := Id.run do
  let n := infos.size
  let mut before : Array (List Reg) := Array.mkArray n []
  let mut changed := true
  for _ in [0:n + 8] do
    if !changed then break
    changed := false
    for k in [0:n] do
      let i := n - 1 - k
      let info := infos[i]!
      let mut after : List Reg := []
      for s in info.succs do
        if h : s < before.size then
          for r in before[s]! do
            if !after.contains r then after := r :: after
      let mut nb : List Reg := info.fixedGGen
      for r in after do
        if !info.fixedGKill.contains r && !nb.contains r then nb := r :: nb
      if nb != before[i]! then
        before := before.set! i nb
        changed := true
  return before

/-- Live interval of every virtual register: it occupies a register from item `start` to item
    `stop` (inclusive). Virtuals with no live point are absent from the result. -/
def liveIntervals (before : Array (List Nat)) (infos : Array ItemInfo)
    (defOf : ItemInfo → List Nat) (numVirt : Nat) : List Iv := Id.run do
  let n := before.size
  let mut acc : Array (Option (Nat × Nat)) := Array.mkArray numVirt none
  for i in [0:n] do
    let rel := unionL before[i]! (defOf infos[i]!)
    for v in rel do
      if v < numVirt then
        match acc[v]! with
        | none => acc := acc.set! v (some (i, i))
        | some (s, e) => acc := acc.set! v (some (s, max e i))
  let mut out : List Iv := []
  for v in [0:numVirt] do
    if let some (s, e) := acc[v]! then
      out := { v := v, start := s, stop := e } :: out
  return out.reverse

private def insertIv (x : Iv) : List Iv → List Iv
  | [] => [x]
  | y :: ys => if ivBefore x y then x :: y :: ys else y :: insertIv x ys

/-- Sort intervals by start, stack-safely (insertion sort recurses once per element and
    overflows on functions with thousands of live ranges). -/
def sortIvsFast (ivs : List Iv) : List Iv :=
  (ivs.toArray.qsort (fun a b => ivBefore a b)).toList

/-- Linear scan over intervals sorted by start. Returns, per virtual register, `some reg` when it
    is placed in a register of `pool` and `none` when it must be spilled. A register is usable for
    an interval when no still-active interval holds it and `occupied reg i` is false for every
    item `i` the interval covers. -/
def linearScan {α : Type} [BEq α] (occupied : α → Nat → Bool) (pool : List α) (ivs : List Iv) :
    List (Nat × Option α) := Id.run do
  let mut active : List (Nat × Nat × α) := []   -- (stop, v, reg) of intervals still live
  let mut out : Array (Nat × Option α) := #[]   -- pushed in scan order, no quadratic append
  let mut posOf : Std.HashMap Nat Nat := {}     -- v -> index of its entry in `out`
  for iv in sortIvsFast ivs do
    active := active.filter (fun (stop, _, _) => iv.start ≤ stop)
    let held : List α := active.foldl (fun acc (_, _, r) => r :: acc) []
    let mut assigned : Option α := none
    for r in pool do
      if held.contains r then
        continue
      let mut busy := false
      for k in [0:iv.stop - iv.start + 1] do
        if occupied r (iv.start + k) then
          busy := true
          break
      if !busy then
        assigned := some r
        break
    match assigned with
    | some r =>
      active := (iv.stop, iv.v, r) :: active
      posOf := posOf.insert iv.v out.size
      out := out.push (iv.v, some r)
    | none =>
      -- phase-2 eviction: when every register is taken, spill the active interval that ends
      -- farthest in the future instead of this one, provided it ends strictly later (a
      -- shorter interval would not free its register for as long)
      match active.foldl (fun best p =>
          match best with
          | some (bs, _, _) => if bs < p.1 then some p else best
          | none => some p) (none : Option (Nat × Nat × α)) with
      | some (vstop, vv, vr) =>
        if vstop > iv.stop &&
            (List.range (iv.stop - iv.start + 1)).all (fun k => !occupied vr (iv.start + k)) then
          active := (iv.stop, iv.v, vr) :: (active.filter (fun (_, v, _) => v != vv))
          posOf := posOf.insert iv.v out.size
          out := out.set! (posOf.getD vv 0) (vv, none)
          out := out.push (iv.v, some vr)
        else
          posOf := posOf.insert iv.v out.size
          out := out.push (iv.v, none)
      | none =>
        posOf := posOf.insert iv.v out.size
        out := out.push (iv.v, none)
  return out.toList

/-! ### Move coalescing (phase 2) -/

/-- Transitive resolution of the coalescing map: `d` may have been renamed into `s` whose own
    defining copy was later coalesced away as well (loop phi-copies: the header copy reading
    `v3` is scanned before the latch copy defining `v3`), so follow the chain to its end.
    Fuel bounds the walk; a chain without a cycle never needs more steps than `ren.size`. -/
def coalesceFind (ren : Std.HashMap Nat Nat) : Nat → Nat → Nat
  | v, 0 => v
  | v, .succ fuel =>
    match ren.get? v with
    | some w => if w == v then v else coalesceFind ren w fuel
    | none => v

/-- Move coalescing: drop `mov` copies between two virtual GPRs whose destination is defined
    by the copy and nothing else, renaming the destination's uses to the source (self-copies
    are dropped outright).  Soundness needs two facts beyond the copy itself: the source's
    single definition must already have been scanned (a definition later in the item array is
    a loop backedge re-assignment — the header phi-copy `mov v5, v3` captures `v3`'s value at
    loop entry, while `v3`'s latch definition re-executes every iteration, so merging `v5`
    into `v3` would read the new value); the source must not be redefined afterwards, which
    its single definition guarantees; and the destination must never have been emitted before
    the copy, because mentions scanned earlier are emitted under the destination's own name
    and would dangle once the defining copy is dropped. -/
def coalesceMoves (f : MFunc) : MFunc := Id.run do
  -- number of definitions of every virtual GPR, and the index of a single definition
  let mut ndef : Std.HashMap Nat Nat := {}
  let mut defIdx : Std.HashMap Nat Nat := {}
  for i in [0:f.items.size] do
    if let .instr ins := f.items[i]! then
      for g in ins.gprDefUse.1 do
        if let .virt v := g then
          ndef := ndef.insert v (ndef.getD v 0 + 1)
          if !defIdx.contains v then defIdx := defIdx.insert v i
  let mut ren : Std.HashMap Nat Nat := {}
  let mut out : Array MItem := #[]
  -- every virtual GPR emitted so far, under the name it was emitted with: a copy whose
  -- destination was already emitted must not be coalesced, or those earlier mentions
  -- (emitted before the rename map gained the entry) would dangle once the defining
  -- copy is dropped — e.g. a loop-carried use scanned before the latch copy that
  -- re-defines its value each iteration (md5's `p += 64` / `n -= 64` increments).
  let mut mentioned : Std.HashMap Nat Nat := {}
  for idx in [0:f.items.size] do
    match f.items[idx]! with
    | .label l => out := out.push (.label l)
    | .instr i =>
      match i with
      | .mov w (.reg (.virt d)) (.reg (.virt s)) =>
        -- the source may itself have been coalesced into an earlier vreg
        let s := coalesceFind ren s (ren.size + 1)
        let d := coalesceFind ren d (ren.size + 1)
        -- the source must already hold its value when the copy executes: its single
        -- definition has to precede the copy in the item array (see the doc above)
        let sReady := match defIdx.get? s with
          | some p => p < idx
          | none => false
        if w != .w64 then
          -- a sub-width `mov` zero-extends into the destination: it is a truncating write,
          -- not a value copy, so merging the two vregs would lose the zero-extension
          -- (e.g. `mov w32 d, s` feeding a later `mov w64` use of `d`)
          mentioned := mentioned.insert d 0
          mentioned := mentioned.insert s 0
          out := out.push (.instr (.mov w (.reg (.virt d)) (.reg (.virt s))))
        else if d == s then
          pure ()                                  -- self-copy (possibly after coalescing): drop
        else if ndef.getD d 0 == 1 && ndef.getD s 0 == 1 && !ren.contains d
            && !mentioned.contains d && sReady then
          ren := ren.insert d s                    -- coalesce: the copy's value is `s`'s
          mentioned := mentioned.insert s 0         -- the dropped copy still reads `s` here
        else
          mentioned := mentioned.insert d 0
          mentioned := mentioned.insert s 0
          out := out.push (.instr (.mov w (.reg (.virt d)) (.reg (.virt s))))
      | _ =>
        let i' := i.mapG (fun g =>
          match g with
          | .virt v => .virt (coalesceFind ren v (ren.size + 1))
          | g => g)
        for v in virtsOf i'.gprsMentioned do
          mentioned := mentioned.insert v 0
        out := out.push (.instr i')
  return { f with items := out }

/-! ### Rewriting instructions -/

/-- Rewrite one instruction of the pre-allocation program into spill loads, the renamed
    instruction and the spill stores. `gprOf`/`xmmOf` map virtual registers to their assigned
    physical register; every other virtual register mentioned is spilled (loaded into the
    reserved scratch registers from its frame slot and stored back when the instruction writes
    it). -/
def rewriteInstr (i : Instr) (gprOf : Std.HashMap Nat Reg) (xmmOf : Std.HashMap Nat Nat)
    (spilledG spilledX : List Nat) (slotG slotX : Nat → Nat) :
    CResult (List Instr × Instr × List Instr) := do
  let mentionedG := virtsOf i.gprsMentioned
  let mentionedX := virtXs (instrXmms i)
  let spG := mentionedG.filter (fun v => spilledG.contains v)
  -- deterministic scratch assignment: the spilled XMM vregs of one instruction get their
  -- scratch registers in ascending vreg order (the same mapping `checkAllocation` re-derives).
  let spX := sortNat ((mentionedX.filter (fun v => spilledX.contains v)).eraseDups)
  if spG.length > scratchRegs.length then
    throw { msg := s!"register allocation: {spG.length} spilled values in one instruction" }
  if spX.length > xmmScratchRegs.length then
    throw { msg := s!"register allocation: {spX.length} spilled XMM values in one instruction" }
  for v in mentionedG do
    unless spilledG.contains v || gprOf.contains v do
      throw { msg := s!"register allocation: virtual register {v} has no home" }
  for v in mentionedX do
    unless spilledX.contains v || xmmOf.contains v do
      throw { msg := s!"register allocation: virtual XMM {v} has no home" }
  let gScratch := spG.zip scratchRegs
  let xScratch := spX.zip xmmScratchRegs
  let (_, xu) := xmmDefUse i
  let xuseV := virtXs xu
  let (xd, _) := xmmDefUse i
  let xdefV := virtXs xd
  let (gd, gu) := i.gprDefUse
  let gdefV := virtsOf gd
  let guseV := virtsOf gu
  -- spill loads before the instruction
  let mut pre : List Instr := []
  for (v, r) in gScratch do
    if guseV.contains v then
      pre := .mov .w64 (.reg (.phys r)) (.mem { base := .slot (slotG v) }) :: pre
  for (v, k) in xScratch do
    if xuseV.contains v then
      pre := .sse .movsd (.xmm (.phys k)) (.mem { base := .slot (slotX v) }) :: pre
  -- renaming
  let renG (g : GPR) : GPR :=
    match g with
    | .virt v =>
      match gScratch.lookup v with
      | some r => .phys r
      | none => match gprOf.get? v with | some r => .phys r | none => g
    | g => g
  let renX (x : XReg) : XReg :=
    match x with
    | .virt v =>
      match xScratch.lookup v with
      | some k => .phys k
      | none => match xmmOf.get? v with | some k => .phys k | none => x
    | x => x
  let i' := (i.mapX renX).mapG renG
  -- spill stores after the instruction
  let mut stores : List Instr := []
  for (v, r) in gScratch do
    if gdefV.contains v then
      stores := .mov .w64 (.mem { base := .slot (slotG v) }) (.reg (.phys r)) :: stores
  for (v, k) in xScratch do
    if xdefV.contains v then
      stores := .sse .movsd (.mem { base := .slot (slotX v) }) (.xmm (.phys k)) :: stores
  return (pre.reverse, i', stores.reverse)

/-- Fixed live ranges of physical GPRs: a physical register written by fixed code (the count
    load of a variable shift, `cdq`, a syscall, ...) stays occupied until its next fixed use or
    the end of the block, so no virtual register can be placed in it in between. -/
def fixedGPRRanges (f : MFunc) : Std.HashMap Reg (List (Nat × Nat)) := Id.run do
  let n := f.items.size
  let mut out : Std.HashMap Reg (List (Nat × Nat)) := {}
  let mut pending : List (Reg × Nat) := []
  for i in [0:n] do
    let boundary := match f.items[i]! with
      | .label _ => true
      | .instr ins => match ins with
        | .jmp _ | .jcc _ _ | .ret => true
        | _ => false
    if boundary then
      out := pending.foldl (fun acc (r, s) =>
        acc.insert r ((s, i - 1) :: acc.getD r [])) out
      pending := []
    match f.items[i]! with
    | .instr ins =>
      let (d, u) := ins.gprDefUse
      for r in physOf u do
        if let some s := pending.lookup r then
          out := out.insert r ((s, i) :: out.getD r [])
          pending := pending.filter (fun p => p.1 != r)
      for r in physOf d do
        pending := (r, i) :: pending.filter (fun p => p.1 != r)
    | .label _ => pure ()
  out := pending.foldl (fun acc (r, s) =>
    acc.insert r ((s, n - 1) :: acc.getD r [])) out
  return out

/-- A physical GPR is occupied by fixed code at item `i` when the instruction reads or writes it
    (division, shifts, syscalls, explicit physical operands), when a fixed live range of it
    covers `i` (see `fixedGPRRanges`), or when `i` is a call clobbering every caller-saved
    register. -/
def gprOccupied (infos : Array ItemInfo) (ranges : Std.HashMap Reg (List (Nat × Nat)))
    (r : Reg) (i : Nat) : Bool :=
  match infos[i]? with
  | none => false
  | some info => info.fixedG.contains r || (info.isCall && callerSaved.contains r) ||
      (ranges.getD r []).any (fun p => p.1 ≤ i && i ≤ p.2)

/-- Precomputed occupancy bitmap for the physical GPRs: `table[r][i]` says whether fixed code
    occupies register `r` at item `i` — the `fixedG` / call-clobber / `fixedGPRRanges`
    disjunction of `gprOccupied`, materialised once so the linear scan and the allocation
    checker stay linear in the number of items instead of rescanning the fixed-range lists
    per pool register and covered item. -/
def gprOccTable (infos : Array ItemInfo) (ranges : Std.HashMap Reg (List (Nat × Nat))) :
    Std.HashMap Reg (Array Bool) := Id.run do
  let n := infos.size
  let mut regs : List Reg := callerSaved
  for (r, _) in ranges.toList do
    if !regs.contains r then regs := r :: regs
  let mut out : Std.HashMap Reg (Array Bool) := {}
  for r in regs do
    let mut a : Array Bool := Array.mkArray n false
    for (s, e) in ranges.getD r [] do
      for i in [s:e + 1] do
        a := a.set! i true
    for i in [0:n] do
      if let some info := infos[i]? then
        if info.fixedG.contains r || (info.isCall && callerSaved.contains r) then
          a := a.set! i true
    out := out.insert r a
  return out

/-- A physical XMM is occupied at item `i` when the instruction reads or writes it, or when `i`
    is a call (calls clobber every XMM register). -/
def xmmOccupied (infos : Array ItemInfo) (r : Nat) (i : Nat) : Bool :=
  match infos[i]? with
  | none => false
  | some info => info.fixedX.contains r || info.isCall

/-! ### Allocation checker -/

/-- Validate a register allocation: every virtual register of `pre` has a home in `post` (a
    register of the allocatable pool or a spill slot), no virtual registers remain in `post`, no
    two simultaneously live values share a register, and no value shares a register with a fixed
    physical use of the code around it. -/
def checkAllocation (pre post : MFunc) (gprOf : Std.HashMap Nat Reg) (xmmOf : Std.HashMap Nat Nat)
    (spilledG spilledX : List Nat) (xScratch : Std.HashMap Nat Nat)
    (ranges : Std.HashMap Reg (List (Nat × Nat))) : CResult Unit :=
  -- The checks run as one monad-free `Id.run` pass that returns the first violation: a
  -- `for` loop in the `CResult` monad keeps one continuation alive per item of the
  -- machine program and exhausts the stack when compiling functions with thousands of
  -- instructions.
  Id.run do
    let err (msg : String) : Except Diag Unit :=
      Except.error { msg := s!"checkAllocation: {post.name}: {msg}" }
    -- 1. no virtual registers remain
    for it in post.items do
      match it with
      | .label _ => pure ()
      | .instr i =>
        if not (i.gprsMentioned.all (fun g => match g with | .phys _ => true | _ => false)) then
          return (err "virtual GPR remains after allocation")
        if not ((instrXmms i).all (fun x => match x with | .phys _ => true | _ => false)) then
          return (err "virtual XMM register remains after allocation")
    -- 2. every virtual register has a home
    for it in pre.items do
      match it with
      | .label _ => pure ()
      | .instr i =>
        for v in virtsOf i.gprsMentioned do
          if not (gprOf.contains v || spilledG.contains v) then
            return (err s!"virtual register {v} has no home")
        for v in (virtXs (instrXmms i)) do
          if not (xmmOf.contains v || spilledX.contains v) then
            return (err s!"v{v} (XMM) has no home")
    -- 3. homes are valid registers
    for (v, r) in gprOf.toList do
      if not (allocatableGPRs.contains r) then
        return (err s!"virtual register {v} got non-allocatable {repr r}")
    for (v, k) in xmmOf.toList do
      if not (!xmmScratchRegs.contains k) then
        return (err s!"virtual XMM {v} got xmm{k} (reserved as spill scratch)")
    -- 4. no two simultaneously live values share a register.  Scan each item once and check
    --    the pairs of values live at that item: linear in items × live-set size.  (Checking
    --    every pair of values against every item is quadratic in the number of values and
    --    made compiling large functions superlinear.)
    let infos := itemInfos pre
    let n := infos.size
    let gSets := liveSets infos (·.gdef) (·.guse)
    let xSets := liveSets infos (·.xdef) (·.xuse)
    for i in [0:n] do
      -- group the values live at this item by their home register: any register
      -- holding two of them is a conflict (first-seen vs. current)
      let gl := (gSets[i]! ++ infos[i]!.gdef).filterMap (fun v => (gprOf.get? v).map (fun r => (v, r)))
      let mut gseen : Std.HashMap Reg Nat := {}
      for (v, r) in gl do
        match gseen.get? r with
        | some u => if u != v then return (err s!"{repr r} holds two live values ({u}, {v}) at item {i}")
        | none => gseen := gseen.insert r v
      let xl := (xSets[i]! ++ infos[i]!.xdef).filterMap (fun v => (xmmOf.get? v).map (fun k => (v, k)))
      let mut xseen : Std.HashMap Nat Nat := {}
      for (v, k) in xl do
        match xseen.get? k with
        | some u => if u != v then return (err s!"xmm{k} holds two live values ({u}, {v}) at item {i}")
        | none => xseen := xseen.insert k v
    -- 5. no value shares a register with a fixed physical use around it: scan each item
    --    once and test the values live there (inverting the (value, item) loops and using
    --    the occupancy bitmap keeps this linear in items × live-set size)
    let occTable := gprOccTable infos ranges
    let occ (r : Reg) (i : Nat) : Bool := (occTable.getD r #[]).getD i false
    for i in [0:n] do
      let gl := (gSets[i]! ++ infos[i]!.gdef).filterMap (fun v => (gprOf.get? v).map (fun r => (v, r)))
      for (v, r) in gl do
        if occ r i then
          return (err s!"{repr r} clobbers live value {v} at item {i}")
      let xl := (xSets[i]! ++ infos[i]!.xdef).filterMap (fun v => (xmmOf.get? v).map (fun k => (v, k)))
      for (v, k) in xl do
        if infos[i]!.fixedX.contains k || infos[i]!.isCall then
          return (err s!"xmm{k} holds live value {v} at fixed position {i}")
    -- 6. the rewrite gave every spilled XMM operand of one instruction its own scratch register:
    -- two distinct spilled vregs mentioned by the same instruction must not share one.
    for it in pre.items do
      match it with
      | .label _ => pure ()
      | .instr instr =>
        let sp := (virtXs (instrXmms instr)).filter (fun v => spilledX.contains v)
        for u in sp do
          for v in sp do
            if u < v then
              match xScratch.get? u, xScratch.get? v with
              | some ku, some kv =>
                if ku == kv then
                  return (err s!"spilled vregs {u} and {v} share scratch xmm{ku}")
              | _, _ => pure ()
    Except.ok ()

/-! ### Allocation -/

/-! ### Byte-width reg-field repair -/

/-- Byte-width (`w8`) two-operand instructions carry one register in the ModRM `reg` field.
    spl/bpl/sil/dil (register numbers 4-7) are only encodable there with a REX prefix, which the
    encoder emits only when the r/m operand needs one itself — so a byte operation whose reg-field
    register is one of those and whose r/m side is al/cl/dl/bl or a memory operand would read or
    write ah/ch/dh/bh instead.  Returns the offending register when a rewritten (physical)
    instruction has that shape. -/
private def byteHazard (i : Instr) : Option Reg :=
  match i with
  | .alu _ .w8 (.reg (.phys d)) (.reg (.phys s)) =>
    if s.num ≥ 4 && s.num < 8 && d.num < 4 then some s else none
  | _ => none

/-- Repair a byte-width instruction with a reg-field hazard (see `byteHazard`): route the
    offending register through a byte-safe scratch register (al/cl/dl/bl) that is free at the
    instruction.  When every byte-safe register is busy, save one around the repair with
    `push`/`pop` instead of silently clobbering it.  Returns the instructions to emit before
    and after the repaired instruction. -/
private def byteRepair (i : Instr) (busy : Reg → Bool) :
    CResult (List Instr × Instr × List Instr) := do
  match i with
  | .alu op .w8 (.reg (.phys d)) (.reg (.phys s)) =>
    -- the source of the hazard is never byte-safe itself (its number is 4..7), so at most the
    -- destination is excluded here and at least three byte-safe candidates remain
    let cand := allocatableGPRs.filter (fun r => r.num < 4 && r != s && r != d)
    match cand.filter (fun r => !busy r) with
    | r :: _ =>
      pure ([.mov .w8 (.reg (.phys r)) (.reg (.phys s))],
            .alu op .w8 (.reg (.phys d)) (.reg (.phys r)), [])
    | [] =>
      match cand with
      | r :: _ =>
        pure ([.push (.reg (.phys r)), .mov .w8 (.reg (.phys r)) (.reg (.phys s))],
              .alu op .w8 (.reg (.phys d)) (.reg (.phys r)),
              [.pop (.reg (.phys r))])
      | [] => throw { msg := "register allocation: byte-width instruction needs a scratch register, none free" }
  | _ => pure ([], i, [])

private def rewriteAll (f : MFunc) (gprOf : Std.HashMap Nat Reg) (xmmOf : Std.HashMap Nat Nat)
    (spilledG spilledX : List Nat) (slotG slotX : Nat → Nat) (busyG : Reg → Nat → Bool) :
    CResult (Array MItem) :=
  -- The rewrite runs as one monad-free `Id.run` pass: a `for` loop in the `CResult`
  -- monad keeps one continuation alive per item of the machine program and exhausts
  -- the stack when compiling functions with thousands of instructions.
  Id.run do
    let mut out : Array MItem := #[]
    for idx in [0:f.items.size] do
      match f.items[idx]! with
      | .label l => out := out.push (.label l)
      | .instr i =>
        match rewriteInstr i gprOf xmmOf spilledG spilledX slotG slotX with
        | .error d => return (Except.error d)
        | .ok (pre, i', stores) =>
          -- phase 2: a copy whose two operands ended up in the same register is a no-op
          let selfMove := match i' with | .mov _ (.reg a) (.reg b) => a == b | _ => false
          if not (selfMove && pre.isEmpty && stores.isEmpty) then
            for p in pre do out := out.push (.instr p)
            if byteHazard i' |>.isSome then
              match byteRepair i' (busyG · idx) with
              | .error d => return (Except.error d)
              | .ok (fix, i'', post) =>
                for p in fix do out := out.push (.instr p)
                out := out.push (.instr i'')
                for p in post do out := out.push (.instr p)
            else
              out := out.push (.instr i')
            for p in stores do out := out.push (.instr p)
    Except.ok out

/-- Allocate physical registers for every virtual register of `f` (linear scan over live
    intervals computed from machine-level liveness), spilling the rest to fresh 8-byte frame
    slots. The result is validated by `checkAllocation` before it is returned. -/
def allocate (f : MFunc) : CResult MFunc := do
  let f := coalesceMoves f
  let infos := itemInfos f
  let gSets := liveSets infos (·.gdef) (·.guse)
  let xSets := liveSets infos (·.xdef) (·.xuse)
  let gIvs := liveIntervals gSets infos (·.gdef) f.numGVirt
  let xIvs := liveIntervals xSets infos (·.xdef) f.numXVirt
  let ranges := fixedGPRRanges f
  -- A function with over-aligned frame slots (`_Alignas(32)` and larger) needs a free
  -- callee-saved register as the realigned frame base (CG.Frame.finalize).  Reserve it here,
  -- before allocation, so the linear scan never hands it out: at -O1/-O2 the allocator can
  -- otherwise assign all five callee-saved registers and leave the frame without a base.
  -- Registers the body uses as fixed physical registers (inline asm, `cpuid`) are skipped.
  let fixedUsed (r : Reg) : Bool :=
    f.items.any (fun it => match it with
      | .instr i => let (d, u) := i.gprDefUse
                    d.contains (GPR.phys r) || u.contains (GPR.phys r)
      | _ => false)
  let reserved : Option Reg :=
    if f.slots.any (fun s => s.2 > 16) then
      (calleeSavedRegs.filter (fun r => !fixedUsed r)).head?
    else none
  let gPool : List Reg :=
    match reserved with
    | some r => allocatableGPRs.filter (fun x => x != r)
    | none => allocatableGPRs
  let occTable := gprOccTable infos ranges
  let occFast (r : Reg) (i : Nat) : Bool := (occTable.getD r #[]).getD i false
  let gAssign := linearScan occFast gPool gIvs
  let xAssign := linearScan (xmmOccupied infos) allocatableXMMs xIvs
  let spilledG := gAssign.filterMap (fun (v, a) => match a with | none => some v | some _ => none)
  let spilledX := xAssign.filterMap (fun (v, a) => match a with | none => some v | some _ => none)
  let mut gprOf : Std.HashMap Nat Reg := {}
  let mut xmmOf : Std.HashMap Nat Nat := {}
  for (v, a) in gAssign do
    if let some r := a then gprOf := gprOf.insert v r
  for (v, a) in xAssign do
    if let some k := a then xmmOf := xmmOf.insert v k
  let base := f.slots.size
  let slots := f.slots ++ Array.mkArray (spilledG.length + spilledX.length) (8, 8)
  let slotG (v : Nat) : Nat := base + idxOfL v spilledG
  let slotX (v : Nat) : Nat := base + spilledG.length + idxOfL v spilledX
  let xScratch : Std.HashMap Nat Nat :=
    Std.HashMap.ofList (sortNat spilledX.eraseDups |>.zip xmmScratchRegs)
  let gFixed := liveSetsFixed infos
  -- a physical register is busy at item `i` when it is the home of a value live there, when
  -- fixed code occupies it, or when fixed code still needs its current value (live-in in the
  -- fixed-register liveness, e.g. an inline-asm input read by a later asm-body instruction);
  -- byte-width repair must not clobber such a register
  let busyG (r : Reg) (i : Nat) : Bool :=
    (gSets[i]! ++ infos[i]!.gdef).any (fun v => match gprOf.get? v with | some hr => hr == r | none => false) ||
    gFixed[i]!.contains r ||
    occFast r i ||
    reserved.any (fun rr => rr == r)
  let items ← rewriteAll f gprOf xmmOf spilledG spilledX slotG slotX busyG
  let usedCallee := calleeSavedRegs.filter (fun r =>
    gAssign.any (fun (_, a) => match a with | some reg => reg == r | none => false))
  let result := { f with items := items, slots := slots, numGVirt := 0, numXVirt := 0,
                         calleeSaved := usedCallee }
  checkAllocation f result gprOf xmmOf spilledG spilledX xScratch ranges
  return result

end C23.CG
