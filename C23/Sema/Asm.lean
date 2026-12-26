/-
  C23.Sema.Asm — GNU inline `asm` statements (phase 2, ELEC-500; docs/PHASE2.md §Inline asm).
  Checks an `AST.AsmStmt` and builds `TAST.TAsm`: constraint letters (`r q a b c d S D x m g`,
  immediates `i n I Z` (a multi-letter constraint such as `rm`/`rq`/`ri` is resolved to its
  first letter that can hold the operand; floats in GPR-class constraints and integers in `x`
  are punned through a scratch slot by the lowering), outputs must be
  lvalues, `m` operands must be lvalues, non-`m` operands must be scalars,
  `i`/`n`/`I`/`Z` inputs must be integer constant expressions (folded to integer constants so
  that lowering sees `Val.imm`), a matching digit must reference an existing non-memory,
  non-read-modify-write output, and
  clobbers must be registers, `xmm0`..`xmm15`, `memory` or `cc`.  `asm goto` targets are
  validated (at least one label, no duplicates, every `%l` reference names one of them) and
  rewritten: the template gains internal dispatch arms that record the taken target in a
  hidden selector output, which the lowering turns into an IR `switch` over the C labels.
  Inputs are converted to rvalues; outputs keep their lvalue form (lowering stores back into it).
  Basic asm (no operands) is passed through verbatim.  Called from `Sema.Stmt.checkStmt`.

  OWNER: task PH2-ASM-FE. CONTRACT STATUS: implemented.
-/
import C23.Sema.Env
import C23.Sema.ConstEval

namespace C23.Sema
open C23.TAST

/-! ## Constraint strings -/

/-- The constraint letters this toolchain understands (docs/PHASE2.md §Inline asm).
    `Q` is the a/b/c/d register class, `t`/`u` the x87 stack top / second entry. -/
private def asmKindLetters : String := "rqabcdQSDxmtugp"

/-- The immediate-constraint letters (`Z` is the x86-64 32-bit zero-extending immediate). -/
private def asmImmLetters : String := "inIZ"

/-- Is `s` a valid asm clobber: a register name (`rax`/`eax`/... , `r8`..`r15`),
    an x87 stack register `st`/`st(0)`..`st(7)`, `xmm0`..`xmm15`, or the special
    `memory`/`cc`? -/
private def validClobber (s : String) : Bool :=
  if s == "memory" || s == "cc" then
    true
  else if s == "st" then
    true
  else if s.startsWith "st(" && s.endsWith ")" && s.length == 5 then
    match s.get? ⟨3⟩ with
    | some c => "01234567".contains c
    | none => false
  else
    let gprs : List String :=
      ["rax", "eax", "ax", "al", "rcx", "ecx", "cx", "cl",
       "rdx", "edx", "dx", "dl", "rbx", "ebx", "bx", "bl", "rsp", "esp", "sp",
       "rbp", "ebp", "bp", "rsi", "esi", "si", "sil", "rdi", "edi", "di", "dil"]
    let r8to15 : List String :=
      (List.range 8).flatMap fun i =>
        let n := "r" ++ toString (i + 8)
        [n, n ++ "d", n ++ "w", n ++ "b"]
    let xmms : List String := (List.range 16).map (fun k => "xmm" ++ toString k)
    gprs.contains s || r8to15.contains s || xmms.contains s

/-- Result of parsing one operand constraint string. -/
private structure AsmCInfo where
  /-- The modifier prefix (`=`, `+`, `&`), kept verbatim for the rewritten constraint. -/
  mods : String
  /-- The kind letters/digits (a multi-letter constraint keeps them all; Sema resolves the
      operand to the first satisfiable one). -/
  kinds : List Char
  /-- `+`: the operand is read and written (read-modify-write output). -/
  rw : Bool
  /-- `&`: early-clobber output (may be written before all inputs are read). -/
  early : Bool

/-- Parse one operand constraint: any number of kind letters/digits (a single-alternative
    multi-letter constraint such as `rm`) plus the `=`/`+`/`&` modifiers.  `isOut` = the operand
    sits in the output position. -/
private def parseAsmConstraint (s : String) (isOut : Bool) (loc : SrcLoc) : SemaM AsmCInfo := do
  if s.isEmpty then semaFail loc "empty asm operand constraint"
  let mut kinds : List Char := []
  let mut mods : String := ""
  let mut rw := false
  let mut early := false
  for ch in s.toList do
    match ch with
    | '=' =>
      if !isOut then semaFail loc s!"asm input constraint '{s}' contains '='"
      if mods.contains '=' || mods.contains '+' then
        semaFail loc s!"asm output constraint '{s}' has both '=' and '+'"
      mods := mods.push ch
    | '+' =>
      if !isOut then semaFail loc s!"asm input constraint '{s}' contains '+'"
      mods := mods.push ch; rw := true
    | '&' =>
      if !isOut then semaFail loc s!"asm input constraint '{s}' contains '&'"
      early := true; mods := mods.push ch
    | _ =>
      unless ch.isDigit || asmKindLetters.contains ch || asmImmLetters.contains ch do
        semaFail loc s!"unsupported asm constraint letter '{ch}' in '{s}'"
      unless kinds.contains ch do kinds := ch :: kinds
  if kinds.isEmpty then semaFail loc s!"asm constraint '{s}' has no constraint letter"
  if isOut then
    unless mods.contains '=' || mods.contains '+' do
      semaFail loc s!"asm output constraint '{s}' lacks '=' or '+'"
    if mods.contains '&' && !mods.contains '=' then
      semaFail loc s!"asm output constraint '{s}' has '&' without '='"
    if kinds.any (fun k => k.isDigit) then
      semaFail loc "an asm output operand cannot use a matching-digit constraint"
    if kinds.any (fun k => asmImmLetters.contains k) then
      semaFail loc "an asm output operand cannot take an immediate constraint"
  return { mods := mods, kinds := kinds, rw := rw, early := early }

/-- Is the expression a bit-field member (§6.7.2.4)? Asm operands cannot be bit-fields. -/
private def isBitField (e : TExpr) : Bool :=
  match e.kind with
  | .member _ _ bf => bf.isSome
  | _ => false

/-- Wide `_BitInt` values live in multi-limb buffers, not registers: reject them as inline-asm
    operands (the register model has no way to move them). -/
private def rejectWideBitInt (ty : QType) (loc : SrcLoc) : SemaM Unit := do
  match ty.ty with
  | .int k => if k.isWideBitInt then semaFail loc "inline asm operand of wide _BitInt is not supported"
  | _ => pure ()

/-- The integer kind of an integer/enum type (for folding `i`/`n`/`I` operands). -/
private def asmIntKind (tags : TagTable) (t : CType) : IntKind :=
  match t with
  | .int k => k
  | .enum id => match tags[id]? with
    | some ti => ti.enumUnderlying.getD .int
    | none => .int
  | _ => .int

/-- Can constraint letter `k` hold an operand of type `t`?  `isMem` = the operand is an lvalue,
    `isConst` = it is an integer constant expression, `isAddr` = it is a link-time address
    constant (`&obj`, a function designator, `&arr[const]`, a string literal).  Floats may use
    GPR-class constraints and integers `x` — the lowering puns them through a scratch slot;
    `f80` is only supported in the x87 constraints `t`/`u`.  `p` takes an rvalue whose VALUE
    is a valid memory address (a pointer or integer), so it never pairs with `isMem`. -/
private def kindCanHoldTy (k : Char) (t : CType) (isMem isConst isAddr : Bool) : Bool :=
  let gprLike :=
    k == 'r' || k == 'q' || k == 'a' || k == 'b' || k == 'c' || k == 'd' || k == 'Q' ||
      k == 'S' || k == 'D' || k == 'g'
  if k == 't' || k == 'u' then
    t.isFloating
  -- a link-time address constant (`&obj`, a function designator, a string literal) is held
  -- by `i` whatever its type: function and array types are not scalar, but they decay to
  -- an address expression before the operand is folded
  else if isAddr && (k == 'i' || k == 'Z' || k == 'p') then
    true
  else if t matches .float .longDouble then
    false
  else if t.isFloating then
    gprLike || k == 'x' || (k == 'm' && isMem)
  else if !t.isScalar then
    isMem && k == 'm'
  else
    gprLike || k == 'x' || k == 'p' ||
      (k == 'm' && isMem) ||
      ((k == 'i' || k == 'n' || k == 'I' || k == 'Z') && isConst) ||
      (k == 'i' && isAddr)

/-- Pick the first kind letter in `kinds` that can hold the operand (digits pass through). -/
private def pickAsmKind (kinds : List Char) (t : CType) (isMem isConst isAddr : Bool) :
    Option Char :=
  match kinds with
  | [] => none
  | k :: ks =>
    if k.isDigit || kindCanHoldTy k t isMem isConst isAddr then
      some k
    else
      pickAsmKind ks t isMem isConst isAddr

/-- Resolve one operand's constraint to the single-letter form the code generator parses:
    a multi-letter constraint (`rm`, `rq`, `ri`, ...) collapses to its first letter that can
    hold the operand, and a float resolved to `g` is punned through a GPR (`r`).  The `=`/`+`/`&`
    modifiers of an output are kept verbatim.  Returns the rewritten constraint string, the
    resolved letter and whether the operand is read-modify-write (`+`). -/
private def resolveAsmConstraint (s : String) (isOut : Bool) (t : CType) (isMem isConst isAddr : Bool)
    (loc : SrcLoc) : SemaM (String × Char × Bool) := do
  let c ← parseAsmConstraint s isOut loc
  let some k := pickAsmKind c.kinds t isMem isConst isAddr |
    if c.kinds.all (fun k => asmImmLetters.contains k) then
      semaFail loc s!"asm operand with constraint '{s}' requires an integer constant expression"
    else
      semaFail loc s!"unsupported asm constraint '{s}' for this operand type"
  let k : Char := if k == 'Z' then 'i' else k
  let k : Char := if t.isFloating && k == 'g' then 'r' else k
  return (c.mods ++ k.toString, k, c.rw)

/-- Check one output operand; `te` is the unconverted operand expression. -/
private def checkAsmOutOperand (te : TExpr) (loc : SrcLoc) : SemaM Unit := do
  unless te.isLvalue do
    semaFail loc "asm output operand must be an lvalue"
  if isBitField te then
    semaFail loc "asm bit-field operands are not supported"
  rejectWideBitInt te.ty loc
  if te.ty.quals.const then
    semaFail loc "asm output operand is read-only"

/-- Build the canonical typed expression for the link-time address constant `sym+off`:
    `&((int *)global)[off]` spelled as `addrOf (member (var (global sym)) off)`.  Lowering folds
    the member over the global and the address-of into `Val.global sym off`, which the inline-asm
    renderer prints as `$sym+off` (or bare under `%c`/`%p`/`%P`). -/
private def addrConstExpr (sym : String) (off : Nat) (ty : QType) (loc : SrcLoc) : TExpr :=
  let obj : TExpr := mkExpr (.var (.global sym)) CType.intT.q loc
  let fld : TExpr := mkExpr (.member obj off none) CType.intT.q loc
  mkExpr (.addrOf fld) ty loc

/-- Is `e` an lvalue that decays to a link-time address: a function designator, a global
    array or a string literal?  `evalAddr?` only sees the already-decayed forms. -/
private def asmDecaysToAddr (e : TExpr) : Bool :=
  match e.kind, e.ty.ty with
  | .var (.global _), .func .. => true
  | .var (.global _), .array .. => true
  | .strLit _, .array .. => true
  | _, _ => false

/-- Check one input operand and return its (converted) operand expression plus the rewritten
    constraint string: memory operands keep the lvalue form (lowering takes its address),
    everything else becomes an rvalue; `i`/`n`/`I`/`Z` inputs are folded to integer constants
    (`i` also accepts link-time address constants, kept as a canonical address expression). -/
private def convAsmInOperand (h : SemaHooks) (tags : TagTable) (op : AST.AsmOperand)
    (nOut : Nat) (outInfos : List (Char × Bool)) (loc : SrcLoc) : SemaM (TExpr × String) := do
  let orig ← h.expr op.e
  if isBitField orig then
    semaFail loc "asm bit-field operands are not supported"
  rejectWideBitInt orig.ty loc
  let isMem := orig.isLvalue
  let isConst := (evalInt? orig).isSome
  -- a function designator, a global array or a string literal is itself a link-time
  -- address constant (it decays to `sym`); `evalAddr?` only sees the decayed forms
  let isAddr := (evalAddr? orig).isSome || asmDecaysToAddr orig
  let (s, k, _) ← resolveAsmConstraint op.constraint false orig.ty.ty isMem isConst isAddr loc
  if k.isDigit then
    let d := k.toNat - '0'.toNat
    match outInfos[d]? with
    | none => semaFail loc s!"asm matching constraint '{k}' has no output operand"
    | some (_, true) =>
      semaFail loc s!"asm matching constraint '{k}' cannot match a read-modify-write output"
    | some ('m', _) =>
      semaFail loc s!"asm matching constraint '{k}' cannot match a memory output"
    | some (ok, false) =>
      -- matching an x87 stack output shares its slot: the input is loaded into that
      -- slot, so it must be a float and takes the output's constraint letter
      if ok == 't' || ok == 'u' then
        unless orig.ty.ty.isFloating do
          semaFail loc s!"asm matching constraint '{k}' to an x87 output needs a float operand"
        return (orig, ok.toString)
      pure ()
  if s == "m" then
    unless orig.isLvalue do
      semaFail loc s!"asm operand with constraint '{s}' must be an lvalue"
    return (orig, s)
  let te ← h.rvalue op.e
  unless te.ty.ty.isScalar do
    semaFail loc s!"asm operand with constraint '{s}' must have scalar type"
  if s == "p" then
    -- `p` takes the operand's VALUE as a valid memory address (a pointer or integer
    -- rvalue, unlike `m` which takes the lvalue itself).  A link-time address constant
    -- folds exactly like an `i` operand; anything else stays an ordinary rvalue that
    -- the code generator loads into a register.
    match evalAddr? te with
    | some (sym, off) =>
      if 0 ≤ off then
        return (addrConstExpr sym off.toNat te.ty te.loc, s)
      semaFail loc s!"asm operand with constraint '{s}' requires a non-negative constant offset"
    | none => return (te, s)
  if s == "i" || s == "n" || s == "I" then
    match evalInt? te with
    | some v =>
      if s == "I" && !(v >= 0 && v <= 31) then
        semaFail loc "asm constraint 'I' requires a constant in the range 0..31"
      return (intConstOf v (asmIntKind tags te.ty.ty) te.loc, s)
    | none =>
      -- `i` also accepts link-time address constants (`&global`, a function designator,
      -- `&array[const]`, ...); `n` stays integer-only (C23 J.1 / gcc docs).
      if s == "i" then
        match evalAddr? te with
        | some (sym, off) =>
          if 0 ≤ off then
            return (addrConstExpr sym off.toNat te.ty te.loc, s)
          semaFail loc s!"asm operand with constraint '{s}' requires a non-negative constant offset"
        | none =>
          semaFail loc s!"asm operand with constraint '{s}' requires a constant expression"
      else
        semaFail loc s!"asm operand with constraint '{s}' requires an integer constant expression"
  return (te, s)

