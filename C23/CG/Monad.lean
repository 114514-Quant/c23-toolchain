/-
  C23.CG.Monad — LOCKED shared contract of the code-generator tasks (Leader-owned).
  Machine function representation (x86-64 with virtual registers and frame-slot pseudo bases),
  the instruction-selection builder monad, IR-vreg → machine-register mapping, operand
  materialisation helpers, and def/use information used by register allocation.

  Pipeline per function: ISel (`IR.Func → MFunc`, virtual regs) → RegAlloc (physical regs + spill
  slots) → Frame (prologue/epilogue, slot → %rbp offsets) → `X86.AsmProgram`.
-/
import C23.Core.IR
import C23.Core.X86
import Std.Data.HashMap

namespace C23.CG
open C23.X86

inductive MItem where
  | instr (i : Instr)
  | label (name : String)
  deriving Repr, BEq, Inhabited

structure MFunc where
  name : String
  isStatic : Bool := false
  items : Array MItem := #[]
  /-- Frame slots (size, align). Indices `0 .. irSlots-1` are the IR function's slots. -/
  slots : Array (Nat × Nat) := #[]
  /-- Virtual GPR / XMM numbers used are `< numGVirt` / `< numXVirt`. -/
  numGVirt : Nat := 0
  numXVirt : Nat := 0
  variadic : Bool := false
  /-- Callee-saved registers the body uses (set by RegAlloc; saved/restored by Frame). -/
  calleeSaved : List Reg := []
  /-- The function contains calls (Frame must keep %rsp 16-byte aligned at call sites). -/
  hasCalls : Bool := false
  /-- Bytes of outgoing stack-argument area needed at call sites (0 if pushes are used). -/
  outgoingArgs : Nat := 0
  deriving Repr, BEq, Inhabited

structure MState where
  fn : IR.Func
  module : IR.Module
  items : Array MItem := #[]
  nextG : Nat
  nextX : Nat
  slots : Array (Nat × Nat)
  /-- IR vreg → its IR type (computed before selection). -/
  vregTy : Std.HashMap Nat IR.Ty := {}
  /-- IR vreg of type f80 → its 16-byte frame slot. -/
  f80Slots : Std.HashMap Nat Nat := {}
  hasCalls : Bool := false
  deriving Inhabited

abbrev MBuilder := StateT MState (Except Diag)

def cgFail {α : Type} (msg : String) : MBuilder α := do
  throw { msg := s!"{(← get).fn.name}: {msg}" }

def emitI (i : Instr) : MBuilder Unit := modify fun s => { s with items := s.items.push (.instr i) }
def emitLabel (l : String) : MBuilder Unit := modify fun s => { s with items := s.items.push (.label l) }

def freshG : MBuilder GPR := do
  let s ← get; set { s with nextG := s.nextG + 1 }; return .virt s.nextG

def freshX : MBuilder XReg := do
  let s ← get; set { s with nextX := s.nextX + 1 }; return .virt s.nextX

def newFrameSlot (size align : Nat) : MBuilder Nat := do
  let s ← get; set { s with slots := s.slots.push (size, align) }; return s.slots.size

/-- Assembly label of IR block `l` in the current function. -/
def blockLabel (l : IR.Label) : MBuilder String := return s!".L{(← get).fn.name}.{l}"

/-- Machine register for an integer-typed IR vreg. -/
def gOf (r : IR.VReg) : GPR := .virt r
/-- Machine register for an f32/f64 IR vreg. -/
def xOf (r : IR.VReg) : XReg := .virt r

def _root_.C23.X86.Width.ofTy : IR.Ty → Width
  | .i8 => .w8 | .i16 => .w16 | .i32 => .w32 | _ => .w64

/-- Memory operand addressing IR slot `s` + `a`. -/
def slotMem (s : Nat) (a : Int) : Mem := { base := .slot s, disp := a }

/-- Integer operand for an IR value: registers and small immediates directly; addresses (globals,
    slots) and large immediates are materialised into a fresh virtual GPR. -/
