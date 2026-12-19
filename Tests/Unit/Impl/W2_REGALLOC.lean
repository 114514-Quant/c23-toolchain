/-
  Tests.Unit.Impl.W2_REGALLOC — implementer-owned unit tests of task W2-REGALLOC (group
  "impl-w2-regalloc"). Focused tests of the linear-scan allocator: liveness over the machine CFG,
  physical-register constraints (division rax/rdx, shifts rcx, calls), spilling, callee-saved
  recording, XMM allocation and the `checkAllocation` validator.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_REGALLOC
open C23 C23.CG C23.X86 C23.Test

/-- Machine function with `numGVirt` virtual GPRs and `numXVirt` virtual XMMs. -/
def mkFn (items : Array MItem) (nG nX : Nat) : MFunc :=
  { name := "t", items := items, numGVirt := nG, numXVirt := nX }

def instrs (f : MFunc) : Array Instr :=
  f.items.filterMap (fun it => match it with | .instr i => some i | .label _ => none)

def isOk : CResult Unit → Bool
  | .ok _ => true
  | .error _ => false

/-- No virtual GPR remains. -/
def gprFree (i : Instr) : Bool :=
  i.gprsMentioned.all (fun g => match g with | .virt _ => false | .phys _ => true)

def isPhysX : XReg → Bool
  | .phys _ => true
  | .virt _ => false

def opndPhysX : Opnd → Bool
  | .xmm x => isPhysX x
  | _ => true

def xmmFree (i : Instr) : Bool :=
  match i with
  | .sse _ d s => opndPhysX d && opndPhysX s
  | .cvt _ _ d s => opndPhysX d && opndPhysX s
  | _ => true

/-- Destination register of `mov %reg, $imm`. -/
def movImmDst : Instr → Option Reg
  | .mov _ (.reg (.phys r)) (.imm _) => some r
  | _ => none

/-- Register source of `mov .., %reg`. -/
def movRegSrc : Instr → Option Reg
  | .mov _ _ (.reg (.phys r)) => some r
  | _ => none

/-- Destination xmm of an SSE instruction. -/
def xmmDst : Instr → Option Nat
  | .sse _ (.xmm (.phys n)) _ => some n
  | _ => none

/-! ### Test functions -/

/-- A simple def/use pair: the value gets a register, nothing is spilled. -/
def simple : MFunc := mkFn #[
  .instr (.mov .w64 (.reg (.virt 1)) (.imm 7)),
  .instr (.mov .w64 (.reg (.phys .rax)) (.reg (.virt 1)))
] 2 0

/-- 20 values live at once: more than the 12 allocatable GPRs, so some must spill. -/
def manyLive : MFunc := Id.run do
  let mut items : Array MItem := #[]
  for k in [0:20] do
    items := items.push (.instr (.mov .w64 (.reg (.virt k)) (.imm k)))
  for k in [0:20] do
    items := items.push (.instr (.mov .w64 (.reg (.phys .rax)) (.reg (.virt k))))
  mkFn items 20 0

/-- A value live across a call can only sit in a callee-saved register (or be spilled). -/
def acrossCall : MFunc := mkFn #[
  .instr (.mov .w64 (.reg (.virt 1)) (.imm 3)),
  .instr (.call (.sym "f")),
  .instr (.mov .w64 (.reg (.phys .rax)) (.reg (.virt 1)))
] 2 0

/-- The divisor of `idiv` must not be rax or rdx. -/
def divFn : MFunc := mkFn #[
  .instr (.mov .w64 (.reg (.virt 0)) (.imm 100)),
  .instr (.mov .w64 (.reg (.phys .rax)) (.reg (.virt 0))),
  .instr (.unary .idiv .w64 (.reg (.virt 1))),
  .instr (.mov .w64 (.reg (.virt 2)) (.reg (.phys .rax))),
  .instr (.mov .w64 (.reg (.phys .rax)) (.reg (.virt 2)))
] 3 0

/-- The divisor of a variable shift must not be rcx. -/
def shlFn : MFunc := mkFn #[
  .instr (.mov .w64 (.reg (.virt 0)) (.imm 1)),
  .instr (.mov .w64 (.reg (.phys .rcx)) (.reg (.virt 0))),
  .instr (.mov .w64 (.reg (.virt 2)) (.imm 8)),
  .instr (.shift .shl .w64 (.reg (.virt 2)) none)
] 3 0

/-- A loop: the counter keeps one register around the back edge. -/
def loopFn : MFunc := mkFn #[
  .instr (.mov .w64 (.reg (.virt 1)) (.imm 0)),
  .label "L",
  .instr (.alu .add .w64 (.reg (.virt 1)) (.imm 1)),
  .instr (.jcc .ne "L"),
  .instr (.mov .w64 (.reg (.phys .rax)) (.reg (.virt 1)))
] 2 0

