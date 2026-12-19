/-
  C23.CG.Pic — position-independent code generation for `-fPIC`/`-fpic` (task PH2-P3-PIC).
  Rewrites a selected machine function so that every reference to a *preemptible* symbol goes
  through the GOT / PLT, while static symbols and `.L` labels keep direct `%rip`-relative
  addressing (GCC-compatible interposition rules):

  * data / function addresses: `lea d, sym+off(%rip)` becomes `movq sym@GOTPCREL(%rip), d`
    (plus `add d, $off` when `off ≠ 0`); memory operands based on `%rip` or absolute switch to
    a GOT-loaded base register;
  * calls to preemptible functions become `call f@PLT` (the assembler emits R_X86_64_PLT32,
    so `ld.lld -shared -z text` never sees a text relocation); a tail `jmp` to a preemptible
    function goes through the GOT slot (`movq f@GOTPCREL(%rip), %g` + `jmp *%g`), because a
    plain `jmp` keeps its PC32 relocation;
  * TLS addresses switch from local-exec to initial-exec: the `%fs:0` load stays, and
    `lea sym@tpoff(tp)` becomes `movq sym@gottpoff(%rip), g` + `lea d, [tp + g*1 + off]`.
-/
import C23.CG.Monad

namespace C23.CG
open C23.X86

/-- Names defined `static` in this TU (static globals and static functions): never preemptible. -/
def picStaticNames (m : IR.Module) : List String :=
  (m.globals.filter (·.isStatic) |>.toList.map (·.name)) ++
  (m.funcs.filter (·.isStatic) |>.toList.map (·.name))

/-- Is `s` preemptible (may be interposed at load time, so it must be accessed through the
    GOT or PLT)?  Local labels (`.L…`) and TU-static symbols are not; non-static globals
    defined in this TU, externs and weak symbols are. -/
def picPreemptible (statics : List String) (s : String) : Bool :=
  !s.startsWith ".L" && !(statics.contains s)

/-- Rewrite state: the output items and the fresh-virtual-GPR counter. -/
structure PicState where
  out : Array MItem := #[]
  nextG : Nat := 0

abbrev PicM := StateT PicState Id

