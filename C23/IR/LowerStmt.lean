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

/-- One link of a wide `_BitInt` switch chain: a single case value or a GNU case range. -/
private inductive WideCase where
  /-- `case c:` — branch to the case body on equality. -/
  | ws (c : Int) (l : Label)
  /-- `case lo ... hi:` — branch to the range body when `lo <= v <= hi`. -/
  | wr (lo hi : Int) (l : Label)

/-- One link of a wide `_BitInt` switch chain: compare `v` against the case constant `c` via
    `__c23_bitint_cmp` and branch to the case body `l` on equality, else fall through to
    `next`. -/
private def wideCaseLink (v : Val) (k : IntKind) (c : Int) (l next : Label) :
    LowerM Unit := do
  let cst ← wideTempOf k
  storeWideConst cst k.limbs c
  let eq ← callOf "cmp" ([Arg.scalar .i64 v, Arg.scalar .i64 cst] ++ flagsOf k) .i32
  let z ← freshVReg
  emit (Inst.cmp z .eq .i32 eq (.imm 0))
  terminate (.br (.reg z) l next)

/-- One link of a wide `_BitInt` switch chain for a GNU case range: branch to the range body
    `l` when `lo <= v <= hi` (two `__c23_bitint_cmp` calls, results and-ed), else fall through
    to `next`. -/
private def wideRangeLink (v : Val) (k : IntKind) (lo hi : Int) (l : Label) (next : Label) :
    LowerM Unit := do
  let clo ← wideTempOf k
  storeWideConst clo k.limbs lo
  let r1 ← callOf "cmp" ([Arg.scalar .i64 v, Arg.scalar .i64 clo] ++ flagsOf k) .i32
  let ge ← freshVReg
  emit (Inst.cmp ge .sge .i32 r1 (.imm 0))
  let chi ← wideTempOf k
  storeWideConst chi k.limbs hi
  let r2 ← callOf "cmp" ([Arg.scalar .i64 v, Arg.scalar .i64 chi] ++ flagsOf k) .i32
  let le ← freshVReg
  emit (Inst.cmp le .sle .i32 r2 (.imm 0))
  let both ← emitBin .i32 .and (.reg ge) (.reg le)
  terminate (.br (.reg both) l next)

/-- The comparison chain of a wide `_BitInt` switch: per entry, continue into its chain block
    and emit the compare-and-branch link; the last link falls through to `next`. -/
private def wideSwitchChain (v : Val) (k : IntKind) (entries : List WideCase)
    (cls : List Label) (next : Label) : LowerM Unit := do
  match entries, cls with
  | en :: rest, cl :: restL =>
      let linkNext := match restL with | nl :: _ => nl | [] => next
      continueAt cl
      match en with
      | .ws c l => wideCaseLink v k c l linkNext
      | .wr lo hi l => wideRangeLink v k lo hi l linkNext
      wideSwitchChain v k rest restL next
  | _, _ => pure ()

/-- The GNU case ranges of one `switch` body in source order.  A `.caseRange` body IS descended
    into: further case labels of this switch may follow it (`case 1 ... 2: case 4 ... 6:`).
    The bodies of nested `switch` statements belong to them, so they are not descended into. -/