def intOpnd (v : IR.Val) : MBuilder Opnd := do
  match v with
  | .reg r => return .reg (gOf r)
  | .imm i =>
    if -2147483648 ≤ i && i ≤ 2147483647 then return .imm i
    else
      let g ← freshG
      emitI (.movabs g i)
      return .reg g
  | .global s a =>
    let g ← freshG
    emitI (.lea .w64 g { base := .rip, sym := some s, disp := a })
    return .reg g
  | .slot s a =>
    let g ← freshG
    emitI (.lea .w64 g (slotMem s a))
    return .reg g
  | .fimm _ => cgFail "float immediate used as integer"

/-- Materialise an integer IR value into a (virtual) GPR. -/
def intReg (v : IR.Val) (w : Width := .w64) : MBuilder GPR := do
  match ← intOpnd v with
  | .reg g => return g
  | o =>
    let g ← freshG
    emitI (.mov w (.reg g) o)
    return g

/-- Memory operand for an address-valued IR value (folds globals and slots into the addressing mode). -/
def addrMem (v : IR.Val) : MBuilder Mem := do
  match v with
  | .global s a => return { base := .rip, sym := some s, disp := a }
  | .slot s a => return slotMem s a
  | .reg r => return { base := .reg (gOf r) }
  | .imm i => return { disp := i }
  | .fimm _ => cgFail "float immediate used as address"

/-! ### Def/use information (for register allocation and liveness). -/

def _root_.C23.X86.Mem.gprs (m : Mem) : List GPR :=
  (match m.base with | .reg r => [r] | _ => []) ++ (match m.index with | some (r, _) => [r] | none => [])

def _root_.C23.X86.Opnd.gprsUsedAsAddr : Opnd → List GPR
  | .mem m => m.gprs
  | _ => []

/-- (defs, uses) of general purpose registers, including implicit physical registers.
    `call` additionally clobbers all caller-saved registers (see `callerSaved`). -/
def _root_.C23.X86.Instr.gprDefUse : Instr → List GPR × List GPR
  | .mov _ (.reg d) s => ([d], s.gprsUsedAsAddr ++ (match s with | .reg r => [r] | _ => []))
  | .mov _ d s => ([], d.gprsUsedAsAddr ++ s.gprsUsedAsAddr ++ (match s with | .reg r => [r] | _ => []))
  | .movabs d _ => ([d], [])
  | .movzx _ _ d s | .movsx _ _ d s => ([d], s.gprsUsedAsAddr ++ (match s with | .reg r => [r] | _ => []))
  | .lea _ d m => ([d], m.gprs)
  | .alu .cmp _ a b | .test _ a b =>
    ([], a.gprsUsedAsAddr ++ b.gprsUsedAsAddr ++ (match a with | .reg r => [r] | _ => []) ++ (match b with | .reg r => [r] | _ => []))
  | .alu _ _ d s =>
    let dd := match d with | .reg r => [r] | _ => []
    (dd, dd ++ d.gprsUsedAsAddr ++ s.gprsUsedAsAddr ++ (match s with | .reg r => [r] | _ => []))
  | .imul2 _ d s => ([d], [d] ++ s.gprsUsedAsAddr ++ (match s with | .reg r => [r] | _ => []))
  | .imul3 _ d s _ => ([d], s.gprsUsedAsAddr ++ (match s with | .reg r => [r] | _ => []))
  | .unary op _ d =>
    let dd := match d with | .reg r => [r] | _ => []
    match op with
    | .mul | .imul | .div | .idiv =>
      ([.phys .rax, .phys .rdx], [.phys .rax, .phys .rdx] ++ dd ++ d.gprsUsedAsAddr)
    | _ => (dd, dd ++ d.gprsUsedAsAddr)
  | .shift _ _ d c =>
    let dd := match d with | .reg r => [r] | _ => []
    (dd, dd ++ d.gprsUsedAsAddr ++ (if c.isNone then [.phys .rcx] else []))
  | .setcc _ d => ((match d with | .reg r => [r] | _ => []), d.gprsUsedAsAddr)
  | .cmov _ _ d s => ([d], [d] ++ s.gprsUsedAsAddr ++ (match s with | .reg r => [r] | _ => []))
  | .cdq _ => ([.phys .rdx], [.phys .rax])
  | .cltq => ([.phys .rax], [.phys .rax])
  | .push s => ([], s.gprsUsedAsAddr ++ (match s with | .reg r => [r] | _ => []))
  | .pop d => ((match d with | .reg r => [r] | _ => []), d.gprsUsedAsAddr)
  | .jmp (.ind o) | .call (.ind o) => ([], o.gprsUsedAsAddr ++ (match o with | .reg r => [r] | _ => []))
  | .syscall => ([.phys .rax, .phys .rcx, .phys .r11],
                 [.phys .rax, .phys .rdi, .phys .rsi, .phys .rdx, .phys .r10, .phys .r8, .phys .r9])
  | .repMovsb => ([.phys .rdi, .phys .rsi, .phys .rcx], [.phys .rdi, .phys .rsi, .phys .rcx])
  | .repStosb => ([.phys .rdi, .phys .rcx], [.phys .rdi, .phys .rcx, .phys .rax])
  | .sse _ d s | .cvt _ _ d s =>
    ((match d with | .reg r => [r] | _ => []),
     d.gprsUsedAsAddr ++ s.gprsUsedAsAddr ++ (match s with | .reg r => [r] | _ => []))
  | .x87 op =>
    match op with
    | .fldMem _ m | .fstpMem _ m | .fildMem _ m | .fistpMem _ m | .fisttpMem _ m | .fnstcw m | .fldcw m => ([], m.gprs)
    | _ => ([], [])
  -- phase 2
  | .lock i => i.gprDefUse
  | .xchg _ d s | .xadd _ d s =>
    let dd := match d with | .reg r => [r] | _ => []
    (s :: dd, s :: dd ++ d.gprsUsedAsAddr)
  | .cmpxchg _ d s =>
    let dd := match d with | .reg r => [r] | _ => []
    (.phys .rax :: dd, [.phys .rax, s] ++ dd ++ d.gprsUsedAsAddr)
  | .bswap _ r => ([r], [r])
  | .bsf _ d s | .bsr _ d s | .popcnt _ d s =>
    ([d], s.gprsUsedAsAddr ++ (match s with | .reg r => [r] | _ => []))
  | .cpuid => ([.phys .rax, .phys .rbx, .phys .rcx, .phys .rdx], [.phys .rax, .phys .rcx])
  | .rdtsc => ([.phys .rax, .phys .rdx], [])
  | .asmUses gs _ => ([], gs.map GPR.phys)
  | .asmDefs gs _ => (gs.map GPR.phys, [])
  | _ => ([], [])

