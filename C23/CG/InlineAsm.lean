/-
  C23.CG.InlineAsm — code generation for `IR.Inst.asm` (phase 2, ELEC-500; docs/PHASE2.md §Inline asm).
  Chooses physical registers for the register operands (constraints `r`, `q`, `a`, `b`, `c`, `d`,
  `S`, `D`, `x`, matching digits, `=`/`+`/`&` modifiers), materialises memory operands (`m`) and
  immediates (`i`, `n`), substitutes the template (`%0`, `%[name]`, `%b0 %w0 %k0 %q0 %h0`, `%c0`,
  `%%`, `%=`), parses the result with `Asm.parseAsm` and emits: moves of the inputs into their
  registers, `Instr.asmUses`, the parsed instructions, `Instr.asmDefs` (outputs + clobbers +
  `"memory"`/`"cc"`), moves of the outputs into their vregs. Basic asm is emitted verbatim.

  An `asm goto` block arrives with the dispatch arms the front end appended to its template and
  a hidden selector output as its last operand (0 on the fallthrough path, k+1 in the arm of
  target k); the lowering turns the selector into the IR `switch` over the C labels.

  Register allocation keeps every virtual register out of the physical registers the asm touches:
  `Instr.asmUses` marks them read before the body and `Instr.asmDefs` written after it, and
  register allocation treats both as fixed positions. Operand registers are picked from the
  caller-saved pool (the spill scratch pair %r10/%r11 is reserved); a callee-saved operand
  register (`b` → %rbx) is saved/restored around the block with `push`/`pop`.
-/
import C23.CG.Monad
import C23.CG.ISelFloat
import C23.Asm.Parse
import C23.Asm.Print

namespace C23.CG
open C23.X86

/-- Lift a pure stage result into the selection monad. -/
def liftC {α : Type} (r : CResult α) : MBuilder α :=
  match r with
  | .ok v => pure v
  | .error d => throw d

/-! ### Constraints -/

/-- What one operand constraint asks for (docs/PHASE2.md §7 of the manual contract). -/
inductive AsmCKind where
  /-- `r`, `q`, `g` (register chosen) -/
  | gpr
  /-- `x` (SSE register) -/
  | xmm
  /-- `m` (memory operand) -/
  | mem
  /-- `i`, `n` (immediate) -/
  | imm
  /-- `a` `b` `c` `d` `S` `D` (fixed register) -/
  | fixed (r : Reg)
  /-- `Q` (the a/b/c/d register class, register chosen) -/
  | abcd
  /-- `t`/`u` (x87 stack top / second entry; the operand is a memory reference the
      code generator loads onto / stores off the x87 stack) -/
  | x87 (pos : Nat)
  /-- `0`.. matching digit constraint (inputs only) -/
  | matchOf (n : Nat)
  /-- `g`: register, memory or immediate — decided from the operand -/
  | general
  deriving Repr, BEq, Inhabited

structure AsmC where
  kind : AsmCKind := .general
  rw : Bool := false
  early : Bool := false