/-- Allocate a fresh virtual GPR (numbered from the function's `numGVirt`). -/
def picFreshG : PicM GPR := do
  let st ← get
  set { st with nextG := st.nextG + 1 }
  return .virt st.nextG

/-- Emit one instruction before the instruction currently being rewritten. -/
def picEmit (i : Instr) : PicM Unit :=
  modify fun st => { st with out := st.out.push (.instr i) }

/-- Load the address of `s` from the GOT into a fresh register
    (`movq s@GOTPCREL(%rip), %g`, or `movq s@gottpoff(%rip), %g` for TLS). -/
def picGOTLoad (mod : SymMod) (s : String) : PicM GPR := do
  let g ← picFreshG
  picEmit (.mov .w64 (.reg g) (.mem { base := .rip, sym := some s, symMod := mod }))
  return g

/-- Load the address of `s` from the GOT into an existing register `d`. -/
def picGOTLoadInto (mod : SymMod) (s : String) (d : GPR) : PicM Unit :=
  picEmit (.mov .w64 (.reg d) (.mem { base := .rip, sym := some s, symMod := mod }))

/-- Rewrite a memory operand: a direct reference to a preemptible symbol (`sym(%rip)` or
    absolute `sym`) becomes a base register holding the symbol's GOT-loaded address. -/
def picMem (pre : String → Bool) (m : Mem) : PicM Mem := do
  match m.sym, m.base with
  | some s, .none | some s, .rip =>
      if m.symMod == .none && pre s then
        let g ← picGOTLoad .gotpcrel s
        return { m with base := .reg g, sym := none }
      else
        return m
  | _, _ => return m

def picOpnd (pre : String → Bool) : Opnd → PicM Opnd
  | .mem m => return .mem (← picMem pre m)
  | o => return o

def picTarget (pre : String → Bool) : Target → PicM Target
  | .sym s => return .sym (if pre s then s ++ "@PLT" else s)
  | .ind o => return .ind (← picOpnd pre o)

/-- Rewrite every memory operand of an instruction (the generic case). -/
partial def picInstrG (pre : String → Bool) : Instr → PicM Instr
  | .mov w d s => return .mov w (← picOpnd pre d) (← picOpnd pre s)
  | .alu op w d s => return .alu op w (← picOpnd pre d) (← picOpnd pre s)
  | .test w a b => return .test w (← picOpnd pre a) (← picOpnd pre b)
  | .unary op w d => return .unary op w (← picOpnd pre d)
  | .shift op w d c => return .shift op w (← picOpnd pre d) c
  | .setcc c d => return .setcc c (← picOpnd pre d)
  | .push s => return .push (← picOpnd pre s)
  | .pop d => return .pop (← picOpnd pre d)
  | .cmov c w d s => return .cmov c w d (← picOpnd pre s)
  | .imul2 w d s => return .imul2 w d (← picOpnd pre s)
  | .imul3 w d s k => return .imul3 w d (← picOpnd pre s) k
  | .movzx dw sw d s => return .movzx dw sw d (← picOpnd pre s)
  | .movsx dw sw d s => return .movsx dw sw d (← picOpnd pre s)
  | .xchg w d s => return .xchg w (← picOpnd pre d) s
  | .xadd w d s => return .xadd w (← picOpnd pre d) s
  | .cmpxchg w d s => return .cmpxchg w (← picOpnd pre d) s
  | .bsf w d s => return .bsf w d (← picOpnd pre s)
  | .bsr w d s => return .bsr w d (← picOpnd pre s)
  | .popcnt w d s => return .popcnt w d (← picOpnd pre s)
  | .lock i => return .lock (← picInstrG pre i)
  | i => return i

/-- Rewrite one instruction; returns the replacement instructions (any GOT loads are emitted
    into the state before them). -/
partial def picInstr (pre : String → Bool) : Instr → PicM (Array Instr) := fun i => do
  match i with
  | .lea w d m =>
      -- TLS: `lea sym@tpoff(tp)` → GOT load of the tpoff value + indexed lea (initial-exec)
      if m.seg.isNone && m.symMod == .tpoff then
        match m.sym, m.base with
        | some x, .reg tp =>
            let g ← picGOTLoad .gottpoff x
            return #[Instr.lea .w64 d { base := .reg tp, index := some (g, 1), disp := m.disp }]
        | _, _ => return #[.lea w d m]
      else
        match m.sym, m.base with
        | some s, .rip =>
            if m.symMod == .none && pre s then
              if m.index.isNone then
                -- `lea d, s+off(%rip)` → `movq s@GOTPCREL(%rip), d` [+ `add d, $off`]
                picGOTLoadInto .gotpcrel s d
                return (if m.disp != 0 then #[.alu .add w (.reg d) (.imm m.disp)] else #[])
              else
                let g ← picGOTLoad .gotpcrel s
                return #[.lea w d { base := .reg g, index := m.index, disp := m.disp }]
            else
              return #[.lea w d m]
        | _, _ =>
            let m ← picMem pre m
            return #[.lea w d m]
  | .call t => return #[.call (← picTarget pre t)]
  | .jmp t =>
      -- a tail call to a preemptible function cannot be `jmp f@PLT`: the parser strips the
      -- `@PLT` suffix and a `jmp` (E9) keeps its PC32 relocation, which `ld.lld -shared -z text`
      -- rejects as a text relocation — so jump through the GOT slot instead
      match t with
      | .sym s =>
          if pre s then do
            let g ← picGOTLoad .gotpcrel s
            return #[.jmp (Target.ind (.reg g))]
          else
            return #[.jmp t]
      | _ => return #[.jmp (← picTarget pre t)]
  | i =>
      let j ← picInstrG pre i
      return #[j]

/-- Rewrite one program item. -/
partial def picItem (pre : String → Bool) : MItem → PicM Unit
  | .label l => modify fun st => { st with out := st.out.push (.label l) }
  | .instr i => do
      let js ← picInstr pre i
      modify fun st => { st with out := st.out ++ js.map MItem.instr }

/-- Rewrite a whole selected function for PIC (`mf.numGVirt` grows for the fresh GOT-load
    registers). -/
def picRewrite (m : IR.Module) (mf : MFunc) : MFunc :=
  let pre := picPreemptible (picStaticNames m)
  let step : PicM Unit := do
    for it in mf.items do
      picItem pre it
  let st := StateT.run step { nextG := mf.numGVirt : PicState }
  { mf with items := st.2.out, numGVirt := st.2.nextG }

end C23.CG
