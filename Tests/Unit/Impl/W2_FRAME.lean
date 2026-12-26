/-
  Tests.Unit.Impl.W2_FRAME — implementer-owned unit tests of task W2-FRAME (group "impl-w2-frame").
  Focused checks of the frame finalisation contract beyond the Wave-1 `frame:` vectors: callee-saved
  save/restore, call-site stack alignment, slot layout, `incomingArgs` and the `.size` directive.
  Every case must pass.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_FRAME
open C23 C23.X86 C23.Test

/-! ### Helpers -/

/-- Finalise a hand-built (post-register-allocation) machine function. -/
def fin (f : CG.MFunc) : Option AsmProgram := (CG.finalize f).toOption

/-- Machine instructions of the finalised program (empty when finalisation failed). -/
def finI (f : CG.MFunc) : Array X86.Instr :=
  match fin f with
  | none => #[]
  | some p => p.filterMap (fun | .instr i => some i | _ => none)

/-- Number of instructions matching `p`. -/
def countI (p : X86.Instr → Bool) (f : CG.MFunc) : Nat := (finI f).filter p |>.size

/-- `sub $N, %rsp` amounts of the finalised program. -/
def subAmts (f : CG.MFunc) : List Int :=
  (finI f).toList.filterMap (fun | .alu .sub .w64 (.reg (.phys .rsp)) (.imm n) => some n | _ => none)

/-- Memory operands read by `mov` instructions of the finalised program, in order. -/
def movMems (f : CG.MFunc) : List Mem :=
  (finI f).toList.filterMap (fun | .mov _ _ (.mem m) => some m | _ => none)

/-- Build a machine function `t` (public, non-variadic) from slots, callee-saved set and body. -/
def mkFun (slots : Array (Nat × Nat)) (cs : List Reg) (items : Array CG.MItem) : CG.MFunc :=
  { name := "t", items := items, slots := slots, calleeSaved := cs }

/-- Body: `mov $1, %eax; ret` (the expanded epilogue adds 1 + 1 encoded bytes). -/
def movRet : Array CG.MItem := #[.instr (.mov .w32 (.reg (.phys .rax)) (.imm 1)), .instr .ret]

/-- The finalised instruction sequence ends with `suffix`. -/
def endsWith (f : CG.MFunc) (suffix : List X86.Instr) : Bool :=
  let is := (finI f).toList
  is.length ≥ suffix.length && is.drop (is.length - suffix.length) == suffix

/-- `mov %rbx, %rax` reading frame slot `n` (with addend `a`). -/
def loadSlot (n a : Nat) : CG.MItem :=
  .instr (.mov .w64 (.reg (.phys .rax)) (.mem { base := .slot n, disp := a }))

/-- Over-aligned frame slots plus six values live across a call: without a reservation the
    allocator hands out all five callee-saved registers and finalisation (which needs a free
    one as the realigned base) fails. -/
def alignPressure : CG.MFunc := Id.run do
  let mut items : Array CG.MItem := #[]
  for k in [0:6] do
    items := items.push (.instr (.mov .w64 (.reg (.virt k)) (.imm k)))
  items := items.push (.instr (.call (.sym "f")))
  for k in [0:6] do
    items := items.push (.instr (.mov .w64 (.reg (.phys .rax)) (.reg (.virt k))))
  let f := mkFun #[(32, 32)] [] items
  pure { f with numGVirt := 6 }

/-! ### Cases -/

