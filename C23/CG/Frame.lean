/-
  C23.CG.Frame — stack frame finalisation: assign `%rbp`-relative offsets to all frame slots
  (respecting alignment, incl. 16-byte slots), rewrite `Base.slot`/`Base.incomingArgs`, emit the
  prologue (`push %rbp; mov %rsp,%rbp; sub $N,%rsp`, one `push` per callee-saved register), expand
  every `ret` into the epilogue (callee-saved `pop`s, `leave`, `ret`), keep `%rsp` 16-byte aligned
  at call sites, and emit the `-S`-friendly function header (`.globl`, `.type`, `.size`).

  Frame layout below `%rbp` (addresses grow upwards):

      %rbp-1 .. -N   frame slots (each aligned to its own alignment, 16-byte slots 16-aligned)
      %rbp-N-8k      callee-saved register save area (k registers, pushed after the `sub`)
      %rsp

  `N` covers the slots, the outgoing-argument area and the save area, and `N + 8k` is a multiple
  of 16 so that `%rsp` is 16-byte aligned at every call site.

  When a slot needs alignment beyond 16 (`_Alignas(32)` and larger), the frame is realigned like
  gcc does: the prologue additionally pushes a base register, cuts `%rsp` down with `and $-A`,
  and keeps the aligned base in that register; all slots live in a "bottom area" packed upwards
  from the base (so they inherit its alignment) and incoming parameters stay at `%rbp+16`:

      %rbp-8k        callee-saved register save area (k registers incl. the base register)
      %rbp-8k-N      %rsp after the `sub` (the `and` rounds it down to the alignment A)
      base .. base+M frame slots ("bottom area", each slot aligned to its own alignment)
      %rsp           == base (dynamic `alloca` grows further down; the epilogue re-anchors)
-/
import C23.CG.Monad
import C23.CG.Debug
import C23.Asm.Encode
import C23.Asm.Dwarf

namespace C23.CG
open C23.X86

def alignUp (n a : Nat) : Nat := if a == 0 then n else (n + a - 1) / a * a

/-- Encoded byte size of a function (long branch forms; 0 for an instruction not encodable yet). -/
def bodySize (body : Array AsmItem) : Nat :=
  body.foldl (fun n it =>
    match it with
    | .instr i => n + (match C23.Asm.encode i with | .ok e => e.bytes.size | .error _ => 0)
    | _ => n) 0

/-- Smallest power of two ≥ `n` (frame alignments are powers of two; this only guards the
    `and` mask of the realigned frame against a non-power-of-two maximum). -/
def nextPow2 (n : Nat) : Nat :=
  let cands : List Nat := [1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096]
  (cands.filter (· ≥ n)).head?.getD n

/-- Frame layout + prologue/epilogue expansion. With `dbg` (phase 2, DBG1) the prologue and
    every epilogue also carry `.cfi_*` directives (gcc -O0 style), a line row for the
    function's entry line (L3-DBG3-LINE: `entryFile` = the definition file's `.file` number)
    and, before the local-variable records, a `.file` marker so the assembler attributes the
    records to the function's own file. -/