private partial def collectCaseRanges (s : TStmt) : List (Int × Int) :=
  match s with
  | .caseRange lo hi b => (lo, hi) :: collectCaseRanges b
  | .compound items => items.flatMap collectCaseRanges
  | .case_ _ b | .default_ b | .label _ b => collectCaseRanges b
  | .if_ _ t e =>
    collectCaseRanges t ++ (match e with | some e => collectCaseRanges e | none => [])
  | .while_ _ b | .doWhile b _ => collectCaseRanges b
  | .for_ init _ _ b =>
    (match init with | some i => collectCaseRanges i | none => []) ++ collectCaseRanges b
  | _ => []   -- nested `switch_` (its ranges are its own), expressions, jumps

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
      -- -g (L3-DBG3-DIE): spill the VLA's address into a pointer slot (the variable DIE's
      -- `DW_AT_location` loads it) and the element count into an artificial `__vla_count`
      -- slot (the array record's `DW_AT_count` expression loads it).  Debug info only:
      -- address resolution checks `localAddr` (the alloca vreg) first, so the extra
      -- `localSlot` entries never change codegen.
      if (← get).opts.debug then
        match lv.ty.ty with
        | .array aty _ =>
          let ps ← newSlot 8 8
          emit (.store .i64 (.slot ps 0) (.reg d))
          modify fun s => { s with localSlot := s.localSlot.insert id ps }
          match aty.ty.sizeOf? st.tags with
          | some es =>
            if es > 0 then
              let cnt ← match sz with
                | .imm n => pure (.imm (n / (es : Int)))
                | _ => do
                  let d2 ← freshVReg
                  emit (.bin d2 .udiv .i64 sz (.imm (es : Int)))
                  pure (.reg d2)
              let cs ← newSlot 8 8
              emit (.store .i64 (.slot cs 0) cnt)
              modify fun s =>
                { s with localSlot := s.localSlot.insert (s.locals.size + id) cs }
          | none => pure ()
        | _ => pure ()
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
      match wideOf? e.ty with
      | some k =>
        -- a wide `_BitInt` return crosses the call boundary limb-exact: hand the caller a
        -- fresh boundary-canonical copy (padding above bit N-1 zeroed, clang's canonical
        -- form) instead of the object itself, whose padding may be sign-extended — and
        -- without modifying the original object
        let addr ← h.addr e
        let v ← wideBoundaryOf k addr
        terminate (.ret (some v))
      | none =>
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
    let defL ← freshLabel
    let endL ← freshLabel
    -- GNU case ranges: one guard block per range, chained after the single-case dispatch.
    -- Empty ranges (`lo > hi`) can never be dispatched to (no value satisfies `x >= lo && x <= hi`),
    -- so they take no part in the dispatch map or the guard chain — otherwise an empty range
    -- sharing its lower bound with a real case would steal that case's label.
    let rngs := collectCaseRanges body
    let live := rngs.filter (fun p => p.1 ≤ p.2)
    let rngTgt ← live.mapM (fun _ => freshLabel)
    let next := if hasDefault then defL else endL
    match wideOf? e.ty with
    | some k =>
      -- wide `_BitInt` switch: a chain of `__c23_bitint_cmp` + branch, one link per case/range.
      let labels ← cases.mapM (fun _ => freshLabel)
      modify fun s => { s with
        switchCases := (Array.mk (cases.zip labels ++ (live.zip rngTgt).map (fun p => (p.1.1, p.2)))) :: s.switchCases,
        switchDefault := (if hasDefault then some defL else none) :: s.switchDefault,
        breakTargets := endL :: s.breakTargets }
      let entries := (cases.zip labels).map (fun p => WideCase.ws p.1 p.2) ++
                     (live.zip rngTgt).map (fun p => WideCase.wr p.1.1 p.1.2 p.2)
      let chainLs ← entries.mapM (fun _ => freshLabel)
      let first := match chainLs with | l :: _ => l | [] => next
      terminate (.jmp first)
      wideSwitchChain v k entries chainLs next
    | none =>
      let ty ← tyOf e.loc e.ty
      let signed := match e.ty.ty with | .int k => k.isSigned | _ => true
      let labels ← cases.mapM (fun _ => freshLabel)
      modify fun s => { s with
        switchCases := (Array.mk (cases.zip labels ++ (live.zip rngTgt).map (fun p => (p.1.1, p.2)))) :: s.switchCases,
        switchDefault := (if hasDefault then some defL else none) :: s.switchDefault,
        breakTargets := endL :: s.breakTargets }
      let guardLs ← live.mapM (fun _ => freshLabel)
      let guard0 := match guardLs with | l :: _ => l | [] => next
      terminate (.switch v ty (cases.zip labels) guard0)
      -- the range guard chain: `x >= lo && x <= hi` per range, then the next guard/default
      let guards := guardLs.toArray
      let tgts := rngTgt.toArray
      let rs := live.toArray
      for i in [0:rs.size] do
        startBlock guards[i]!
        let (lo, hi) := rs[i]!
        let ge ← freshVReg
        emit (Inst.cmp ge (if signed then CmpOp.sge else CmpOp.uge) ty v (.imm lo))
        let le ← freshVReg
        emit (Inst.cmp le (if signed then CmpOp.sle else CmpOp.ule) ty v (.imm hi))
        let both ← emitBin .i32 .and (.reg ge) (.reg le)
        let nxt := match guards[i+1]? with | some l => l | none => next
        terminate (.br (.reg both) tgts[i]! nxt)
    h.stmt body
    modify fun s => { s with switchCases := s.switchCases.drop 1,
                             switchDefault := s.switchDefault.drop 1,
                             breakTargets := s.breakTargets.drop 1 }
    terminate (.jmp endL)
    continueAt endL
  | .caseRange lo hi s =>
    match (← get).switchCases.head? with
    | none => lowerFail {} "internal: case range outside switch"
    | some cs =>
      if lo > hi then
        -- Empty range: nothing can dispatch to it (it is excluded from the dispatch map and
        -- the guard chain), so it is entered by fallthrough only — give it its own fresh
        -- block instead of the label keyed by `lo`, which may belong to a real case.
        let l ← freshLabel
        startBlock l
        h.stmt s
      else
        match cs.find? (fun p => p.1 == lo) with
        | some (_, l) => startBlock l; h.stmt s
        | none => lowerFail {} "internal: unknown case range"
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
          -- aggregate value: copy the object byte-wise.  A wide `_BitInt` rvalue is
          -- materialized into a temporary limb buffer whose address `h.expr` returns
          -- (the expression itself is not an lvalue, so `h.addr` would fail).
          let src ← if (wideOf? e.ty).isSome then h.expr e else h.addr e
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
  -- L3-DBG2 (`-g` only): debug info for the function itself and every named local/param.
  -- Compiler-generated objects (empty or `.`-prefixed names) carry no debug info; VLA and
  -- other address-taken-without-slot locals have no slot and get no location.
  let dbgVars : Array DbgLocal :=
    if opts.debug then
      let named := (List.range f.locals.size).toArray.filterMap (fun id =>
        let lv := f.locals[id]!
        if lv.name.isEmpty || lv.name.startsWith "." then none
        else some { slot := st.localSlot[id]?, name := lv.name, ty := lv.ty,
                    isParam := lv.isParam, line := lv.loc.line,
                    -- L3-DBG3-TYPEDEF2 (ELEC-500 MAN121): typedef name for `-g` only
                    tyName := lv.tyName })
      -- VLA helper variables (L3-DBG3-DIE): the artificial `__vla_count` spills — the
      -- array records' `DW_AT_count` expressions load them (`Asm.Dwarf` matches them by
      -- name prefix and marks them `DW_AT_artificial`).  Their slots live under the
      -- synthetic keys `f.locals.size + id` the decl path inserted.
      let counts := (List.range f.locals.size).toArray.filterMap (fun id =>
        match st.localSlot[(f.locals.size + id)]? with
        | some slot =>
          let lv := f.locals[id]!
          some { slot := some slot, name := "__vla_count" ++ toString id, ty := lv.ty,
                 isParam := false, line := lv.loc.line }
        | none => none)
      named ++ counts
    else #[]
  pure { name := f.name, params := params, ret := retKind, variadic := variadic,
         dbgTy := if opts.debug then some f.ty else none, dbgVars := dbgVars,
         -- L3-DBG3-TYPEDEF2 (ELEC-500 MAN121): typedef name of the return type for `-g` only
         dbgRetTyName := if opts.debug then f.retTyName else none,
         blocks := st.blocks, slots := st.slots, isStatic := f.isStatic, numVRegs := st.nextVReg,
         isWeak := f.isWeak, sectionName := f.sectionName, alignment := f.alignment, isUsed := f.isUsed,
         isInline := f.isInline, noinline := f.noinline, alwaysInline := f.alwaysInline,
         isConstructor := f.isConstructor, isDestructor := f.isDestructor, ctorPriority := f.ctorPriority, dtorPriority := f.dtorPriority, loc := f.loc }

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
    -- L3-DBG2 (`-g` only): compiler-generated objects (string literals, compound
    -- literals, `__func__` arrays) carry no debug type.
    dbgTy := if opts.debug && !g.name.startsWith "." && !g.name.startsWith "__func__." then
      some g.ty else none,
    -- L3-DBG3-TYPEDEF2 (ELEC-500 MAN121): typedef name of the object for `-g` only
    dbgTyName := if opts.debug then g.tyName else none,
    loc := g.loc }

end C23.IR
