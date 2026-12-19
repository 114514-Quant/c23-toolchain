/-
  C23.IR.LowerAsm — lowering of GNU asm statements to `Inst.asm` (phase 2, ELEC-500;
  docs/PHASE2.md §Inline asm).  Extended asm: register outputs get a fresh vreg (`dst`) that is
  stored back to the output lvalue after the block; `+` read-modify-write outputs also carry the
  old value in `val`; memory operands (`m`) and the x87 constraints `t`/`u` carry the object's
  address in `addr` (an x87 rvalue input is materialised into a scratch slot); immediate
  operands (`i`/`n`/`I`/`Z`, folded to integer constants by Sema) lower to `Val.imm`; other
  inputs carry their rvalue in `val`.  Floats in GPR-class constraints and integers in `x` are
  punned to same-size integers/floats through a scratch slot, so the register class always
  matches the operand type.  Basic asm blocks emit an `AsmBlock` with `basic := true`.

  OWNER: PH2-ASM-FE. CONTRACT STATUS: implemented.
-/
import C23.IR.LowerMonad

namespace C23.IR
open C23.TAST

/-- The natural IR scalar type of an asm operand.  Aggregates only occur for memory operands,
    whose type the code generator does not need (it renders the address). -/
private def asmNatTy (tags : TagTable) (e : TExpr) : Ty :=
  match irTyOf tags e.ty.ty with
  | some ty => ty
  | none => .i64

/-- Is this expression an lvalue (addressable)?  `TExpr.isLvalue` lives in `C23.Sema`,
    which this module does not import, so the lvalue test is duplicated here. -/
private def isLvalExpr : Nat → TExpr → Bool
  | 0, _ => false
  | n+1, e =>
    match e.kind with
    | .var _ | .strLit _ | .deref _ | .compoundLit _ _ => true
    | .member b _ _ => isLvalExpr n b
    | _ => false

/-- The constraint letter of a (Sema-rewritten, single-letter) asm constraint. -/
private def asmLetter (c : String) : Char :=
  match c.toList.dropWhile (fun ch => ch == '=' || ch == '+' || ch == '&') with
  | ch :: _ => ch
  | [] => 'r'

/-- The IR type the code generator sees for an asm operand: floats in GPR-class constraints are
    punned to same-size integers and integers in `x` to same-size floats, so the register class
    always matches the type (the values are routed through a scratch slot by `punVal`). -/
private def asmOpTy (tags : TagTable) (c : String) (t : CType) : Ty :=
  let nat : Ty := match irTyOf tags t with | some ty => ty | none => .i64
  match asmLetter c with
  | 'x' => if nat == .i64 then .f64 else if nat == .i32 then .f32 else nat
  | 'r' | 'q' | 'a' | 'b' | 'c' | 'd' | 'S' | 'D' | 'g' | 'Q' =>
    if nat == .f64 then .i64 else if nat == .f32 then .i32 else nat
  | _ => nat

/-- Reinterpret `v` (of type `fromTy`) as `toTy` through a scratch slot (no-op if equal). -/
private def punVal (fromTy toTy : Ty) (v : Val) : LowerM Val := do
  if fromTy == toTy then
    return v
  else
    let s ← newSlot (max fromTy.size toTy.size) (max fromTy.size toTy.size)
    emit (Inst.store fromTy (.slot s 0) v)
    let d ← freshVReg
    emit (Inst.load d toTy (.slot s 0))
    return .reg d

/-- Lower an asm statement (docs/PHASE2.md §Inline asm; `IR.LowerStmt` calls this). -/
def lowerAsmStmt (h : LowerHooks) (a : TAsm) : LowerM Unit := do
  if a.basic then
    -- basic asm: the template is emitted verbatim, `%` is not special
    emit (Inst.asm { template := a.template, basic := true, isVolatile := a.isVolatile, loc := a.loc })
  else
    let tags ← getTags
    let mut outs : Array AsmOperand := #[]
    let mut backs : Array (Ty × Ty × Val × Val) := #[]
    for o in a.outputs do
      let nat := asmNatTy tags o.e
      let ty := asmOpTy tags o.constraint o.e.ty.ty
      let l := asmLetter o.constraint
      -- `m` and the x87 constraints `t`/`u` are memory operands: they carry the object's
      -- address only (the x87 stack is loaded/stored around the body by the code generator)
      if l == 'm' || l == 't' || l == 'u' then
        let addr ← h.addr o.e
        outs := outs.push { constraint := o.constraint, ty := nat, name := o.name, addr := some addr }
      else
        let raw ← h.expr o.e
        let val ← punVal nat ty raw
        let addr ← h.addr o.e
        let d ← freshVReg
        outs := outs.push { constraint := o.constraint, ty := ty, name := o.name, addr := some addr, dst := some d, val := some val }
        backs := backs.push (nat, ty, .reg d, addr)
    let mut ins : Array AsmOperand := #[]
    for o in a.inputs do
      let nat := asmNatTy tags o.e
      let ty := asmOpTy tags o.constraint o.e.ty.ty
      let l := asmLetter o.constraint
      if l == 'm' then
        let addr ← h.addr o.e
        ins := ins.push { constraint := o.constraint, ty := nat, name := o.name, addr := some addr }
      else if l == 't' || l == 'u' then
        -- x87 input: an lvalue is read directly from memory; an rvalue is materialised
        -- into a scratch slot so the code generator can `fld` it
        if isLvalExpr 8 o.e then
          let addr ← h.addr o.e
          ins := ins.push { constraint := o.constraint, ty := nat, name := o.name, addr := some addr }
        else
          let raw ← h.expr o.e
          let s ← newSlot nat.size nat.size
          emit (Inst.store nat (.slot s 0) raw)
          ins := ins.push { constraint := o.constraint, ty := nat, name := o.name, addr := some (.slot s 0) }
      else
        let raw ← h.expr o.e
        let v ← punVal nat ty raw
        ins := ins.push { constraint := o.constraint, ty := ty, name := o.name, val := some v }
    emit (Inst.asm (AsmBlock.mk a.template outs.toList ins.toList a.clobbers a.isVolatile false a.loc))
    for (rty, oty, rv, addr) in backs do
      let v ← punVal oty rty rv
      emit (Inst.store rty addr v)