/-- Parse one operand constraint string. -/
def parseAsmC (s : String) (isOut : Bool)  : MBuilder AsmC := do
  if s.isEmpty then cgFail "empty asm operand constraint"
  let mut c : AsmC := { kind := .general }
  let mut sawOut := false
  let mut nKind := 0
  for ch in s.toList do
    match ch with
    | '=' =>
      if !isOut then cgFail s!"asm input constraint '{s}' contains '='"
      sawOut := true
    | '+' =>
      if !isOut then cgFail s!"asm input constraint '{s}' contains '+'"
      sawOut := true; c := { c with rw := true }
    | '&' =>
      if !isOut then cgFail s!"asm input constraint '{s}' contains '&'"
      c := { c with early := true }
    | _ =>
      let k : Option AsmCKind :=
        match ch with
        | 'r' | 'q' => some .gpr
        | 'x' => some .xmm
        | 'm' => some .mem
        | 'p' => some .general
        | 'Q' => some .abcd
        | 't' => some (.x87 0)
        | 'u' => some (.x87 1)
        | 'i' | 'n' | 'I' => some .imm
        | 'g' => some .general
        | 'a' => some (.fixed .rax)
        | 'b' => some (.fixed .rbx)
        | 'c' => some (.fixed .rcx)
        | 'd' => some (.fixed .rdx)
        | 'S' => some (.fixed .rsi)
        | 'D' => some (.fixed .rdi)
        | _ => if ch.isDigit then some (.matchOf (ch.toNat - '0'.toNat)) else none
      match k with
      | none => cgFail s!"unsupported asm constraint letter '{ch}' (constraint '{s}')"
      | some k' =>
        nKind := nKind + 1
        if nKind > 1 then
          cgFail s!"multiple alternatives in asm constraint '{s}' are not supported"
        c := { c with kind := k' }
  if isOut && !sawOut then cgFail s!"asm output constraint '{s}' lacks '=' or '+'"
  if isOut then
    match c.kind with
    | .imm => cgFail "an asm output operand cannot take an immediate constraint"
    | .matchOf _ => cgFail "an asm output operand cannot use a matching-digit constraint"
    | _ => pure ()
  return c

/-- Decide what an operand with constraint kind `k` becomes. -/
def resolveKind (isOut : Bool) (k : AsmCKind) (op : IR.AsmOperand)  : MBuilder AsmCKind := do
  match k with
  | .general =>
      if op.ty.isFloat then cgFail "a float asm operand requires the 'x' constraint"
      if op.ty == .f80 then cgFail "f80 asm operands are not supported"
      if op.addr.isSome && op.dst.isNone then
        return .mem
      if op.addr.isSome then
        return .gpr
      match op.val with
      | some (.imm _) => return .imm
      -- a `p` operand folded to a link-time address constant renders in place
      -- (`sym+off(%rip)` under `%a`, `$sym+off` bare), like an immediate
      | some (.global _ _) => return .imm
      | some _ => return .gpr
      | none => cgFail "asm operand has no value"
  | .imm =>
      if op.ty.isFloat then cgFail "a float asm operand cannot be an immediate"
      return .imm
  | .mem => return .mem
  | .abcd =>
      if op.ty.isFloat then cgFail "a float asm operand requires the 'x' constraint"
      if op.ty == .f80 then cgFail "f80 asm operands are not supported"
      return .abcd
  | .x87 pos =>
      if !op.ty.isFloat then cgFail "the 't'/'u' asm constraints need a float operand"
      return .x87 pos
  | .xmm =>
      if !op.ty.isFloat then cgFail "the 'x' asm constraint needs a float operand"
      if op.ty == .f80 then cgFail "f80 asm operands are not supported"
      return .xmm
  | .gpr | .fixed _ =>
      if op.ty.isFloat then cgFail "a float asm operand requires the 'x' constraint"
      return k
  | .matchOf _ => return k

/-- One inline-asm operand after constraint analysis and register assignment. -/
structure AOp where
  kind : AsmCKind
  rw : Bool := false
  early : Bool := false
  ty : IR.Ty
  name : Option String := none
  dst : Option IR.VReg := none
  val : Option IR.Val := none
  addr : Option IR.Val := none
  /-- assigned physical GPR: the operand register, or the address register of a memory operand -/
  reg : Option Reg := none
  /-- assigned xmm number -/
  xreg : Option Nat := none
deriving Inhabited

/-- Register pool for inline-asm operands: caller-saved, without the spill scratch pair
    (%r10/%r11 are reserved for spilling) and without callee-saved registers (a callee-saved
    operand register would need a save/restore we only do for fixed letters).  Seven entries:
    gcc can allocate six or more `r` operands (e.g. five inputs plus one output), which a
    five-register pool cannot. -/
def asmRegPool : List Reg := [.rax, .rcx, .rdx, .rsi, .rdi, .r8, .r9]

/-- Assign physical registers to every operand that needs one. -/
def assignAsmRegs (nOut : Nat) (ops : Array AOp) (cregs : List Reg) (cxmms : List Nat) :
    MBuilder (Array AOp) := do
  let pool := asmRegPool
  let xmmPool : List Nat := List.range 15   -- xmm15 is the spill scratch
  let mut regs : List Reg := []
  let mut usedX : List Nat := []
  let mut ops := ops
  -- fixed letters first
  for i in [0:ops.size] do
    match ops[i]!.kind with
    | .fixed r =>
        if regs.contains r || cregs.contains r then
          cgFail s!"asm operands/clobbers conflict on %{r.name}"
        ops := ops.set! i { ops[i]! with reg := some r }
        regs := r :: regs
    | _ => pure ()
  -- `Q` operands first: the a/b/c/d register class (gcc's QI/FI class for %h etc.)
  -- must claim its registers before the general pool (which overlaps on a/c/d) runs
  for i in [0:ops.size] do
    if ops[i]!.kind matches .abcd then
      let r := [.rax, .rcx, .rdx, .rbx].find? (fun r => !regs.contains r && !cregs.contains r)
      match r with
      | some r =>
          ops := ops.set! i { ops[i]! with reg := some r }
          regs := r :: regs
      | none => cgFail "inline asm ran out of a/b/c/d registers"
  -- gpr operands
  for i in [0:ops.size] do
    if ops[i]!.kind matches .gpr then
      let r := pool.find? (fun r => !regs.contains r && !cregs.contains r)
      match r with
      | some r =>
          ops := ops.set! i { ops[i]! with reg := some r }
          regs := r :: regs
      | none => cgFail "inline asm ran out of general registers"
  -- memory operands with a register-held address
  for i in [0:ops.size] do
    if (ops[i]!.kind matches .mem) || (ops[i]!.kind matches .x87 _) then
      match ops[i]!.addr with
      | some (.global _ _) => pure ()   -- rendered as sym(%rip), no register
      | _ =>
        let r := pool.find? (fun r => !regs.contains r && !cregs.contains r)
        match r with
        | some r =>
            ops := ops.set! i { ops[i]! with reg := some r }
            regs := r :: regs
        | none => cgFail "inline asm ran out of address registers"
  -- SSE operands
  for i in [0:ops.size] do
    if ops[i]!.kind matches .xmm then
      let k := xmmPool.find? (fun k => !usedX.contains k && !cxmms.contains k)
      match k with
      | some k =>
          ops := ops.set! i { ops[i]! with xreg := some k }
          usedX := k :: usedX
      | none => cgFail "inline asm ran out of SSE registers"
  -- matching digit constraints share the referenced output's register
  for i in [0:ops.size] do
    if let .matchOf n := ops[i]!.kind then
      if n >= nOut then
        cgFail s!"asm matching constraint '{n}' has no output operand"
      let tgt := ops[n]!
      match tgt.reg with
      | some r => ops := ops.set! i { ops[i]! with reg := some r }
      | none => cgFail "asm matching constraint to a non-register output"
  return ops

/-! ### Clobbers -/

/-- Register named by an asm clobber string (`"rax"`, `"eax"`, `"al"`, ...). -/
def regClobber (s : String) : Option Reg :=
  match s with
  | "rax" | "eax" | "ax" | "al" => some .rax
  | "rcx" | "ecx" | "cx" | "cl" => some .rcx
  | "rdx" | "edx" | "dx" | "dl" => some .rdx
  | "rbx" | "ebx" | "bx" | "bl" => some .rbx
  | "rsp" | "esp" | "sp" => some .rsp
  | "rbp" | "ebp" | "bp" => some .rbp
  | "rsi" | "esi" | "si" | "sil" => some .rsi
  | "rdi" | "edi" | "di" | "dil" => some .rdi
  | "r8" | "r8d" | "r8w" | "r8b" => some .r8
  | "r9" | "r9d" | "r9w" | "r9b" => some .r9
  | "r10" | "r10d" | "r10w" | "r10b" => some .r10
  | "r11" | "r11d" | "r11w" | "r11b" => some .r11
  | "r12" | "r12d" | "r12w" | "r12b" => some .r12
  | "r13" | "r13d" | "r13w" | "r13b" => some .r13
  | "r14" | "r14d" | "r14w" | "r14b" => some .r14
  | "r15" | "r15d" | "r15w" | "r15b" => some .r15
  | _ => none

/-- SSE register named by an asm clobber string (`"xmm0"`..`"xmm15"`). -/
def xmmClobber (s : String) : Option Nat :=
  if s.startsWith "xmm" then
    let d := s.drop 3
    if !d.isEmpty && d.toList.all (·.isDigit) then some d.toNat! else none
  else none

/-- Insert into a list without duplicates. -/
def insertND {α : Type} [BEq α] (x : α) (l : List α) : List α :=
  if l.contains x then l else x :: l

/-- Parse the clobber list into defined registers (`"memory"`/`"cc"` need no register). -/
def parseClobbers (cs : List String) : MBuilder (List Reg × List Nat) := do
  let mut regs : List Reg := []
  let mut xmms : List Nat := []
  for c in cs do
    if c == "memory" || c == "cc" then
      continue
    match regClobber c with
    | some r =>
      if regs.contains r then cgFail s!"asm clobbers mention %{r.name} twice"
      regs := r :: regs
    | none =>
      match xmmClobber c with
      | some k =>
        if xmms.contains k then cgFail s!"asm clobbers mention xmm{k} twice"
        xmms := k :: xmms
      | none => cgFail s!"unknown asm clobber '{c}'"
  return (regs, xmms)

/-! ### Template substitution -/

/-- `+off` / `-off` / empty addend of a symbol reference. -/
def symAddend (a : Int) : String :=
  if a == 0 then "" else if a > 0 then s!"+{a}" else s!"-{-a}"

/-- `sym(%rip)`, `sym+off(%rip)` or `sym-off(%rip)`. -/
def globalMemStr (s : String) (a : Int) : String := s!"{s}{symAddend a}(%rip)"

/-- The memory-reference string of an operand that carries an address (`m`/`t`/`u`
    operands): a global renders as `sym(%rip)`, anything else as `(%reg)` through its
    address register. -/
def memStrOf (o : AOp) : MBuilder String := do
  match o.addr with
  | some (.global s a) => pure (globalMemStr s a)
  | some _ =>
    match o.reg with
    | some r => pure s!"({r.at .w64})"
    | none => cgFail "asm memory operand has no address register"
  | none => cgFail "asm memory operand has no address"

/-- Render one operand of the template, with an optional `%` size/punctuation modifier. -/
def renderAOp (o : AOp) (mod : Option Char) : MBuilder String := do
  let x87 : Option Nat := match o.kind with | .x87 pos => some pos | _ => none
  if o.kind == .mem then
    memStrOf o
  else if x87.isSome then
    pure s!"%st({x87.get!})"
  else if mod == some 'a' then
    match o.reg with
    | some r => pure s!"({r.at .w64})"
    | none =>
      match o.val with
      | some (.imm v) => pure s!"{v}"
      | some (.global s a) => pure (globalMemStr s a)
      | _ => cgFail "asm operand has no address form"
  else
    match o.reg with
    | some r =>
      if mod == some 'h' then
        match r with
        | .rax => pure "%ah" | .rcx => pure "%ch" | .rdx => pure "%dh" | .rbx => pure "%bh"
        | _ => cgFail s!"asm operand %{r.name} has no high-byte form"
      else
        let w : Width := match mod with
          | some 'b' => .w8 | some 'w' => .w16 | some 'k' => .w32 | some 'q' => .w64
          | _ => Width.ofTy o.ty
        pure s!"%{r.at w}"
    | none =>
      match o.xreg with
      | some k => pure s!"%xmm{k}"
      | none =>
        match o.val with
        | some (.imm v) =>
          if mod == some 'n' then
            pure s!"{toString (-v)}"    -- %n: negated constant, no `$`
          else
            pure (if mod == some 'c' || mod == some 'P' || mod == some 'p' then s!"{v}" else s!"${v}")
        | some (.global s a) =>
          if mod == some 'n' then
            cgFail "asm modifier %n needs an integer constant operand"
          else
            let body := s!"{s}{symAddend a}"
            pure (if mod == some 'c' || mod == some 'P' || mod == some 'p' then body else s!"${body}")
        | _ => cgFail "asm immediate operand has no value"

/-- A unique number for the `%=` template escape. -/
def uniqueAsmNum : MBuilder Nat := do
  let s ← get; set { s with nextG := s.nextG + 1 }; return s.nextG

/-- Substitute the template: `%0`.., `%[name]`, `%b0 %w0 %k0 %q0 %h0`, `%c0`, `%P0`, `%%`, `%=`. -/
def substTemplate (tpl : String) (ops : Array AOp) : MBuilder String := do
  let cs := tpl.toList
  -- one number per asm instance: every `%=` in the template expands to the same value
  let uniqNum ← uniqueAsmNum
  let mut out := ""
  let mut i := 0
  while i < tpl.length do
    let c := cs[i]!
    if c != '%' then
      out := out.push c
      i := i + 1
    else if i + 1 >= cs.length then
      out := out.push '%'
      i := i + 1
    else
      let c1 := cs[i+1]!
      if c1 == '%' then
        out := out.push '%'
        i := i + 2
      else if c1 = '=' then
        out := out ++ toString uniqNum
        i := i + 2
      else if c1 == 'l' then
        -- the front end rewrites `%l` label references of an `asm goto` into dispatch-arm
        -- labels before the template reaches the code generator; only a hand-built IR block
        -- can still carry one
        cgFail "unrewritten asm label reference (%l) in inline asm template"
      else if c1 == '[' then
        let mut name := ""
        let mut j := i + 2
        let mut closed := false
        while j < cs.length do
          if cs[j]! == ']' then
            closed := true
            break
          name := name.push cs[j]!
          j := j + 1
        if !closed then cgFail "asm template has %[name] without a closing ']'"
        match ops.find? (fun o => o.name == some name) with
        | some o =>
          out := out ++ (← renderAOp o none)
          i := j + 1
        | none => cgFail "asm template references unknown operand name"
      else
        let (mod, j0) : Option Char × Nat :=
          if "bwkqhcPnap".contains c1 then (some c1, i + 2) else (none, i + 1)
        let mut j := j0
        let mut num := 0
        let mut saw := false
        while j < cs.length && (cs[j]!).isDigit do
          num := num * 10 + ((cs[j]!).toNat - '0'.toNat)
          j := j + 1
          saw := true
        if !saw then
          out := out.push '%'   -- not an operand reference: keep literally
          i := i + 1
        else
          if num >= ops.size then
            cgFail s!"asm template references operand %{num} but there are only {ops.size}"
          out := out ++ (← renderAOp ops[num]! mod)
          i := j
  return out

/-! ### Selection -/

/-- Emit parsed asm items (instructions and labels; directives are not supported). -/
def emitAsmItems (p : AsmProgram) : MBuilder Unit :=
  p.toList.forM fun it =>
    match it with
    | .instr i => emitI i
    | .label l => emitLabel l
    | _ => cgFail "directives are not supported in inline asm"

/-- The x87 load/store mnemonic size suffix for a float type (`s`/`l`/`t`). -/
def x87Sz (ty : IR.Ty) : String :=
  match ty with | .f32 => "s" | .f64 => "l" | _ => "t"

/-- Insert a `(pos, op)` pair into a list kept in descending position order. -/
def x87InsDesc (p : Nat × AOp) : List (Nat × AOp) → List (Nat × AOp)
  | [] => [p]
  | q :: rest => if p.1 >= q.1 then p :: q :: rest else q :: x87InsDesc p rest

/-- Insert a `(pos, op)` pair into a list kept in ascending position order. -/
def x87InsAsc (p : Nat × AOp) : List (Nat × AOp) → List (Nat × AOp)
  | [] => [p]
  | q :: rest => if p.1 <= q.1 then p :: q :: rest else q :: x87InsAsc p rest

/-- The x87 stack loads before the body: every x87 input and every read-modify-write
    x87 output, pushed in descending stack-position order so position 0 ends on top. -/
def x87Pre (ops : Array AOp) (nOut : Nat) : MBuilder String := do
  let mut ls : List (Nat × AOp) := []
  for i in [0:ops.size] do
    let o := ops[i]!
    match o.kind with
    | .x87 pos => if i >= nOut || o.rw then ls := x87InsDesc (pos, o) ls
    | _ => pure ()
  let mut text := ""
  for p in ls do
    let (_, o) := p
    text := text ++ s!"fld{x87Sz o.ty}\t{← memStrOf o}\n"
  return text

/-- The x87 stack stores after the body: every x87 output, popped in ascending
    stack-position order (position 0 = `t` first).  A lone `u` output sits at st(1)
    with dead garbage on st(0), which is discarded first. -/
def x87Post (ops : Array AOp) (nOut : Nat) : MBuilder String := do
  let mut ss : List (Nat × AOp) := []
  for i in [0:nOut] do
    match ops[i]!.kind with
    | .x87 pos => ss := x87InsAsc (pos, ops[i]!) ss
    | _ => pure ()
  let mut text := ""
  if ss.any (fun p => p.1 == 1) && !ss.any (fun p => p.1 == 0) then
    text := "\n\tfstp %st(0)"
  for p in ss do
    let (_, o) := p
    text := text ++ s!"\n\tfstp{x87Sz o.ty}\t{← memStrOf o}"
  return text

/-- Select an inline-asm statement (docs/PHASE2.md §7; `ISel` calls this for `IR.Inst.asm`). -/
def selectInlineAsm (_f : IR.Func) (a : IR.AsmBlock) : MBuilder Unit := do
  if a.basic then
    -- basic asm: the template is emitted verbatim
    let prog ← liftC (C23.Asm.parseAsm "<inline asm>" a.template)
    emitAsmItems prog
  else
    -- 1. constraints → operand kinds
    let all : Array IR.AsmOperand := (a.outputs ++ a.inputs).toArray
    let nOut := a.outputs.length
    let mut ops : Array AOp := #[]
    for i in [0:all.size] do
      let o := all[i]!
      let c ← parseAsmC o.constraint (i < nOut)
      let k ← resolveKind (i < nOut) c.kind o
      ops := ops.push { kind := k, rw := c.rw, early := c.early, ty := o.ty,
                        name := o.name, dst := o.dst, val := o.val, addr := o.addr }
    -- 2. clobbers and register assignment
    let (cregs, cxmms) ← parseClobbers a.clobbers
    ops ← assignAsmRegs nOut ops cregs cxmms
    -- 3. registers the body reads (uses) and writes (defs)
    let mut useG : List Reg := []
    let mut useX : List Nat := []
    let mut defG : List Reg := []
    let mut defX : List Nat := []
    for i in [0:ops.size] do
      let o := ops[i]!
      let isOut := i < nOut
      match o.reg with
      | some r =>
        if o.kind == .mem || (o.kind matches .x87 _) then
          useG := insertND r useG
        else if isOut then
          defG := insertND r defG
          if o.rw then useG := insertND r useG
        else
          useG := insertND r useG
      | none => pure ()
      match o.xreg with
      | some k =>
        if isOut then
          defX := insertND k defX
          if o.rw then useX := insertND k useX
        else
          useX := insertND k useX
      | none => pure ()
    for r in cregs do defG := insertND r defG
    for k in cxmms do defX := insertND k defX
    -- 4. save/restore callee-saved registers the asm touches (e.g. `b` → %rbx)
    let mut saved : List Reg := []
    for r in useG ++ defG do
      if calleeSavedRegs.contains r && !saved.contains r then saved := r :: saved
    for r in saved do
      emitI (Instr.push (Opnd.reg (GPR.phys r)))
    -- 5. materialise memory-operand addresses into their address registers
    for i in [0:ops.size] do
      let o := ops[i]!
      if o.kind == .mem || (o.kind matches .x87 _) then
        match o.addr with
        | some (.global _ _) => pure ()   -- rendered as sym(%rip), no register
        | some addr =>
          match o.reg with
          | some r => emitI (Instr.lea .w64 (GPR.phys r) (← addrMem addr))
          | none => cgFail "asm memory operand has no address register"
        | none => pure ()
    -- 6. move inputs (and read-modify-write outputs) into their registers
    for i in [0:ops.size] do
      let o := ops[i]!
      if (i >= nOut || o.rw) && o.kind != .mem && o.kind != .imm &&
          !(o.kind matches .x87 _) then
        match o.val with
        | some v =>
          match o.reg with
          | some r => emitI (Instr.mov (Width.ofTy o.ty) (Opnd.reg (GPR.phys r)) (← intOpnd v))
          | none =>
            match o.xreg with
            | some k =>
              let x ← xmmReg o.ty v
              emitI (Instr.sse (ssePair .movss .movsd o.ty) (Opnd.xmm (XReg.phys k)) (Opnd.xmm x))
            | none => cgFail "asm input operand has no register"
        | none =>
          -- a register input with only an address loads from memory
          match o.addr with
          | some addr =>
            match o.reg with
            | some r =>
              let w := Width.ofTy o.ty
              let m ← addrMem addr
              if w == .w8 || w == .w16 then
                emitI (Instr.movzx .w32 w (GPR.phys r) (Opnd.mem m))
              else
                emitI (Instr.mov w (Opnd.reg (GPR.phys r)) (Opnd.mem m))
            | none => cgFail "asm input operand has no register"
          | none => cgFail "asm input operand has no value"
    -- 7. the body: uses marker, x87 loads, substituted template, x87 stores, defs marker
    emitI (Instr.asmUses useG useX)
    let pre ← x87Pre ops nOut
    let text ← substTemplate a.template ops
    let post ← x87Post ops nOut
    let text := pre ++ text ++ post
    let prog ← liftC (C23.Asm.parseAsm "<inline asm>" text)
    emitAsmItems prog
    emitI (Instr.asmDefs defG defX)
    -- 8. move outputs into their vregs
    for i in [0:ops.size] do
      let o := ops[i]!
      if i < nOut then
        match o.dst with
        | some d =>
          match o.reg with
          | some r => emitI (Instr.mov (Width.ofTy o.ty) (Opnd.reg (gOf d)) (Opnd.reg (GPR.phys r)))
          | none =>
            match o.xreg with
            | some k =>
              emitI (Instr.sse (ssePair .movss .movsd o.ty) (Opnd.xmm (xOf d)) (Opnd.xmm (XReg.phys k)))
            | none => cgFail "asm output operand has no register"
        | none => pure ()   -- memory output: written in place
    -- 9. restore callee-saved registers
    for r in saved.reverse do
      emitI (Instr.pop (Opnd.reg (GPR.phys r)))
end C23.CG