def cases : List Case := [
  -- callee-saved save/restore
  check "frame impl: callee-saved registers are pushed once each" (fun _ =>
    let f := mkFun #[] [.rbx, .r12] movRet
    countI (fun | .push (.reg (.phys .rbx)) => true | _ => false) f == 1 &&
    countI (fun | .push (.reg (.phys .r12)) => true | _ => false) f == 1 &&
    countI (fun | .push (.reg (.phys .r15)) => true | _ => false) f == 0) "push counts wrong",
  check "frame impl: callee-saved pushes follow the stack allocation" (fun _ =>
    -- the save area lives below the slot area, so the `sub` must precede the register pushes
    let is := finI (mkFun #[(8, 8)] [.rbx, .r12] movRet)
    let iSub := is.findIdx? (fun | .alu .sub .w64 (.reg (.phys .rsp)) (.imm 16) => true | _ => false)
    let iPush := is.findIdx? (fun | .push (.reg (.phys .rbx)) => true | _ => false)
    iSub.isSome && iPush.isSome && iSub.getD 0 < iPush.getD 0) "push before sub",
  check "frame impl: callee-saved registers are popped in reverse order" (fun _ =>
    endsWith (mkFun #[] [.rbx, .r12] movRet)
      [.pop (.reg (.phys .r12)), .pop (.reg (.phys .rbx)), .leave, .ret]) "epilogue pops wrong",
  check "frame impl: one epilogue per ret" (fun _ =>
    let f := mkFun #[] [.rbx] #[.instr .ret, .label "x", .instr .ret]
    countI (fun | .leave => true | _ => false) f == 2 &&
    countI (fun | .ret => true | _ => false) f == 2 &&
    countI (fun | .pop (.reg (.phys .rbx)) => true | _ => false) f == 2) "epilogue count wrong",
  -- call-site alignment: N + 8k ≡ 0 (mod 16), N covers slots + outgoing arguments
  check "frame impl: frame size covers slots, save area and outgoing args" (fun _ =>
    let cfgs : List (Array (Nat × Nat) × List Reg × Nat × Nat) :=
      [(#[(8, 8)], [.rbx], 0, 8),
       (#[(16, 16)], [.rbx], 0, 24),
       (#[], [], 32, 32),
       (#[(8, 8), (8, 8)], [.rbx, .r12], 0, 16)]
    cfgs.all (fun (ss, cs, out, n) =>
      let f : CG.MFunc :=
        { name := "t", items := movRet, slots := ss, calleeSaved := cs, outgoingArgs := out }
      subAmts f == [(n : Int)] && (n + 8 * cs.length) % 16 == 0 &&
        n ≥ ss.foldl (fun a (s, _) => a + s) 0 + out)) "unexpected sub",
  check "frame impl: empty frame emits no stack adjustment" (fun _ =>
    subAmts (mkFun #[] [] movRet) == [] && subAmts (mkFun #[] [] #[.instr .ret]) == [])
    "unexpected sub",
  -- slot layout
  check "frame impl: slot displacements are negative rbp offsets" (fun _ =>
    movMems (mkFun #[(8, 8)] [] #[loadSlot 0 0, .instr .ret]) ==
      [{ base := .reg (.phys .rbp), disp := -8 }]) "slot 0 not at -8(%rbp)",
  check "frame impl: slot displacement keeps the IR addend" (fun _ =>
    movMems (mkFun #[(8, 8)] [] #[loadSlot 0 4, .instr .ret]) ==
      [{ base := .reg (.phys .rbp), disp := -4 }]) "addend lost",
  check "frame impl: 16-byte slots stay 16-aligned with callee-saved registers" (fun _ =>
    movMems (mkFun #[(16, 16)] [.rbx] #[loadSlot 0 0, .instr .ret]) ==
      [{ base := .reg (.phys .rbp), disp := -16 }]) "16-byte slot misaligned",
  check "frame impl: mixed slot alignments chain correctly" (fun _ =>
    -- offsets 1, 8, 32 for (1,1), (4,4), (16,16)
    movMems (mkFun #[(1, 1), (4, 4), (16, 16)] [] #[loadSlot 0 0, loadSlot 1 0, loadSlot 2 0, .instr .ret]) ==
      [{ base := .reg (.phys .rbp), disp := -1 },
       { base := .reg (.phys .rbp), disp := -8 },
       { base := .reg (.phys .rbp), disp := -32 }]) "slot chain wrong",
  -- incoming arguments
  check "frame impl: incoming stack arguments are addressed above %rbp" (fun _ =>
    movMems (mkFun #[] [] #[.instr (.mov .w64 (.reg (.phys .rax))
      (.mem { base := .incomingArgs, disp := 8 })), .instr .ret]) ==
      [{ base := .reg (.phys .rbp), disp := 24 }]) "incomingArgs not at 16(%rbp)",
  -- .size
  check "frame impl: .size directive carries the encoded function size" (fun _ =>
    match fin (mkFun #[] [] movRet) with
    | some p => p.any (fun | .symSize "t" 11 => true | _ => false)
    | none => false) "symSize wrong",
  check "frame impl: .size directive closes the function" (fun _ =>
    match fin (mkFun #[] [] movRet) with
    | some p => p.back? == some (.symSize "t" 11)
    | none => false) "symSize not last",
  check "frame impl: minimal function finalises exactly as specified" (fun _ =>
    fin (mkFun #[] [] movRet) == some #[
      .section .text, .globl "t", .symType "t" .func, .label "t",
      .instr (.push (.reg (.phys .rbp))),
      .instr (.mov .w64 (.reg (.phys .rbp)) (.reg (.phys .rsp))),
      .instr (.mov .w32 (.reg (.phys .rax)) (.imm 1)),
      .instr .leave, .instr .ret,
      .label ".Lfe.t",
      .symSize "t" 11]) "program mismatch",
  -- frame realignment for slots with alignment > 16 (_Alignas(32)/_Alignas(64))
  check "frame impl: over-aligned slots realign the frame" (fun _ =>
    let f := mkFun #[(32, 32)] [] movRet
    countI (fun | .alu .and .w64 (.reg (.phys .rsp)) (.imm v) => v == -32 | _ => false) f == 1 &&
    countI (fun | .mov .w64 (.reg (.phys .rbx)) (.reg (.phys .rsp)) => true | _ => false) f == 1) "no realignment",
  check "frame impl: the base register skips used callee-saved registers" (fun _ =>
    let f := mkFun #[(64, 64)] [.rbx] movRet
    countI (fun | .mov .w64 (.reg (.phys .r12)) (.reg (.phys .rsp)) => true | _ => false) f == 1 &&
    countI (fun | .push (.reg (.phys .rbx)) => true | _ => false) f == 1 &&
    countI (fun | .push (.reg (.phys .r12)) => true | _ => false) f == 1) "base register clash",
  check "frame impl: realigned slots are packed upwards from the base" (fun _ =>
    -- offsets 0, 4, 32 for (1,1), (4,4), (32,32)
    movMems (mkFun #[(1, 1), (4, 4), (32, 32)] [] #[loadSlot 0 0, loadSlot 1 0, loadSlot 2 0, .instr .ret]) ==
      [{ base := .reg (.phys .rbx), disp := 0 },
       { base := .reg (.phys .rbx), disp := 4 },
       { base := .reg (.phys .rbx), disp := 32 }]) "bottom-area layout wrong",
  check "frame impl: realigned frames re-anchor %rsp at the save area" (fun _ =>
    endsWith (mkFun #[(32, 32)] [.r12] movRet)
      [.pop (.reg (.phys .rbx)), .pop (.reg (.phys .r12)), .leave, .ret]) "epilogue pops wrong",
  check "frame impl: realigned frames keep %rsp 16-byte aligned at call sites" (fun _ =>
    -- bottom 32 + worst-case `and` loss 32, rounded up to 16
    let f := mkFun #[(32, 32)] [] movRet
    subAmts f == [64]) "unexpected sub",
  check "frame impl: the base register skips fixed-used callee-saved registers" (fun _ =>
    -- the body clobbers %rbx as a fixed physical register, so the base moves to %r12
    let body : Array CG.MItem :=
      #[.instr (.mov .w64 (.reg (.phys .rbx)) (.imm 1)), .instr .ret]
    let f := mkFun #[(32, 32)] [] body
    countI (fun | .mov .w64 (.reg (.phys .r12)) (.reg (.phys .rsp)) => true | _ => false) f == 1 &&
    countI (fun | .mov .w64 (.reg (.phys .rbx)) (.reg (.phys .rsp)) => true | _ => false) f == 0)
    "base register clash",
  check "frame impl: no free callee-saved register falls back to %rsp-relative slots" (fun _ =>
    -- all five callee-saved registers are already allocated, and the body never moves %rsp:
    -- the slots hang off %rsp itself and no base-register copy is emitted
    let f : CG.MFunc := mkFun #[(32, 32)] [.rbx, .r12, .r13, .r14, .r15]
      (#[loadSlot 0 0, .instr .ret])
    (fin f).isSome &&
    countI (fun | .mov .w64 (.reg (.phys r)) (.reg (.phys .rsp)) => r != .rbp | _ => false) f == 0 &&
    movMems f == [{ base := .reg (.phys .rsp), disp := 0 }]) "rsp fallback failed",
  check "frame impl: realignment with no base register at all is rejected" (fun _ =>
    -- all five callee-saved registers are fixed-used and the body moves %rsp: no base exists
    let body : Array CG.MItem :=
      #[.instr (.mov .w64 (.reg (.phys .rbx)) (.imm 1)),
        .instr (.mov .w64 (.reg (.phys .r12)) (.imm 1)),
        .instr (.mov .w64 (.reg (.phys .r13)) (.imm 1)),
        .instr (.mov .w64 (.reg (.phys .r14)) (.imm 1)),
        .instr (.mov .w64 (.reg (.phys .r15)) (.imm 1)),
        .instr (.alu .sub .w64 (.reg (.phys .rsp)) (.imm 16)),
        .instr .ret]
    (fin (mkFun #[(32, 32)] [] body)).isNone) "impossible frame accepted",
  check "frame impl: the allocator reserves a base register for realigned frames" (fun _ =>
    -- six values live across a call: without the reservation the allocator hands out all
    -- five callee-saved registers and finalisation would fail
    match CG.allocate alignPressure with
    | .ok g => g.calleeSaved == [.r12, .r13, .r14, .r15] &&
        match CG.finalize g with
        | .ok _ => true
        | .error _ => false
    | .error _ => false) "base register not reserved"
]

def group : Group := { name := "impl-w2-frame", cases := cases }

end Tests.Unit.Impl.W2_FRAME
