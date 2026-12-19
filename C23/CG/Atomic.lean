/-
  C23.CG.Atomic — instruction selection for the IR atomics (phase 2, ELEC-500; docs/PHASE2.md §Atomics).
  `atomicLoad` → `mov`; `atomicStore` → `xchg` (sequentially consistent store); `atomicRMW xchg` →
  `xchg`; `atomicRMW add/sub` → `lock xadd` (sub = add of the negation); `and/or/xor/nand` → a
  `lock cmpxchg` loop; `cmpxchg` → `lock cmpxchg` with the expected value in `%rax`-family;
  `mfence` for fences (`signalOnly` → nothing). 8/16/32/64-bit widths. Uses only virtual registers
  plus the fixed `%rax` for cmpxchg (register allocation handles the constraint via
  `Instr.gprDefUse` in CG.Monad).

  OWNER: task PH2-ATOMIC.
-/
import C23.CG.Monad

namespace C23.CG
open C23.X86

/-- Move an atomic result (old value) into the destination vreg, zero-extending narrow types
    (the IR keeps narrow values zero-extended in registers). -/
def atomicResult (ty : IR.Ty) (d : IR.VReg) (src : GPR) : MBuilder Unit := do
  match ty with
  | .i8 | .i16 => emitI (.movzx .w32 (Width.ofTy ty) (gOf d) (.reg src))
  | _ => emitI (.mov (Width.ofTy ty) (.reg (gOf d)) (.reg src))

def selectAtomic (f : IR.Func) (i : IR.Inst) : MBuilder Unit := do
  let _ := f
  match i with
  | .atomicLoad d ty addr =>
    -- x86-64: a plain `mov` is a sequentially consistent load
    match ty with
    | .i8 | .i16 =>
      let m ← addrMem addr
      emitI (.movzx .w32 (Width.ofTy ty) (gOf d) (.mem m))
    | _ =>
      let m ← addrMem addr
      emitI (.mov (Width.ofTy ty) (.reg (gOf d)) (.mem m))
  | .atomicStore ty addr v =>
    -- `xchg mem, reg` is implicitly locked: a sequentially consistent store
    let r ← intReg v (Width.ofTy ty)
    let m ← addrMem addr
    emitI (.xchg (Width.ofTy ty) (.mem m) r)
  | .atomicRMW d op ty addr v =>
    let m ← addrMem addr
    let w := Width.ofTy ty
    match op with
    | .xchg =>
      let r ← intReg v w
      emitI (.xchg w (.mem m) r)
      atomicResult ty d r
    | .add =>
      let r ← intReg v w
      -- `xadd` is NOT implicitly locked (unlike `xchg mem, reg`): the LOCK
      -- prefix is required for atomicity under concurrent threads.
      emitI (.lock (.xadd w (.mem m) r))  -- r ← old; mem ← old + v
      atomicResult ty d r
    | .sub =>
      let r ← intReg v w
      emitI (.unary .neg w (.reg r))
      emitI (.lock (.xadd w (.mem m) r))
      atomicResult ty d r
    | .and | .or | .xor | .nand =>
      let g ← intReg v w
      let t ← freshG
      let n ← freshG
      let k := match n with | .virt v => v | .phys _ => 0
      let lab := s!".L{(← get).fn.name}.rmw{k}"
      emitI (.mov w (.reg (.phys .rax)) (.mem m))       -- rax ← current value
      emitLabel lab
      emitI (.mov w (.reg t) (.reg (.phys .rax)))
      emitI (.alu (match op with
        | .and => AluOp.and
        | .or => AluOp.or
        | .xor => AluOp.xor
        | _ => AluOp.and) w (.reg t) (.reg g))
      if op matches .nand then emitI (.unary .not w (.reg t))
      emitI (.lock (.cmpxchg w (.mem m) t))
      emitI (.jcc .ne lab)
      atomicResult ty d (.phys .rax)
  | .cmpxchg d ty addr e want =>
    let m ← addrMem addr
    let w := Width.ofTy ty
    let old ← intReg e w
    emitI (.mov w (.reg (.phys .rax)) (.reg old))
    let nr ← intReg want w
    emitI (.lock (.cmpxchg w (.mem m) nr))
    atomicResult ty d (.phys .rax)
  | .fence signalOnly =>
    if !signalOnly then emitI .mfence
  | _ => cgFail s!"selectAtomic: not an atomic instruction: {repr i}"

end C23.CG