/-- Caller-saved (clobbered by calls) GPRs in the System V ABI. -/
def callerSaved : List Reg := [.rax, .rcx, .rdx, .rsi, .rdi, .r8, .r9, .r10, .r11]
def calleeSavedRegs : List Reg := [.rbx, .r12, .r13, .r14, .r15]
def intArgRegs : List Reg := [.rdi, .rsi, .rdx, .rcx, .r8, .r9]

end C23.CG

namespace C23.CG
open C23.X86

/-! ### Register-renaming traversals (used by RegAlloc and Frame). -/

def _root_.C23.X86.Mem.mapG (f : GPR → GPR) (m : Mem) : Mem :=
  { m with base := (match m.base with | .reg r => .reg (f r) | b => b),
           index := m.index.map (fun (r, s) => (f r, s)) }

def _root_.C23.X86.Opnd.mapG (f : GPR → GPR) : Opnd → Opnd
  | .reg r => .reg (f r)
  | .mem m => .mem (m.mapG f)
  | o => o

def _root_.C23.X86.Opnd.mapX (f : XReg → XReg) : Opnd → Opnd
  | .xmm x => .xmm (f x)
  | o => o

def _root_.C23.X86.Opnd.mapMem (f : Mem → Mem) : Opnd → Opnd
  | .mem m => .mem (f m)
  | o => o

def _root_.C23.X86.X87Op.mapMem (f : Mem → Mem) : X87Op → X87Op
  | .fldMem b m => .fldMem b (f m)
  | .fstpMem b m => .fstpMem b (f m)
  | .fildMem b m => .fildMem b (f m)
  | .fistpMem b m => .fistpMem b (f m)
  | .fisttpMem b m => .fisttpMem b (f m)
  | .fnstcw m => .fnstcw (f m)
  | .fldcw m => .fldcw (f m)
  | o => o

def _root_.C23.X86.Target.mapOpnd (f : Opnd → Opnd) : Target → Target
  | .ind o => .ind (f o)
  | t => t

