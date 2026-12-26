/-
  C23.CG.ISel — instruction selection for integer/pointer IR (all widths i8..i64, signed/unsigned
  division and shifts, comparisons via setcc, branches/switch (compare chains or jump tables),
  memcpy/memzero (rep movsb / stosb or unrolled moves), alloca, trap), dispatching float-typed
  instructions to `CG.ISelFloat` and calls/returns/varargs to `CG.ABI`.

  OWNER: task W2-CGISEL.

  Selection notes:
  * All integer arithmetic is width-directed: an instruction of IR type `t` operates at
    `Width.ofTy t`, so only the low 8/16/32/64 bits of a vreg are ever read for narrow types.
  * 8/16-bit addition/subtraction/logic/multiply/shifts run directly at the narrow width (the
    result is the low bits of the 2's-complement sum/product, as the IR semantics require).
  * 8/16-bit division is performed on 32-bit registers after widening both operands
    (sign-extending for `sdiv`/`srem`, zero-extending for `udiv`/`urem`); the quotient/remainder
    is truncated back when written to the destination. (x86 8-bit division leaves the remainder
    in %ah, which the register model cannot name, and 16-bit division would need `cwd`.)
  * 32/64-bit division uses `cdq`/`xor %edx` + `idiv`/`div` as before.
  * `memcpy`/`memzero` use `rep movsb`/`rep stosb` (the direction flag is always clear: nothing
    in the generated code sets it and the SysV ABI guarantees DF=0 on entry).
  * `alloca` aligns the requested size up to `max align 16` and subtracts it from %rsp (the
    epilogue restores %rsp from %rbp, and %rsp stays 16-byte aligned for calls).
-/
import C23.CG.Monad
import C23.CG.Debug
import C23.CG.ABI
import C23.CG.ISelFloat
import C23.CG.Atomic
import C23.CG.InlineAsm

namespace C23.CG
open C23.X86

def cmpCond : IR.CmpOp → Option Cond
  | .eq => some .e | .ne => some .ne | .slt => some .l | .sle => some .le | .sgt => some .g | .sge => some .ge
  | .ult => some .b | .ule => some .be | .ugt => some .a | .uge => some .ae
  | _ => none

def isFloatInst (i : IR.Inst) : Bool :=
  match i with
  | .bin _ _ t _ _ | .un _ _ t _ | .cmp _ _ t _ _ | .copy _ t _ | .load _ t _ | .store t _ _ => t.isFloat
  | .conv _ _ f t _ => f.isFloat || t.isFloat
  | _ => false

/-- Widen the low `w` bits of `v` into a fresh 32-bit GPR (sign- or zero-extending). -/
def extTo32 (sx : Bool) (w : Width) (v : IR.Val) : MBuilder GPR := do
  let t ← intReg v w
  let g ← freshG
  if sx then
    emitI (.movsx .w32 w g (.reg t))
  else
    emitI (.movzx .w32 w g (.reg t))
  return g

/-- Select a narrow (i8/i16) value into `d` zero-extended: the low bits of `v` are kept and the
    upper bits of the vreg are cleared. -/
def narrowZext (w : Width) (d : IR.VReg) (v : IR.Val) : MBuilder Unit := do
  match ← intOpnd v with
  | .reg r => emitI (.movzx .w32 w (gOf d) (.reg r))
  | o => do
    let g ← freshG
    emitI (.mov .w64 (.reg g) o)
    emitI (.movzx .w32 w (gOf d) (.reg g))

/-- A `bitcast` between same-width float and integer types (the register representation of
    the decimal floating types, PH3-DFP-FRONT) is a raw register move (`movd`/`movq`), not a
    value conversion: the decimal bit pattern must reach the runtime helpers unchanged. -/
def decBitcastSel (d : IR.VReg) (ft tt : IR.Ty) (a : IR.Val) : MBuilder Unit := do
  match ft, tt with
  | .f32, .i32 => do let x ← xmmReg .f32 a; emitI (.sse .movdFromX (.reg (gOf d)) (.xmm x))
  | .f64, .i64 => do let x ← xmmReg .f64 a; emitI (.sse .movqFromX (.reg (gOf d)) (.xmm x))
  | .i32, .f32 => do let g ← intReg a; emitI (.sse .movdToX (.xmm (xOf d)) (.reg g))
  | .i64, .f64 => do let g ← intReg a; emitI (.sse .movqToX (.xmm (xOf d)) (.reg g))
  | _, _ => cgFail "unexpected bitcast endpoints"

def selectInst (f : IR.Func) (i : IR.Inst) (fileNo : String → Nat := fun _ => 1) : MBuilder Unit := do
  let _ := f
  if isFloatInst i then
    match i with
    | .conv d .bitcast ft tt a => return ← decBitcastSel d ft tt a
    | _ => return ← selectFloatInst i
  match i with
  | .bin d op ty a b =>
    let w := Width.ofTy ty
    match op with
    | .add | .sub | .and | .or | .xor =>
      let t ← freshG
      emitI (.mov w (.reg t) (← intOpnd a))
      let ob ← intOpnd b
      match op with
      | .add => emitI (.alu .add w (.reg t) ob)
      | .sub => emitI (.alu .sub w (.reg t) ob)
      | .and => emitI (.alu .and w (.reg t) ob)
      | .or => emitI (.alu .or w (.reg t) ob)
      | _ => emitI (.alu .xor w (.reg t) ob)
      emitI (.mov w (.reg (gOf d)) (.reg t))
    | .mul =>
      if w == .w8 then
        -- x86 has no usable 8-bit `imul` form (the printer would emit `imulb`, which GNU as
        -- rejects): like 8-bit division, widen both operands to 32 bits, multiply there and
        -- truncate — the low 8 bits of the product are the same either way.
        let a32 ← extTo32 false .w8 a
        match ← intOpnd b with
        | .imm k => emitI (.imul3 .w32 a32 (.reg a32) k)
        | ob => emitI (.imul2 .w32 a32 ob)
        emitI (.movzx .w32 .w8 (gOf d) (.reg a32))
      else
        let t ← freshG
        emitI (.mov w (.reg t) (← intOpnd a))
        let ob ← intOpnd b
        match ob with
        | .imm k => emitI (.imul3 w t (.reg t) k)
        | _ => emitI (.imul2 w t ob)
        emitI (.mov w (.reg (gOf d)) (.reg t))
    | .sdiv | .srem | .udiv | .urem =>
      let signed := op == .sdiv || op == .srem
      let quotient := op == .sdiv || op == .udiv
      if w == .w32 || w == .w64 then
        let divisor ← intReg b w
        emitI (.mov w (.reg (.phys .rax)) (← intOpnd a))
        if signed then
          emitI (.cdq w); emitI (.unary .idiv w (.reg divisor))
        else
          emitI (.alu .xor .w32 (.reg (.phys .rdx)) (.reg (.phys .rdx))); emitI (.unary .div w (.reg divisor))
        let res : Reg := if quotient then .rax else .rdx
        emitI (.mov w (.reg (gOf d)) (.reg (.phys res)))
      else
        -- 8/16-bit division: widen both operands to 32 bits, divide there, truncate the result.
        let a32 ← extTo32 signed w a
        let b32 ← extTo32 signed w b
        emitI (.mov .w32 (.reg (.phys .rax)) (.reg a32))
        if signed then
          emitI (.cdq .w32); emitI (.unary .idiv .w32 (.reg b32))
        else
          emitI (.alu .xor .w32 (.reg (.phys .rdx)) (.reg (.phys .rdx))); emitI (.unary .div .w32 (.reg b32))
        let res : Reg := if quotient then .rax else .rdx
        emitI (.movzx .w32 w (gOf d) (.reg (.phys res)))
    | .shl | .lshr | .ashr =>
      let t ← freshG
      emitI (.mov w (.reg t) (← intOpnd a))
      emitI (.mov .w32 (.reg (.phys .rcx)) (← intOpnd b))
      let sop : ShiftOp := match op with | .shl => .shl | .lshr => .shr | _ => .sar
      emitI (.shift sop w (.reg t) none)
      emitI (.mov w (.reg (gOf d)) (.reg t))
    | _ => cgFail "unexpected float op"
  | .cmp d op ty a b =>
    let w := Width.ofTy ty
    let some c := cmpCond op | cgFail "float compare"
    let ta ← intReg a w
    emitI (.alu .cmp w (.reg ta) (← intOpnd b))
    let t ← freshG
    emitI (.setcc c (.reg t))
    emitI (.movzx .w32 .w8 (gOf d) (.reg t))
  | .copy d ty a =>
    match ty with
    | .i8 | .i16 => narrowZext (Width.ofTy ty) d a
    | _ => emitI (.mov (if ty == .i64 then .w64 else .w32) (.reg (gOf d)) (← intOpnd a))
  | .load d ty a =>
    let m ← addrMem a
    match ty with
    | .i8 | .i16 => emitI (.movzx .w32 (Width.ofTy ty) (gOf d) (.mem m))
    | _ => emitI (.mov (Width.ofTy ty) (.reg (gOf d)) (.mem m))
  | .store ty a v =>
    let o ← intOpnd v
    let m ← addrMem a
    emitI (.mov (Width.ofTy ty) (.mem m) o)
  | .conv d op ft tt a =>
    let src ← intOpnd a
    match op with
    | .sext =>
      let s ← match src with | .reg g => pure g | o => do let g ← freshG; emitI (.mov .w64 (.reg g) o); pure g
      emitI (.movsx (Width.ofTy tt) (Width.ofTy ft) (gOf d) (.reg s))
    | .zext =>
      if ft == .i32 then emitI (.mov .w32 (.reg (gOf d)) src)
      else
        let s ← match src with | .reg g => pure g | o => do let g ← freshG; emitI (.mov .w64 (.reg g) o); pure g
        emitI (.movzx (if tt == .i64 then .w64 else .w32) (Width.ofTy ft) (gOf d) (.reg s))
    | .trunc =>
      match tt with
      | .i8 | .i16 =>
        -- keep only the low bits of `a`, zero-extended (the upper bits of the source are don't-care)
        emitI (.movzx .w32 (Width.ofTy tt) (gOf d) (.reg (← intReg a (Width.ofTy ft))))
      | _ => emitI (.mov (if tt == .i64 then .w64 else .w32) (.reg (gOf d)) src)
    | .bitcast => emitI (.mov (Width.ofTy tt) (.reg (gOf d)) src)
    | _ => cgFail "unexpected float conversion"
  | .memcpy dst src sz =>
    if sz > 0 then
      emitI (.mov .w64 (.reg (.phys .rdi)) (← intOpnd dst))
      emitI (.mov .w64 (.reg (.phys .rsi)) (← intOpnd src))
      emitI (.mov .w64 (.reg (.phys .rcx)) (.imm (sz : Int)))
      emitI .repMovsb
  | .memzero dst sz =>
    if sz > 0 then
      emitI (.mov .w64 (.reg (.phys .rdi)) (← intOpnd dst))
      emitI (.alu .xor .w32 (.reg (.phys .rax)) (.reg (.phys .rax)))
      emitI (.mov .w64 (.reg (.phys .rcx)) (.imm (sz : Int)))
      emitI .repStosb
  | .alloca d size align =>
    -- dynamic stack allocation: round the size up to `max align 16` and grow the stack
    let a : Nat := max align 16
    -- the rounding below modifies its operand in place, so the size must first be copied
    -- into a fresh register: the size operand may still be live after the alloca (a VLA's
    -- `sizeof` reuses the same vreg)
    let t ← freshG
    emitI (.mov .w64 (.reg t) (← intOpnd size))
    if a > 16 then
      emitI (.alu .add .w64 (.reg t) (.imm (a - 1 : Int)))
      emitI (.alu .and .w64 (.reg t) (.imm (-(a : Int))))
    else if a == 16 then
      emitI (.alu .add .w64 (.reg t) (.imm 15))
      emitI (.alu .and .w64 (.reg t) (.imm (-16 : Int)))
    emitI (.alu .sub .w64 (.reg (.phys .rsp)) (.reg t))
    if a > 16 then
      -- a `sub` of a multiple of `a` from a 16-byte-aligned %rsp only preserves 16-byte
      -- alignment: re-align %rsp itself (the epilogue restores %rsp from %rbp, so the drift
      -- is harmless)
      emitI (.alu .and .w64 (.reg (.phys .rsp)) (.imm (-(a : Int))))
    emitI (.mov .w64 (.reg (gOf d)) (.reg (.phys .rsp)))
  | .trap => emitI .ud2
  | .vaStart ap => lowerVaStart ap
  | .vaArg d ty ap => lowerVaArg d ty ap
  | .vaArgAgg d info ap => lowerVaArgAgg d info ap
  | .vaCopy d s => lowerVaCopy d s
  | .un d op ty a =>
    let w := Width.ofTy ty
    let t ← freshG
    emitI (.mov w (.reg t) (← intOpnd a))
    let uop : UnaryOp := match op with | .neg => .neg | .not => .not | .fneg => .neg
    emitI (.unary uop w (.reg t))
    emitI (.mov w (.reg (gOf d)) (.reg t))
  | .call ret callee args variadic fixed => lowerCall ret callee args variadic fixed
  -- phase 2 (docs/PHASE2.md)
  | .atomicLoad .. | .atomicStore .. | .atomicRMW .. | .cmpxchg .. | .fence _ => selectAtomic f i
  | .asm a => selectInlineAsm f a
  | .tlsAddr d sym addend =>
    -- local-exec TLS: %fs:0 holds the thread pointer; the object is at sym@tpoff from it
    let t ← freshG
    emitI (.mov .w64 (.reg t) (.mem { seg := some .fs, disp := 0 }))
    emitI (.lea .w64 (gOf d) { base := .reg t, sym := some sym, symMod := .tpoff, disp := addend })
  | .dbgLoc l =>
    if l.line > 0 then emitI (.dbgLoc (fileNo l.file) l.line l.col)
  | .frameAddr d lvl =>
    let t ← freshG
    emitI (.mov .w64 (.reg t) (.reg (.phys .rbp)))
    for _ in [0:lvl] do emitI (.mov .w64 (.reg t) (.mem { base := .reg t }))
    emitI (.mov .w64 (.reg (gOf d)) (.reg t))
  | .retAddr d lvl =>
    let t ← freshG
    emitI (.mov .w64 (.reg t) (.reg (.phys .rbp)))
    for _ in [0:lvl] do emitI (.mov .w64 (.reg t) (.mem { base := .reg t }))
    emitI (.mov .w64 (.reg (gOf d)) (.mem { base := .reg t, disp := 8 }))

def selectTerm (f : IR.Func) (t : IR.Term) : MBuilder Unit := do
  match t with
  | .ret v => lowerRet f v
  | .jmp l => emitI (.jmp (.sym (← blockLabel l)))
  | .br c tl fl =>
    let g ← intReg c .w32
    emitI (.test .w32 (.reg g) (.reg g))
    emitI (.jcc .ne (← blockLabel tl))
    emitI (.jmp (.sym (← blockLabel fl)))
  | .switch v ty cases dflt =>
    let w := Width.ofTy ty
    let g ← intReg v w
    for (k, l) in cases do
      if -2147483648 ≤ k && k ≤ 2147483647 then
        emitI (.alu .cmp w (.reg g) (.imm k))
      else
        let kg ← intReg (.imm k) w
        emitI (.alu .cmp w (.reg g) (.reg kg))
      emitI (.jcc .e (← blockLabel l))
    emitI (.jmp (.sym (← blockLabel dflt)))
  | .unreachable => emitI .ud2

/-! ### Whole-function selection -/

/-- IR vreg → type map from defining instructions and parameters. -/
def vregTypes (f : IR.Func) : Std.HashMap Nat IR.Ty := Id.run do
  let mut m : Std.HashMap Nat IR.Ty := {}
  for p in f.params do
    match p with
    | .scalar r t => m := m.insert r t
    | _ => pure ()
  for b in f.blocks do
    for i in b.insts do
      match i with
      | .bin d _ t _ _ | .un d _ t _ | .copy d t _ | .load d t _ | .vaArg d t _ => m := m.insert d t
      | .cmp d _ _ _ _ => m := m.insert d .i32
      | .conv d _ _ t _ => m := m.insert d t
      | .alloca d _ _ => m := m.insert d .i64
      | .call (.scalar d t) .. => m := m.insert d t
      | _ => pure ()
  return m

/-- Select a whole function.  L3-DBG3-LINE: `fileNo` maps a source path to its 1-based
    `.file` number (the table `CG.Debug.dbgFiles` builds); the default maps everything to
    the main file. -/
def selectFunc (m : IR.Module) (f : IR.Func) : CResult MFunc := do
  let fileNo := dbgFileNo (dbgFiles m)
  let st0 : MState := { fn := f, module := m, nextG := f.numVRegs, nextX := f.numVRegs,
                        slots := f.slots.map (fun s => (s.size, s.align)), vregTy := vregTypes f }
  let act : MBuilder Unit := do
    lowerParams f
    for b in f.blocks do
      emitLabel (← blockLabel b.label)
      for i in b.insts do selectInst f i fileNo
      selectTerm f b.term
  let ((), st) ← act.run st0
  return { name := f.name, isStatic := f.isStatic, items := st.items, slots := st.slots,
           numGVirt := st.nextG, numXVirt := st.nextX, variadic := f.variadic, hasCalls := st.hasCalls }

end C23.CG