def finalize (f : MFunc) (dbg : Bool := false) (entryLine : Nat := 0)
    (entryFile : Nat := 1)
    (dvars : Array C23.IR.DbgLocal := #[]) (tags : C23.TagTable := #[])
    (tds : List (String × C23.QType) := []) : CResult AsmProgram := do
  -- does any slot need alignment beyond what %rbp guarantees (16)?
  let maxAl := f.slots.foldl (fun m s => max m s.2) 1
  let realign := maxAl > 16
  let realignAl := nextPow2 (max maxAl 16)
  -- with realignment the frame base lives in a callee-saved register the body does not use.
  -- The register allocator reserves one up front for such frames (CG.RegAlloc.allocate), so a
  -- register is normally available even when the allocator would otherwise hand out all five.
  -- If the body fixed-uses every callee-saved register (inline asm), fall back to %rsp-relative
  -- slots — sound because such a body cannot move %rsp either (no `alloca`/VLA).  Only a body
  -- that both clobbers all five callee-saved registers and moves %rsp has no base at all.
  let rspMoved : Bool :=
    f.items.any (fun it => match it with
      | .instr i => i.gprDefUse.1.contains (GPR.phys .rsp)
      | _ => false)
  let fixedUsed (r : Reg) : Bool :=
    f.items.any (fun it => match it with
      | .instr i => let (d, u) := i.gprDefUse
                    d.contains (GPR.phys r) || u.contains (GPR.phys r)
      | _ => false)
  let baseReg : Reg ←
    if realign then
      match (calleeSavedRegs.filter (fun r => !f.calleeSaved.contains r && !fixedUsed r)).head? with
      | some r => pure r
      | none =>
        if rspMoved then
          throw { msg := s!"{f.name}: frame realignment with a body that moves %rsp and fixed-uses every callee-saved register" }
        else pure .rsp
    else pure .rbx
  let baseIsRsp := baseReg == .rsp
  let csAll := if realign && !baseIsRsp then f.calleeSaved ++ [baseReg] else f.calleeSaved
  let k := csAll.length
  -- slot offsets: without realignment each slot hangs below %rbp (packed downwards); with
  -- realignment all slots live in the bottom area above the realigned %rsp, packed upwards
  -- from it, so the whole area moves with the base register
  let mut offs : Array Nat := #[]
  let mut bottom := 0
  if realign then
    let mut acc := 0
    for (sz, al) in f.slots do
      acc := alignUp acc (max al 1)
      offs := offs.push acc
      acc := acc + sz
    bottom := acc
  else
    for (sz, al) in f.slots do
      bottom := alignUp (bottom + sz) (max al 1)
      offs := offs.push bottom
  -- the frame also holds the outgoing-argument area and the callee-saved save area (8 bytes per
  -- register); without realignment `N + 8k ≡ 0 (mod 16)` keeps %rsp aligned at call sites
  let frameSize :=
    if realign then
      -- the `and` can only move %rsp down by < realignAl, so the bottom area fits when the
      -- `sub` covers the slots plus one alignment quantum
      alignUp (bottom + f.outgoingArgs + realignAl) 16
    else
      alignUp (bottom + f.outgoingArgs + 8 * csAll.length) 16 - 8 * csAll.length
  let anchorDisp : Int :=
    if realign then -(8 * k : Int) else -(frameSize + 8 * k : Int)
  let fixMem (m : Mem) : Mem :=
    match m.base with
    | .slot n =>
      if realign then
        { m with base := .reg (GPR.phys baseReg), disp := (m.disp + (offs.getD n 0 : Int) : Int) }
      else
        { m with base := .reg (.phys .rbp), disp := (m.disp - (offs.getD n 0 : Int) : Int) }
    | .incomingArgs => { m with base := .reg (.phys .rbp), disp := m.disp + 16 }
    | _ => m
  let epilogue : Array AsmItem :=
    (if csAll.length > 0 then
      #[.instr (Instr.lea .w64 (GPR.phys .rsp) { base := .reg (GPR.phys .rbp), disp := anchorDisp })]
    else #[]) ++
    (csAll.reverse.toArray.flatMap (fun r =>
      #[AsmItem.instr (Instr.pop (Opnd.reg (GPR.phys r)))] ++
      (if dbg then #[AsmItem.instr (.cfi (.restore r))] else #[]))) ++
    #[.instr .leave] ++
    (if dbg then #[.instr (.cfi (.restore .rbp)), .instr (.cfi (.defCfa .rsp 8))] else #[]) ++
    #[.instr .ret]
  let mut body : Array AsmItem := #[]
  let mut nRet := 0
  for it in f.items do
    match it with
    | .label name => body := body.push (.label name)
    | .instr .ret =>
      -- phase DBG1: from the second epilogue on, rewind the CFA state to the post-prologue
      -- snapshot first (the first epilogue already starts from it)
      if dbg && nRet > 0 then body := body.push (.instr (.cfi .restoreState))
      body := body ++ epilogue
      nRet := nRet + 1
    | .instr i => body := body.push (.instr (i.mapMem fixMem))
  let mut out : AsmProgram := #[.section .text]
  unless f.isStatic do out := out.push (.globl f.name)
  out := out.push (.symType f.name .func)
  out := out.push (.label f.name)
  if dbg then out := out.push (.instr (.cfi .startproc))
  if dbg && entryLine > 0 then out := out.push (.instr (.dbgLoc entryFile entryLine 0))
  out := out.push (.instr (.push (.reg (.phys .rbp))))
  if dbg then
    out := out.push (.instr (.cfi (.defCfaOffset 16)))
    out := out.push (.instr (.cfi (.offset .rbp (-16))))
  out := out.push (.instr (.mov .w64 (.reg (.phys .rbp)) (.reg (.phys .rsp))))
  if dbg then out := out.push (.instr (.cfi (.defCfaRegister .rbp)))
  if realign then
    for i in [0:csAll.length] do
      let r := csAll[i]!
      out := out.push (.instr (.push (.reg (.phys r))))
      if dbg then out := out.push (.instr (.cfi (.offset r (-(24 + 8 * i : Int)))))
    if frameSize > 0 then
      out := out.push (.instr (.alu .sub .w64 (.reg (.phys .rsp)) (.imm frameSize)))
    out := out.push (.instr (.alu .and .w64 (.reg (.phys .rsp)) (.imm (-(realignAl : Int)))))
    unless baseReg == .rsp do
      out := out.push (.instr (.mov .w64 (.reg (GPR.phys baseReg)) (.reg (.phys .rsp))))
  else
    if frameSize > 0 then
      out := out.push (.instr (.alu .sub .w64 (.reg (.phys .rsp)) (.imm frameSize)))
    for i in [0:f.calleeSaved.length] do
      let r := f.calleeSaved[i]!
      out := out.push (.instr (.push (.reg (.phys r))))
      if dbg then out := out.push (.instr (.cfi (.offset r (-(frameSize + 24 + 8 * i : Int)))))
  if dbg then out := out.push (.instr (.cfi .rememberState))
  out := out ++ body
  -- L2-DBG2 (L3-DBG2): with `-g`, one location expression per named local/param — the slot
  -- offsets are final here.  Normally `%rbp`-relative (`breg 6`, negative offset); when the
  -- frame is realigned the slots hang off the base register instead.
  if dbg then
    for d in dvars do
      let loc : C23.Debug.Loc :=
        match d.slot with
        | none => C23.Debug.Loc.none
        | some s =>
          let off : Int := (offs.getD s 0 : Int)
          if realign then C23.Debug.Loc.breg (C23.Asm.dwarfRegNum baseReg) off
          else C23.Debug.Loc.breg 6 (-off)
      out := out.push (.dbgVar { name := d.name, ty := keyOfTd tags tds d.tyName d.ty, loc := loc,
                                 line := d.line, func := some f.name, isParam := d.isParam })
  if dbg then out := out.push (.instr (.cfi .endproc))
  -- end-of-function label: the assembler sizes the symbol exactly from it (after branch
  -- relaxation); the `.size` value below is the long-branch estimate used for `-S` output
  out := out.push (.label (".Lfe." ++ f.name))
  out := out.push (.symSize f.name (bodySize out))
  return out

end C23.CG