/-- The template modifiers the code generator understands (kept in sync with
    `CG.InlineAsm.substTemplate`). -/
private def asmModLetters : String := "bwkqhcPnap"

/-- The internal local-label prefix of the goto dispatch arms appended to an `asm goto`
    template.  `%=` expands to a per-instance number in the code generator, so two `asm goto`
    statements in one function never share an arm label. -/
private def asmLblPfx : String := ".Lasmg%=_"

/-- The dispatch arms appended to an `asm goto` template: a hidden selector output (operand
    number `selIdx`) is set to 0 on the fallthrough path and to `k+1` in the arm of target `k`;
    every path converges at the internal exit label, so the code generator's output write-backs
    and callee-saved restores run on taken and fallthrough paths alike.  The lowering turns the
    selector into an IR `switch` over the C labels. -/
private def asmGotoArms (tmpl : String) (nLabels selIdx : Nat) : String :=
  let sel := "%" ++ toString selIdx
  tmpl ++ "\n\tmovl $0, " ++ sel ++ "\n\tjmp " ++ asmLblPfx ++ "x" ++
    (List.range nLabels).foldl (fun acc i =>
      acc ++ "\n" ++ asmLblPfx ++ toString i ++ ":\n\tmovl $" ++ toString (i + 1) ++
        ", " ++ sel ++ "\n\tjmp " ++ asmLblPfx ++ "x") "" ++
    "\n" ++ asmLblPfx ++ "x:"

