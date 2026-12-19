/-
  C23.IR.LowerStmt — lowering of statements, functions and static objects: blocks, locals (slots,
  VLAs via `alloca`), initializers (`TInit` stores, zero-padding, string copies, bit-fields),
  if/loops with break/continue targets, `switch` (case collection, jump via `Term.switch`),
  labels/goto, returns (scalar, aggregate by address), function prologue (parameters into slots,
  aggregate params), implicit `return 0` from `main`, globals → `IR.Global` data.

  OWNER: task W2-LSTMT.
-/
import C23.IR.LowerMonad
import C23.IR.LowerExpr
import C23.IR.LowerAsm

namespace C23.IR
open C23.TAST

/-! ### Small helpers -/

/-- Continue lowering into block `l` without emitting a jump. Only valid immediately after a
    terminator (`terminate`/`h.cond`), when the current block is the empty placeholder — so no
    fall-through edge is lost and the abandoned placeholder label is never referenced. -/
private def continueAt (l : Label) : LowerM Unit := do
  let s ← get
  set { s with curLabel := l, curInsts := #[] }

/-- Address `base + off` (byte arithmetic for register addresses). -/
private def addrOffset (base : Val) (off : Nat) : LowerM Val := do
  if off == 0 then
    pure base
  else
    match base with
    | .slot s a => pure (.slot s (a + off))
    | .global n a => pure (.global n (a + off))
    | other =>
      let d ← freshVReg
      emit (.bin d .add .i64 other (.imm off))
      pure (.reg d)

/-- Emit `dst ← a op b` in type `ty`. -/
private def emitBin (ty : Ty) (op : BinOp) (a b : Val) : LowerM VReg := do
  let d ← freshVReg
  modify fun s => { s with curInsts := s.curInsts.push (.bin d op ty a b) }
  pure d

/-- The integer IR type of `n` bytes (string-initializer code units). -/
private def intTyOfSize : Nat → Ty
  | 1 => .i8 | 2 => .i16 | 4 => .i32 | _ => .i64

/-- Get or create the IR label of a user label. -/
private def getOrCreateLabel (name : String) : LowerM Label := do
  match (← get).labelMap[name]? with
  | some l => pure l
  | none =>
    let l ← freshLabel
    let s ← get
    set { s with labelMap := s.labelMap.insert name l }
    pure l

/-- The `RetKind` of a function return type. -/
def retKindOf (tags : TagTable) (t : QType) : RetKind :=
  match t.ty with
  | .void => .void
  | _ => match irTyOf tags t.ty with
    | some ty => .scalar ty
    | none => .agg (aggInfoOfX tags t.ty)

/-- Cache key under which `lowerStmt` records the lowered size of a VLA declaration, so
    `lowerExpr` can reuse it for `sizeof` instead of re-evaluating the size expression.
    (Shared, by agreement, with the identical private definition in `LowerExpr.lean`.) -/
private def vlaSizeKey (sz : TExpr) : String := "vlaSz:" ++ toString (repr sz)

/-! ### Statements -/

partial def lowerStmt (h : LowerHooks) (s : TStmt) : LowerM Unit := do
  match s with
  | .compound items => for it in items do h.stmt it
  | .expr e => let _ ← h.expr e
  | .null => pure ()
  -- phase 2
  | .marker (.srcLoc l) => emit (.dbgLoc l)
  | .marker .fallthrough => pure ()
  | .asm a => lowerAsmStmt h a
  | .declLocal id init =>
    let st ← get
    let some lv := st.locals[id]? | lowerFail {} "internal: bad local id"
    if let some szE := lv.vlaSize then
      -- VLA: dynamic stack allocation; the object's address lives in a vreg (`localAddr`).
      let sz ← h.expr szE
      let d ← freshVReg
      emit (.alloca d sz lv.align)
      modify fun s => { s with localAddr := s.localAddr.insert id d }
      -- `sizeof` on this VLA must reuse the size computed here, not re-evaluate the size
      -- expression (§6.7.6.3: it is evaluated once, at the declaration — re-evaluating it
      -- would repeat side effects, e.g. `int w[k += 3]` then `sizeof w` runs `k += 3` twice).
      -- Keyed by the structural form of the size expression; the value is the vreg holding
      -- the byte size (immediates need no caching: re-lowering a constant expression is exact).
      if let .reg v := sz then
        modify fun s => { s with labelMap := s.labelMap.insert (vlaSizeKey szE) v }
    else
      let size := (lv.ty.ty.sizeOf? st.tags).getD 8
      let slot ← newSlot size lv.align
      modify fun s => { s with localSlot := s.localSlot.insert id slot }
      if let some i := init then h.init (.slot slot 0) lv.ty i
  | .return_ none => terminate (.ret none)
  | .return_ (some e) =>
    let st ← get
    match st.retKind with
    | .agg _ =>
      -- the returned value is the ADDRESS of the object to return
      let addr ← h.addr e
      terminate (.ret (some addr))
    | _ =>
      let v ← h.expr e
      terminate (.ret (some v))
  | .if_ c t e =>
    let thenL ← freshLabel
    match e with
    | none =>
      let endL ← freshLabel
      h.cond c thenL endL
      continueAt thenL
      h.stmt t
      terminate (.jmp endL)
      continueAt endL
    | some e' =>
      let elseL ← freshLabel
      let endL ← freshLabel
      h.cond c thenL elseL
      continueAt thenL
      h.stmt t
      terminate (.jmp endL)
      continueAt elseL
      h.stmt e'
      terminate (.jmp endL)
      continueAt endL
  | .while_ c body =>
    let condL ← freshLabel
    let bodyL ← freshLabel
    let endL ← freshLabel
    startBlock condL
    h.cond c bodyL endL
    continueAt bodyL
    modify fun s => { s with breakTargets := endL :: s.breakTargets,
                             continueTargets := condL :: s.continueTargets }
    h.stmt body
    modify fun s => { s with breakTargets := s.breakTargets.drop 1,
                             continueTargets := s.continueTargets.drop 1 }
    terminate (.jmp condL)
    continueAt endL
  | .doWhile body c =>
    let bodyL ← freshLabel
    let condL ← freshLabel
    let endL ← freshLabel
    startBlock bodyL
    modify fun s => { s with breakTargets := endL :: s.breakTargets,
                             continueTargets := condL :: s.continueTargets }
    h.stmt body
    modify fun s => { s with breakTargets := s.breakTargets.drop 1,
                             continueTargets := s.continueTargets.drop 1 }
    terminate (.jmp condL)
    continueAt condL
    h.cond c bodyL endL
    continueAt endL
  | .for_ init cond step body =>
    match init with
    | some st => h.stmt st
    | none => pure ()
    let contL ← freshLabel
    let bodyL ← freshLabel
    let stepL ← freshLabel
    let endL ← freshLabel
    let contTarget := match step with
      | some _ => stepL
      | none => match cond with | some _ => contL | none => bodyL
    match cond with
    | some c =>
      startBlock contL
      h.cond c bodyL endL
      continueAt bodyL
    | none => startBlock bodyL
    modify fun s => { s with breakTargets := endL :: s.breakTargets,
                             continueTargets := contTarget :: s.continueTargets }
    h.stmt body
    modify fun s => { s with breakTargets := s.breakTargets.drop 1,
                             continueTargets := s.continueTargets.drop 1 }
    match step with
    | some e =>
      startBlock stepL
      let _ ← h.expr e
    | none => pure ()
    terminate (.jmp (match cond with | some _ => contL | none => bodyL))
    continueAt endL
  | .switch_ e body cases hasDefault =>
    let v ← h.expr e
    let ty ← tyOf e.loc e.ty
    let labels ← cases.mapM (fun _ => freshLabel)
    let defL ← freshLabel
    let endL ← freshLabel
    modify fun s => { s with
      switchCases := (Array.mk (cases.zip labels)) :: s.switchCases,
      switchDefault := (if hasDefault then some defL else none) :: s.switchDefault,
      breakTargets := endL :: s.breakTargets }
    terminate (.switch v ty (cases.zip labels) (if hasDefault then defL else endL))
    h.stmt body
    modify fun s => { s with switchCases := s.switchCases.drop 1,
                             switchDefault := s.switchDefault.drop 1,
                             breakTargets := s.breakTargets.drop 1 }
    terminate (.jmp endL)
    continueAt endL
  | .case_ v s =>
    match (← get).switchCases.head? with
    | none => lowerFail {} "internal: case outside switch"
    | some cases =>
      match cases.find? (fun p => p.1 == v) with
      | some (_, l) => startBlock l; h.stmt s
      | none => lowerFail {} "internal: unknown case value"
  | .default_ s =>
    match (← get).switchDefault.head? with
    | some (some l) => startBlock l; h.stmt s
    | _ => lowerFail {} "internal: default outside switch"
  | .break_ =>
    match (← get).breakTargets with
    | [] => lowerFail {} "internal: break outside of loop/switch"
    | t :: _ => terminate (.jmp t)
  | .continue_ =>
    match (← get).continueTargets with
    | [] => lowerFail {} "internal: continue outside of loop"
    | t :: _ => terminate (.jmp t)
  | .goto_ name =>
    let l ← getOrCreateLabel name
    terminate (.jmp l)
  | .label name s =>
    let l ← getOrCreateLabel name
    startBlock l
    h.stmt s

/-! ### Initializers -/

/-- Store one value into the bit-field at byte offset `off` (read-modify-write of the storage
    unit; `bf` gives the width and the bit placement within the unit). -/
private def storeBitField (h : LowerHooks) (dst : Val) (off : Nat) (bf : BitField) (e : TExpr) :
    LowerM Unit := do
  let tags ← getTags
  let some sty := irTyOf tags e.ty.ty | lowerFail e.loc "internal: bit-field of non-integer type"
  let v ← h.expr e
  let dst' ← addrOffset dst off
  let old ← freshVReg
  emit (.load old sty dst')
  let fieldMask := 2 ^ bf.width - 1
  let mask := fieldMask <<< bf.bitOffset
  let clearMask := (2 ^ sty.bits - 1) ^^^ mask
  let masked ← emitBin sty .and v (.imm fieldMask)
  let shifted ← emitBin sty .shl (.reg masked) (.imm bf.bitOffset)
  let cleared ← emitBin sty .and (.reg old) (.imm clearMask)
  let combined ← emitBin sty .or (.reg cleared) (.reg shifted)
  emit (.store sty dst' (.reg combined))

/-- Lower an initializer: zero fill, scalar/aggregate stores, bit-field insert, string copies. -/
def lowerInit (h : LowerHooks) (dst : Val) (ty : QType) (init : TInit) : LowerM Unit := do
  match init with
  | .mk zeroFill items =>
    let tags ← getTags
    if zeroFill then
      emit (.memzero dst ((ty.ty.sizeOf? tags).getD 0))
    for it in items do
      match it with
      | .store off e none =>
        match irTyOf tags e.ty.ty with
        | some sty =>
          let v ← h.expr e
          emit (.store sty (← addrOffset dst off) v)
        | none =>
          -- aggregate value: copy the object byte-wise
          let src ← h.addr e
          emit (.memcpy (← addrOffset dst off) src ((e.ty.ty.sizeOf? tags).getD 0))
      | .store off e (some bf) => storeBitField h dst off bf e
      | .string off units unitSize count =>
        let sty := intTyOfSize unitSize
        for i in [0:count] do
          let u : Int := if i < units.size then units[i]! else 0
          emit (.store (ty := sty) (addr := ← addrOffset dst (off + i * unitSize)) (.imm u))

/-! ### Functions and globals -/

/-- Lower one function definition. -/
def lowerFunction (h : LowerHooks) (tags : TagTable) (f : TFunction)
    (tls : Std.HashSet String := {}) (opts : LangOpts := {}) : CResult Func := do
  let (ret, variadic) ← match f.ty.ty with
    | .func r _ v _ => pure (r, v)
    | _ => failAt f.loc "internal: function without function type"
  let retKind := retKindOf tags ret
  let body : LowerM (List Param) := do
    let mut params : List Param := []
    for pid in f.params do
      let some lv := f.locals[pid]? | lowerFail f.loc "internal: bad param"
      match irTyOf tags lv.ty.ty with
      | some ty =>
        let r ← freshVReg
        let slot ← newSlot ty.size ty.size
        modify fun s => { s with localSlot := s.localSlot.insert pid slot }
        emit (.store ty (.slot slot 0) (.reg r))
        params := params ++ [.scalar r ty]
      | none =>
        -- aggregate parameter: the ABI wrote it into its own stack slot
        let info := aggInfoOfX tags lv.ty.ty
        let slot ← newSlot info.size info.align
        modify fun s => { s with localSlot := s.localSlot.insert pid slot }
        params := params ++ [.agg slot info]
    h.stmt f.body
    -- falling off the end: `main` returns 0, others an unspecified value / nothing
    match retKind with
    | .void => terminate (.ret none)
    | .scalar ty => terminate (.ret (some (if ty.isFloat then .fimm 0 else .imm 0)))
    | .agg info =>
      let scratch ← newSlot info.size info.align
      terminate (.ret (some (.slot scratch 0)))
    pure params
  let (params, st) ← body.run { tags := tags, fnName := f.name, locals := f.locals, retKind := retKind,
                                tlsGlobals := tls, opts := opts }
  pure { name := f.name, params := params, ret := retKind, variadic := variadic,
         blocks := st.blocks, slots := st.slots, isStatic := f.isStatic, numVRegs := st.nextVReg,
         isWeak := f.isWeak, sectionName := f.sectionName, alignment := f.alignment, isUsed := f.isUsed,
         isInline := f.isInline, noinline := f.noinline, alwaysInline := f.alwaysInline,
         isConstructor := f.isConstructor, isDestructor := f.isDestructor, loc := f.loc }

/-- Lower a static object. -/
def lowerGlobal (tags : TagTable) (g : TGlobal) (opts : LangOpts := {}) : Global :=
  -- Real compilers align objects of 16 or more bytes to 16 (vectorized moves);
  -- the inter-object padding is zero-filled.  Matching that convention keeps
  -- the layout of adjacent static objects identical to gcc/clang.
  let size := (g.ty.ty.sizeOf? tags).getD 0
  let align := if size >= 16 then max g.align 16 else g.align
  { name := g.name, size := size, align := align, init := g.init,
    isStatic := g.isStatic, readOnly := g.readOnly,
    tls := g.isThreadLocal && opts.tls, isWeak := g.isWeak, sectionName := g.sectionName, isUsed := g.isUsed,
    loc := g.loc }

end C23.IR