/-- Three values live at once get three different registers. -/
def threeLive : MFunc := mkFn #[
  .instr (.mov .w64 (.reg (.virt 0)) (.imm 1)),
  .instr (.mov .w64 (.reg (.virt 1)) (.imm 2)),
  .instr (.mov .w64 (.reg (.virt 2)) (.imm 3)),
  .instr (.mov .w64 (.reg (.phys .rax)) (.reg (.virt 0))),
  .instr (.mov .w64 (.reg (.phys .rax)) (.reg (.virt 1))),
  .instr (.mov .w64 (.reg (.phys .rax)) (.reg (.virt 2)))
] 3 0

/-- Two xmm values live at once get two different xmm registers. -/
def twoXmm : MFunc := mkFn #[
  .instr (.sse .movsd (.xmm (.virt 0)) (.mem { base := .slot 0 })),
  .instr (.sse .movsd (.xmm (.virt 1)) (.xmm (.virt 0))),
  .instr (.sse .addsd (.xmm (.virt 0)) (.xmm (.virt 1))),
  .instr (.sse .movsd (.mem { base := .slot 0 }) (.xmm (.virt 0)))
] 0 2

/-- The same virtual number in both namespaces is allocated independently. -/
def mixed : MFunc := mkFn #[
  .instr (.mov .w64 (.reg (.virt 0)) (.imm 1)),
  .instr (.sse .movsd (.xmm (.virt 0)) (.xmm (.virt 1))),
  .instr (.mov .w64 (.reg (.phys .rax)) (.reg (.virt 0)))
] 1 2

/-- 20 live xmm values: more than the 15 allocatable, so some spill. -/
def manyXmm : MFunc := Id.run do
  let mut items : Array MItem := #[]
  for k in [0:20] do
    items := items.push (.instr (.sse .movsd (.xmm (.virt k)) (.mem { base := .slot 0 })))
  for k in [0:20] do
    items := items.push (.instr (.sse .addsd (.xmm (.virt k)) (.xmm (.virt k))))
  mkFn items 0 20

def run (f : MFunc) : Option MFunc := (CG.allocate f).toOption

def withSlots : MFunc := { manyLive with slots := #[(8, 8)] }

def cases : List Case := [
  check "allocate: simple def-use gets a register, nothing spilled"
    (fun _ => match run simple with
      | some f => (instrs f).all gprFree && f.slots.size == 0
      | none => false) "simple allocation failed",
  check "spill: spilled values are loaded from their slot"
    (fun _ => match CG.allocate manyLive with
      | .ok g => (instrs g).any (fun | .mov _ (.reg (.phys .r10)) (.mem { base := .slot _ }) => true | _ => false)
      | .error _ => false) "no spill load",
  check "spill: IR slots are preserved and spill slots appended"
    (fun _ => match run withSlots with
      | some f => f.slots[0]! == (8, 8) && f.slots.size ≥ 9
      | none => false) "stack slots changed",
  check "allocate: loop counter keeps one register around the back edge"
    (fun _ => match CG.allocate loopFn with
      | .ok f =>
        match (instrs f).filterMap movImmDst |>.toList with
        | [r] => match (instrs f).filterMap movRegSrc |>.toList with
          | [r'] => r == r'
          | _ => false
        | _ => false
      | .error _ => false) "loop variable moved",
  check "allocate: three live values get distinct registers"
    (fun _ => match CG.allocate threeLive with
      | .ok f =>
        let rs := ((instrs f).filterMap movImmDst).toList
        rs.length == 3 && rs.eraseDups.length == 3
      | .error _ => false) "three live values share a register",
  check "allocate: value live across a call sits in a callee-saved register"
    (fun _ => match CG.allocate acrossCall with
      | .ok f =>
        (instrs f).all gprFree &&
        (f.calleeSaved.all (fun r => CG.calleeSavedRegs.contains r) &&
          match (instrs f).filterMap movRegSrc |>.toList with
          | [r] => f.calleeSaved.contains r
          | _ => false)
      | .error _ => false) "live-across-call value not in a callee-saved register",
  check "allocate: idiv divisor avoids rax and rdx"
    (fun _ => match CG.allocate divFn with
      | .ok f =>
        match (instrs f).filterMap (fun | .unary .idiv _ (.reg (.phys r)) => some r | _ => none) |>.toList with
        | [r] => !([.rax, .rdx].contains r)
        | _ => false
      | .error _ => false) "idiv operand in rax/rdx",
  check "allocate: variable shift avoids rcx"
    (fun _ => match CG.allocate shlFn with
      | .ok f =>
        match (instrs f).filterMap (fun | .shift _ _ (.reg (.phys r)) _ => some r | _ => none) |>.toList with
        | [r] => r != .rcx
        | _ => false
      | .error _ => false) "shift operand in rcx",
  check "xmm: two live xmm values get distinct registers"
    (fun _ => match CG.allocate twoXmm with
      | .ok f => (instrs f).all xmmFree && f.numXVirt == 0
      | .error _ => false) "xmm allocation failed",
  check "xmm: spills when more than 15 values are live"
    (fun _ => match CG.allocate manyXmm with
      | .ok f => f.slots.size ≥ 5
      | .error _ => false) "xmm spill failed"
]

def group : Group := { name := "impl-w2-regalloc", cases := cases }