/-- Check the extended-asm template's `%` references and rewrite `asm goto` label references:
    `%l@var{n}` (label operands are numbered after the outputs and inputs, with a read-write
    `+` output also occupying the input number of its implicit initial value, as in gcc) and
    `%l[@var{name}]` become the dispatch-arm label `.Lasmg%=_@var{k}` of target `k`.  Input
    operand numbers are shifted by one in `asm goto` (the hidden selector output is inserted as
    the last output, so it occupies the first label operand's slot).  A `%` followed by a letter
    that is neither an operand number nor a known modifier is rejected (gcc: "operand number
    missing after %-letter"); a `%a` (address-form) reference needs an operand gcc accepts
    there — `p`, `r`, or `i` (a memory operand like `m` is rejected). -/
private def checkAsmText (tmpl : String) (nOut nIn nRW : Nat) (outLetters : List Char)
    (labels : List String) (ins : List TAsmOperand) (loc : SrcLoc) : SemaM String := do
  let inEnd := nOut + nIn
  let lblBase := inEnd + nRW
  let cs := tmpl.toList
  let mut i := 0
  let mut out := ""
  while i < cs.length do
    let c := cs[i]!
    if c != '%' then
      out := out.push c
      i := i + 1
    else if i + 1 >= cs.length then
      out := out.push '%'   -- a trailing literal '%' is kept as-is
      i := i + 1
    else
      let c1 := cs[i + 1]!
      if c1 == '%' || c1 == '=' then
        out := out.push '%'
        out := out.push c1
        i := i + 2
      else if c1 == 'l' then
        -- a label reference: `%l<digits>` or `%l[name]`
        if i + 2 < cs.length && cs[i + 2]! == '[' then
          match (cs.drop (i + 3)).findIdx? (· == ']') with
          | none => semaFail loc "missing ']' after label name in asm goto template"
          | some k =>
            let name := String.mk ((cs.drop (i + 3)).take k)
            match labels.findIdx? (· == name) with
            | none => semaFail loc s!"unknown label '{name}' in asm goto template"
            | some idx =>
              out := out ++ asmLblPfx ++ toString idx
              i := i + 4 + k
        else
          let ds := (cs.drop (i + 2)).takeWhile (·.isDigit)
          if ds.isEmpty then
            semaFail loc "missing label number or name after %l"
          let n := (String.mk ds |>.toNat?.getD 0)
          if n < lblBase || lblBase + labels.length <= n then
            semaFail loc s!"asm goto label number %{n} out of range"
          out := out ++ asmLblPfx ++ toString (n - lblBase)
          i := i + 2 + ds.length
      else if c1 == '[' then
        match (cs.drop (i + 2)).findIdx? (· == ']') with
        | some j =>
          out := out ++ String.mk (cs.take (i + 2 + j + 1) |>.drop i)
          i := i + 2 + j + 1
        | none =>
          out := out ++ String.mk (cs.drop i)
          i := cs.length
      else if c1.isDigit then
        let ds := (cs.drop (i + 1)).takeWhile (·.isDigit)
        let n := (String.mk ds |>.toNat?.getD 0)
        if !labels.isEmpty && nOut <= n && n < inEnd then
          out := out ++ "%" ++ toString (n + 1)
        else
          out := out ++ "%" ++ String.mk ds
        i := i + 1 + ds.length
      else
        let ds := (cs.drop (i + 2)).takeWhile (·.isDigit)
        if ds.isEmpty then
          semaFail loc "operand number missing after %-letter"
        let n := (String.mk ds |>.toNat?.getD 0)
        if c1 == 'a' then
          let ok :=
            if n < nOut then
              outLetters[n]? == some 'p'
            else
              match ins[n - nOut]? with
              | none => true   -- an out-of-range number is the code generator's error
              | some op =>
                op.constraint == "p" || op.constraint == "r" || op.constraint == "i"
                -- "m" (and other letters) are rejected, as in gcc
          unless ok do
            semaFail loc "invalid constraints for operand"
        -- shift input operand numbers: the hidden selector output is inserted as the last
        -- output, so every input's number moves up by one
        if !labels.isEmpty && nOut <= n && n < inEnd then
          out := out ++ "%" ++ String.mk [c1] ++ toString (n + 1)
        else
          out := out ++ "%" ++ String.mk [c1] ++ String.mk ds
        i := i + 2 + ds.length
  return out

/-- Check an asm statement (GNU extension; docs/PHASE2.md §Inline asm). -/
def checkAsmStmt (h : SemaHooks) (a : AST.AsmStmt) (loc : SrcLoc) : SemaM TStmt := do
  unless a.isGoto || a.labels.isEmpty do
    semaFail loc "asm label operands require the goto qualifier"
  if a.isGoto && a.labels.isEmpty then
    semaFail loc "asm goto requires at least one label"
  unless a.labels.isEmpty do
    let mut seen : List String := []
    for l in a.labels do
      if seen.contains l then
        semaFail loc s!"duplicate asm goto label '{l}'"
      seen := l :: seen
  if a.basic then
    return TStmt.asm { template := a.template, outputs := [], inputs := [],
                       clobbers := a.clobbers, labels := [], isVolatile := a.isVolatile,
                       basic := true, loc := loc }
  for cl in a.clobbers do
    unless validClobber cl do
      semaFail loc s!"invalid asm clobber '{cl}'"
  let mut outs : List TAsmOperand := []
  let mut outInfos : List (Char × Bool) := []
  for op in a.outputs do
    let e ← h.expr op.e
    let (s, k, rw) ← resolveAsmConstraint op.constraint true e.ty.ty true false false loc
    if s == "p" then
      -- `p` (a valid memory ADDRESS) is input-only: an output needs `m` or a register
      -- class, matching gcc's `invalid constraints for operand`
      semaFail loc "invalid constraints for operand"
    checkAsmOutOperand e loc
    outs := { name := op.name, constraint := s, e := e } :: outs
    outInfos := (k, rw) :: outInfos
  let outDecls := outInfos.reverse
  let mut insAcc : List TAsmOperand := []
  for op in a.inputs do
    let p ← convAsmInOperand h (← get).tags op a.outputs.length outDecls loc
    insAcc := { name := op.name, constraint := p.2, e := p.1 } :: insAcc
  let ins := insAcc.reverse
  let finalTmpl ← checkAsmText a.template a.outputs.length a.inputs.length
    (outDecls.filter (·.2) |>.length) (outDecls.map (·.1)) a.labels ins loc
  -- x87 stack rule (gcc "x86 Floating-Point asm Operands"): `t`/`u` outputs occupy the
  -- stack top down in declaration order, so a `u` output needs a preceding `t` output,
  -- and an input sharing an output's slot must use a matching-digit constraint
  let x87Slot (k : Char) : Option Nat := match k with | 't' => some 0 | 'u' => some 1 | _ => none
  let slots : List (Nat × Nat) :=
    (outDecls.zip (List.range outDecls.length)).filterMap
      (fun p => x87Slot p.1.1 |>.map (fun q => (p.2, q)))
  let outPos := slots.map (·.2)
  unless outPos.isEmpty || outPos == (List.range outPos.length) do
    if outPos.contains 1 && !outPos.contains 0 then
      semaFail loc "output registers must be grouped at top of stack"
    semaFail loc "'asm' operand has impossible constraints"
  let inX : List (Nat × Nat × Bool) :=
    (ins.zip (List.range ins.length)).filterMap fun p =>
      match x87Slot (p.1.constraint.toList.head?.getD 'r') with
      | none => none
      | some q =>
        let wasDigit := (a.inputs[p.2]!.constraint.toList.head?.getD 'r').isDigit
        some (p.2, q, wasDigit)
  if inX.any (fun p => inX.any (fun r => p != r && p.2.1 == r.2.1)) then
    semaFail loc "'asm' operand has impossible constraints"
  for (_idx, q, wasDigit) in inX do
    unless wasDigit do
      match slots.find? (fun e => e.2 == q) with
      | some (d, _) =>
        if outDecls[d]!.2 then
          semaFail loc "'asm' operand has impossible constraints"
        else
          semaFail loc s!"output operand {d} must use '&' constraint"
      | none => pure ()
  let tmpl :=
    if a.isGoto then
      asmGotoArms finalTmpl a.labels.length a.outputs.length
    else
      finalTmpl
  for l in a.labels do
    modifyFn fun f => { f with labelsUsed := (l, loc) :: f.labelsUsed }
  return TStmt.asm { template := tmpl, outputs := outs.reverse, inputs := ins,
                     clobbers := a.clobbers, labels := a.labels,
                     isVolatile := a.isVolatile || a.isGoto, basic := false, loc := loc }

end C23.Sema