/-- Apply `fo` to every operand and `fm` to every memory operand (x87, lea) of an instruction;
    `fg` renames GPRs appearing as direct register fields (dst of lea/movzx/...). -/
def _root_.C23.X86.Instr.mapParts (fo : Opnd → Opnd) (fm : Mem → Mem) (fg : GPR → GPR) : Instr → Instr
  | .mov w d s => .mov w (fo d) (fo s)
  | .movabs d i => .movabs (fg d) i
  | .movzx dw sw d s => .movzx dw sw (fg d) (fo s)
  | .movsx dw sw d s => .movsx dw sw (fg d) (fo s)
  | .lea w d m => .lea w (fg d) (fm m)
  | .alu op w d s => .alu op w (fo d) (fo s)
  | .test w a b => .test w (fo a) (fo b)
  | .imul2 w d s => .imul2 w (fg d) (fo s)
  | .imul3 w d s i => .imul3 w (fg d) (fo s) i
  | .unary op w d => .unary op w (fo d)
  | .shift op w d c => .shift op w (fo d) c
  | .setcc c d => .setcc c (fo d)
  | .cmov c w d s => .cmov c w (fg d) (fo s)
  | .push s => .push (fo s)
  | .pop d => .pop (fo d)
  | .jmp t => .jmp (t.mapOpnd fo)
  | .call t => .call (t.mapOpnd fo)
  | .sse op d s => .sse op (fo d) (fo s)
  | .cvt op w d s => .cvt op w (fo d) (fo s)
  | .x87 op => .x87 (op.mapMem fm)
  -- phase 2
  | .lock i => .lock (i.mapParts fo fm fg)
  | .xchg w d s => .xchg w (fo d) (fg s)
  | .xadd w d s => .xadd w (fo d) (fg s)
  | .cmpxchg w d s => .cmpxchg w (fo d) (fg s)
  | .bswap w r => .bswap w (fg r)
  | .bsf w d s => .bsf w (fg d) (fo s)
  | .bsr w d s => .bsr w (fg d) (fo s)
  | .popcnt w d s => .popcnt w (fg d) (fo s)
  | i => i

def _root_.C23.X86.Instr.mapG (f : GPR → GPR) (i : Instr) : Instr :=
  i.mapParts (Opnd.mapG f) (Mem.mapG f) f

def _root_.C23.X86.Instr.mapX (f : XReg → XReg) (i : Instr) : Instr :=
  i.mapParts (Opnd.mapX f) id id

def _root_.C23.X86.Instr.mapMem (f : Mem → Mem) (i : Instr) : Instr :=
  i.mapParts (Opnd.mapMem f) f id

def _root_.C23.X86.Opnd.gprsAll : Opnd → List GPR
  | .reg r => [r]
  | .mem m => m.gprs
  | _ => []

/-- All GPRs mentioned by an instruction (explicit operands only), in order, with duplicates. -/
def _root_.C23.X86.Instr.gprsMentioned : Instr → List GPR
  | .mov _ d s => d.gprsAll ++ s.gprsAll
  | .movabs d _ => [d]
  | .movzx _ _ d s | .movsx _ _ d s => d :: s.gprsAll
  | .lea _ d m => d :: m.gprs
  | .alu _ _ d s | .test _ d s => d.gprsAll ++ s.gprsAll
  | .imul2 _ d s => d :: s.gprsAll
  | .imul3 _ d s _ => d :: s.gprsAll
  | .unary _ _ d | .shift _ _ d _ | .setcc _ d | .push d | .pop d => d.gprsAll
  | .cmov _ _ d s => d :: s.gprsAll
  | .jmp (.ind o) | .call (.ind o) => o.gprsAll
  | .sse _ d s | .cvt _ _ d s => d.gprsAll ++ s.gprsAll
  | .x87 op => (match op with
      | .fldMem _ m | .fstpMem _ m | .fildMem _ m | .fistpMem _ m | .fisttpMem _ m | .fnstcw m | .fldcw m => m.gprs
      | _ => [])
  -- phase 2
  | .lock i => i.gprsMentioned
  | .xchg _ d s | .xadd _ d s | .cmpxchg _ d s => d.gprsAll ++ [s]
  | .bswap _ r => [r]
  | .bsf _ d s | .bsr _ d s | .popcnt _ d s => d :: s.gprsAll
  | _ => []

end C23.CG
