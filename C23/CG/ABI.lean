/-
  C23.CG.ABI — System V AMD64 calling convention (psABI §3.2): classification of scalars and
  aggregates into INTEGER/SSE/MEMORY eightbytes, parameter passing (6 GPRs, 8 XMMs, stack),
  return values (rax/rdx, xmm0/xmm1, x87 st0 for long double, hidden sret pointer in rdi for
  MEMORY-class returns), variadic calls (`%al` = number of vector registers used), and the
  callee side of variadic functions (register save area, `va_start`/`va_arg`/`va_copy` on
  `__va_list_tag`).

  Stack arguments are pushed (highest chunk first) so that `%rsp` stays 16-byte aligned at the
  call; the callee reads them at `16(%rbp)` + offset (`Base.incomingArgs`).
-/
import C23.CG.Monad
import C23.CG.ISelFloat

namespace C23.CG
open C23.X86

/-! ### Classification (psABI §3.2.3) -/

/-- Class of one eightbyte. -/
inductive Cls where
  | integer | sse
  deriving Repr, BEq, Inhabited

/-- Round `n` up to a multiple of `a`. -/
def abiAlignUp (n a : Nat) : Nat := (n + a - 1) / a * a

/-- Argument class of a scalar; `[]` = MEMORY (`long double` never travels in registers). -/
def scalarCls : IR.Ty → List Cls
  | .f80 => []
  | .f32 | .f64 => [Cls.sse]
  | _ => [Cls.integer]

/-- Eightbyte classes of an aggregate; `[]` = MEMORY (larger than 16 bytes or containing
    `long double`). Within an eightbyte INTEGER wins over SSE (psABI §3.2.3). -/
def eightbyteCls (i : IR.AggInfo) : List Cls :=
  if i.size > 16 || i.scalars.any (fun p => p.2 == .f80) then [] else
    (List.range 2).filter (fun j => j * 8 < i.size) |>.map (fun j =>
      let leaves := i.scalars.filter (fun p => j * 8 ≤ p.1 ∧ p.1 < j * 8 + 8)
      if (leaves.any fun p => p.2.isInt) || leaves.isEmpty then Cls.integer else Cls.sse)

/-- Argument class of an aggregate.  A `_Decimal128` (PH3-DFP-FRONT) is class SSE with
    SSEUP: the whole 16 bytes travel in ONE xmm register (GCC 13 x86-64 psABI). -/
def argCls (i : IR.AggInfo) : List Cls := if i.sse128 then [Cls.sse] else eightbyteCls i

/-! ### Argument placement -/

/-- Where an argument goes: registers (one entry per eightbyte, `(true, i)` = XMM `i`,
    `(false, i)` = GP register `i`), or the stack at byte offset `off` from the low end of
    the argument area. -/
inductive ArgLoc where
  | regs (rs : List (Bool × Nat))
  | stack (off : Nat)

/-- Placement state: GP/XMM registers consumed and stack bytes used so far. -/
structure AbiState where
  nGp : Nat := 0
  nSse : Nat := 0
  nStk : Nat := 0

private def assignRegs : Nat → Nat → List Cls → List (Bool × Nat) → List (Bool × Nat)
  | _, _, [], acc => acc.reverse
  | gp, s, Cls.integer :: rest, acc => assignRegs (gp+1) s rest ((false, gp) :: acc)
  | gp, s, Cls.sse :: rest, acc => assignRegs gp (s+1) rest ((true, s) :: acc)

/-- Classify and place one argument (all-or-nothing register assignment, psABI §3.2.3). -/
def placeArg (st : AbiState) (cls : List Cls) (size : Nat) (align : Nat) : AbiState × ArgLoc :=
  let n := (cls.filter (· == Cls.integer)).length
  let s := (cls.filter (· == Cls.sse)).length
  if cls.isEmpty || st.nGp + n > 6 || st.nSse + s > 8 then
    let off := abiAlignUp st.nStk (max 8 (min align 16))
    ({ st with nStk := off + abiAlignUp size 8 }, ArgLoc.stack off)
  else
    ({ st with nGp := st.nGp + n, nSse := st.nSse + s },
      ArgLoc.regs (assignRegs st.nGp st.nSse cls []))

/-! ### Frame-slot helpers -/

/-- A frame slot cached under a magic key in `MState.f80Slots` (vreg numbers stay far below
    2^30, so these keys cannot collide with real vregs). -/
def stashSlot (key size align : Nat) : MBuilder Nat := do
  let s ← get
  match s.f80Slots[key]? with
  | some n => pure n
  | none =>
    let n ← newFrameSlot size align
    modify fun st => { st with f80Slots := st.f80Slots.insert key n }
    pure n

/-- Callee's variadic register save area: 48 bytes of GP registers followed by 128 bytes of
    XMM registers (176 bytes total, 16-byte aligned). -/
def vaSaveSlot : MBuilder Nat := stashSlot 0x60000000 176 16

/-- Callee's slot holding the hidden sret pointer of a MEMORY-class return. -/
def sretSlot : MBuilder Nat := stashSlot 0x60000001 8 8

/-- Callee's save slot for incoming GP argument register `i` (one per register, 0–5).
    The register allocator does not model the physical argument registers as live, so a
    virtual scratch written before every register-class parameter has been consumed may
    land on one of them; the parameters are therefore read from these slots. -/
def incomingSaveSlot (i : Nat) : MBuilder Nat := stashSlot (0x60000010 + i) 8 8

/-- Memory operand of the save slot for incoming GP argument register `i`. -/
def incomingSaveMem (i : Nat) : MBuilder Mem := do
  let s ← incomingSaveSlot i
  pure (slotMem s 0)

/-- Does the function return an aggregate in MEMORY (hidden sret pointer in %rdi)? -/
def retIsSret (f : IR.Func) : Bool :=
  match f.ret with
  | .agg i => !i.x87Complex && (eightbyteCls i).isEmpty
  | _ => false

/-! ### Argument placement of the named parameters -/

/-- Initial placement state for the named parameters of `f` (a MEMORY-class return consumes
    %rdi with the hidden sret pointer). -/
def initState (f : IR.Func) : AbiState :=
  { nGp := if retIsSret f then 1 else 0 }

/-- Placement of every named parameter of `f`. -/
def placeParams (f : IR.Func) : List (IR.Param × ArgLoc) :=
  (f.params.foldl (fun (st, acc) (p : IR.Param) =>
    match p with
    | .scalar _ ty =>
      let (st', l) := placeArg st (scalarCls ty) (IR.Ty.size ty) (if ty == .f80 then 16 else 8)
      (st', acc ++ [(p, l)])
    | .agg _ i =>
      let (st', l) := placeArg st (argCls i) i.size i.align
      (st', acc ++ [(p, l)])) (initState f, [])).2

/-- (number of GP, XMM) registers consumed by the named parameters of `f`. -/
def namedCounts (f : IR.Func) : Nat × Nat :=
  let st := f.params.foldl (fun (st : AbiState) (p : IR.Param) =>
    match p with
    | .scalar _ ty =>
      (placeArg st (scalarCls ty) (IR.Ty.size ty) (if ty == .f80 then 16 else 8)).1
    | .agg _ i => (placeArg st (argCls i) i.size i.align).1) (initState f)
  (st.nGp, st.nSse)

/-! ### Small copy helpers -/

/-- Store `n` (1..2) bytes of `g` starting at byte `k` to `m`, through a scratch register
    (a byte store can only reach the low byte of a GPR, so shift the bytes down first). -/
private def storeShifted (g : GPR) (m : Mem) (n k : Nat) : MBuilder Unit := do
  let s ← freshG
  emitI (.mov .w64 (.reg s) (.reg g))
  if k > 0 then
    emitI (.shift .shr .w64 (.reg s) (some (8 * k)))
  if n == 1 then
    emitI (.mov .w8 (.mem m) (.reg s))
  else
    emitI (.mov .w16 (.mem m) (.reg s))

/-- Store the low `n` (1..8) bytes of `g` to `m` (widest piece first, no overrun). -/
private def storePieces (g : GPR) (m : Mem) (n : Nat) : MBuilder Unit := do
  if n >= 8 then
    emitI (.mov .w64 (.mem m) (.reg g))
  else if n >= 4 then
    emitI (.mov .w32 (.mem m) (.reg g))
    if n % 4 >= 2 then
      storeShifted g { m with disp := m.disp + 4 } 2 4
    if n % 4 % 2 == 1 then
      storeShifted g { m with disp := m.disp + (if n % 4 >= 2 then 6 else 4) }
        1 (if n % 4 >= 2 then 6 else 4)
  else if n >= 2 then
    emitI (.mov .w16 (.mem m) (.reg g))
    if n == 3 then
      storeShifted g { m with disp := m.disp + 2 } 1 2
  else
    emitI (.mov .w8 (.mem m) (.reg g))

/-- Copy `n` bytes of memory through scratch GPRs (8-byte chunks + exact-width tail). -/
private def copyBytes (dst src : Mem) (n : Nat) : MBuilder Unit := do
  for i in [0:n / 8] do
    let g ← freshG
    emitI (.mov .w64 (.reg g) (.mem { src with disp := src.disp + (8 * i : Int) }))
    emitI (.mov .w64 (.mem { dst with disp := dst.disp + (8 * i : Int) }) (.reg g))
  let rest := n % 8
  let mut base := 8 * (n / 8)
  if rest >= 4 then
    let g ← freshG
    emitI (.mov .w32 (.reg g) (.mem { src with disp := src.disp + (base : Int) }))
    emitI (.mov .w32 (.mem { dst with disp := dst.disp + (base : Int) }) (.reg g))
    base := base + 4
  if rest % 4 >= 2 then
    let g ← freshG
    emitI (.movzx .w32 .w16 g (.mem { src with disp := src.disp + (base : Int) }))
    emitI (.mov .w16 (.mem { dst with disp := dst.disp + (base : Int) }) (.reg g))
    base := base + 2
  if rest % 2 == 1 then
    let g ← freshG
    emitI (.movzx .w32 .w8 g (.mem { src with disp := src.disp + (base : Int) }))
    emitI (.mov .w8 (.mem { dst with disp := dst.disp + (base : Int) }) (.reg g))

/-! ### Callee side: parameters -/

/-- The `i`-th integer argument register. -/
def gpArg (i : Nat) : Reg := intArgRegs.getD i .rdi

/-- Memory operand for an incoming stack argument at byte offset `off`. -/
def incomingMem (off : Int) : Mem := { base := .incomingArgs, disp := off }

/-- The callee side of parameter passing: populate the variadic register save area, store the
    hidden sret pointer, move incoming register arguments into the parameter vregs and copy
    incoming stack arguments into their slots. -/
def lowerParams (f : IR.Func) : MBuilder Unit := do
  -- variadic functions: snapshot all argument registers before anything clobbers them
  if f.variadic then
    let sa ← vaSaveSlot
    for i in [0:6] do
      emitI (.mov .w64 (.mem (slotMem sa (8 * i))) (.reg (GPR.phys (gpArg i))))
    -- 16 bytes per xmm (movapd, the save area is 16-byte aligned): a `_Decimal128`
    -- vararg travels as one full xmm value, so its upper half must survive too
    for j in [0:8] do
      emitI (.sse .movapd (.mem (slotMem sa (48 + 16 * j))) (.xmm (XReg.phys j)))
  if retIsSret f then
    let sl ← sretSlot
    emitI (.mov .w64 (.mem (slotMem sl 0)) (.reg (GPR.phys .rdi)))
  -- register-class scalar parameters: read them straight out of the physical argument
  -- registers, before any virtual-register write can land on one of them
  for (p, loc) in placeParams f do
    match p, loc with
    | .scalar r ty, .regs [(false, i)] =>
      emitI (.mov (Width.ofTy ty) (.reg (gOf r)) (.reg (GPR.phys (gpArg i))))
    | .scalar r ty, .regs [(true, j)] =>
      emitI (.sse (ssePair .movss .movsd ty) (.xmm (xOf r)) (.xmm (XReg.phys j)))
    | _, _ => pure ()
  -- Save the incoming GP argument registers that hold register-class aggregate eightbytes
  -- up front: the register allocator does not model the physical argument registers as
  -- live, so a scratch virtual written before an aggregate parameter has been consumed
  -- could be placed on one of them.
  if (placeParams f).any (fun (p, _) => match p with | .agg _ _ => true | _ => false) then
    for i in [0:6] do
      let s ← incomingSaveSlot i
      emitI (.mov .w64 (.mem (slotMem s 0)) (.reg (GPR.phys (gpArg i))))
  -- stack parameters (aggregates in their own slot, long double scalars)
  for (p, loc) in placeParams f do
    match p, loc with
    | .agg slot info, .stack off => copyBytes (slotMem slot 0) (incomingMem off) info.size
    | .scalar r .f80, .stack off =>
      let s ← f80Slot r
      emitI (.x87 (.fldMem 10 (incomingMem off)))
      emitI (.x87 (.fstpMem 10 (slotMem s 0)))
    | .scalar r ty, .stack off =>
      -- scalar arriving on the stack (7th+ argument of its class): SSE class via
      -- movss/movsd into the parameter vreg, INTEGER class as a plain load
      if ty.isFloat then
        emitI (.sse (ssePair .movss .movsd ty) (.xmm (xOf r)) (.mem (incomingMem off)))
      else
        emitI (.mov (Width.ofTy ty) (.reg (gOf r)) (.mem (incomingMem off)))
    | _, _ => pure ()
  -- register-class aggregate parameters: their eightbytes arrived in argument registers
  -- (saved up front above); copy them out of the save slots
  for (p, loc) in placeParams f do
    match p, loc with
    | .agg slot info, .regs rs =>
      if info.sse128 then
        -- `_Decimal128`: the whole 16 bytes arrived in one xmm register
        match rs with
        | (true, j) :: _ =>
          emitI (.sse .movapd (.mem (slotMem slot 0)) (.xmm (XReg.phys j)))
        | _ => pure ()
      else
        for k in [0:rs.length] do
          let n := min 8 (info.size - 8 * k)
          match rs.getD k (false, 0) with
          | (false, i) =>
            let src ← incomingSaveMem i
            copyBytes (slotMem slot (8 * k)) src n
          | (true, j) =>
            if n >= 8 then
              emitI (.sse .movsd (.mem (slotMem slot (8 * k))) (.xmm (XReg.phys j)))
            else
              emitI (.sse .movss (.mem (slotMem slot (8 * k))) (.xmm (XReg.phys j)))
    | _, _ => pure ()

/-! ### Caller side: outgoing stack arguments -/

/-- Push the 8 bytes at `src`. -/
private def pushChunk (src : Mem) : MBuilder Unit := do
  let r ← freshG
  emitI (.mov .w64 (.reg r) (.mem src))
  emitI (.push (.reg r))

/-- Push the low `n` (1..7) bytes at `src`, zero-extended. -/
private def pushTail (src : Mem) (n : Nat) : MBuilder Unit := do
  let g ← freshG
  if n >= 4 then
    emitI (.mov .w32 (.reg g) (.mem src))
  else if n == 2 then
    emitI (.movzx .w32 .w16 g (.mem src))
  else
    emitI (.movzx .w32 .w8 g (.mem src))
  emitI (.push (.reg g))

/-- Push the `k`-th 8-byte chunk (counting from the low end) of outgoing stack argument
    `a`.  Aggregates are staged through a scratch slot so a partial final chunk never
    over-reads the source object; `long double` scalars use their 16-byte frame slot. -/
private def pushArgChunk (a : IR.Arg) (k : Nat) : MBuilder Unit := do
  let p := 8 * k
  match a with
  | .scalar ty v =>
    if ty == .f80 then
      f80Push v
      let s ← f80Scratch16
      emitI (.x87 (.fstpMem 10 (slotMem s 0)))
      pushChunk (slotMem s p)
    else if ty == .f32 || ty == .f64 then
      -- a float/double stack argument is pushed as its integer bit pattern
      let x ← xmmReg ty v
      let g ← freshG
      emitI (.sse .movqFromX (.reg g) (.xmm x))
      emitI (.push (.reg g))
    else
      let g ← intReg v
      emitI (.push (.reg g))
  | .agg addr info =>
    let m ← addrMem addr
    let sc ← scratchSlot (abiAlignUp info.size 8)
    copyBytes (slotMem sc 0) m info.size
    pushChunk (slotMem sc (8 * k))

/-- Byte size of one call argument. -/
private def argSize : IR.Arg → Nat
  | .scalar t _ => IR.Ty.size t
  | .agg _ i => i.size

/-- Alignment of one call argument. -/
private def argAlign : IR.Arg → Nat
  | .scalar t _ => if t == .f80 then 16 else 8
  | .agg _ i => i.align

/-- Classify and place every outgoing call argument, starting from state `st0`.
    Small aggregates are classified and passed in registers for variadic calls
    too (psABI §3.2.3 applies to variadic calls unchanged; only the `%al` duty
    differs), so the callee's `va_arg` can read them from the register save
    area. -/
private def placeArgs (st0 : AbiState) (args : List IR.Arg) :
    AbiState × List (IR.Arg × ArgLoc) :=
  args.foldl (fun (acc : AbiState × List (IR.Arg × ArgLoc)) (a : IR.Arg) =>
      let cls := match a with
        | .scalar t _ => scalarCls t
        | .agg _ i => argCls i
      let (st', l) := placeArg acc.1 cls (argSize a) (argAlign a)
      (st', acc.2 ++ [(a, l)])) (st0, [])

/-! ### Caller side: calls -/

/-- The `i`-th GP return register (%rax, %rdx). -/
def gpRet (i : Nat) : GPR :=
  match i with | 0 => .phys .rax | 1 => .phys .rdx | _ => .phys .rax

/-- Caller side of a call: place the arguments, load the register-class ones, push the
    stack ones (highest chunk first, keeping %rsp 16-byte aligned), set %al for variadic
    calls, emit the call and collect the result. -/
def lowerCall (ret : IR.CallRet) (callee : IR.Val) (args : List IR.Arg)
    (variadic : Bool) (_fixed : Nat) : MBuilder Unit := do
  modify fun s => { s with hasCalls := true }
  let isSret := match ret with | .agg _ i => !i.x87Complex && (eightbyteCls i).isEmpty | _ => false
  let placed := placeArgs { nGp := if isSret then 1 else 0 } args
  let st := placed.1
  -- Order matters: the register allocator only sees a physical register as occupied at the
  -- instructions that name it, so once an argument register is written nothing may create a
  -- fresh temporary before the call (a temporary could be given that very register and
  -- clobber it — e.g. `lea .Lstr(%rip), T` with T = %rdx after %rdx already holds an
  -- argument).  Hence: (1) push the stack arguments, (2) materialise every register
  -- argument's operand (address `lea`s, large immediates, aggregate staging copies),
  -- (3) only then write the argument registers with plain moves.
  -- (1) outgoing stack arguments: push the whole area, highest chunk first
  let entries0 : List (Nat × Nat × IR.Arg) :=
    placed.2.filterMap (fun (a, loc) =>
      match loc with
      | .stack off => some (off, abiAlignUp (argSize a) 8, a)
      | _ => none)
  -- stage every aggregate stack argument once, into its own frame slot (staging it again for
  -- each 8-byte chunk made the copy quadratic in the aggregate's size)
  let mut entries : Array (Nat × Nat × IR.Arg × Option Nat) := #[]
  for (off, sz, a) in entries0 do
    match a with
    | .agg addr info =>
      let m ← addrMem addr
      let sc ← newFrameSlot (abiAlignUp info.size 8) (max 8 info.align)
      copyBytes (slotMem sc 0) m info.size
      entries := entries.push (off, sz, a, some sc)
    | _ => entries := entries.push (off, sz, a, none)
  let total := st.nStk
  if (16 - total % 16) % 16 >= 8 then
    emitI (.alu .sub .w64 (.reg (GPR.phys .rsp)) (.imm 8))
  for i in (List.range (total / 8)).reverse do
    let p := 8 * i
    match (entries.toList.filter (fun e => e.1 ≤ p ∧ p < e.1 + e.2.1)).head? with
    | some (off, _, _, some sc) => pushChunk (slotMem sc (8 * ((p - off) / 8)))
    | some (off, _, a, none) => pushArgChunk a ((p - off) / 8)
    | none => emitI (.alu .sub .w64 (.reg (GPR.phys .rsp)) (.imm 8))
  -- (2) materialise the register arguments' operands
  let sretOp : Option Opnd ← match isSret, ret with
    | true, .agg d _ => some <$> intOpnd d
    | _, _ => pure none
  let mut moves : Array Instr := #[]
  for (a, loc) in placed.2 do
    match a, loc with
    | .scalar ty v, .regs rs =>
      match rs with
      | [(false, i)] => moves := moves.push (.mov (Width.ofTy ty) (.reg (GPR.phys (gpArg i))) (← intOpnd v))
      | [(true, j)] => moves := moves.push (.sse (ssePair .movss .movsd ty) (.xmm (XReg.phys j)) (← floatOpnd ty v))
      | _ => pure ()
    | .agg addr info, .regs rs =>
      let m ← addrMem addr
      if info.sse128 then
        -- `_Decimal128`: the whole 16 bytes travel in one xmm register. Each argument
        -- stages into its own 16-byte slot and the deferred argument move loads straight
        -- from it: a shared per-size slot would be reused by a later aggregate argument,
        -- and holding the value in a virtual xmm would make the register allocator spill
        -- it with an 8-byte `movsd`, truncating the top half.
        let slot ← newFrameSlot 16 16
        copyBytes (slotMem slot 0) m info.size
        match rs with
        | (true, j) :: _ =>
          moves := moves.push (.sse .movapd (.xmm (XReg.phys j)) (.mem (slotMem slot 0)))
        | _ => pure ()
      else
        let sc ← scratchSlot 16
        copyBytes (slotMem sc 0) m info.size
        -- stage each eightbyte into its own temporary now, before another aggregate
        -- argument reuses the shared per-size slot
        for k in [0:rs.length] do
          match rs.getD k (false, 0) with
          | (false, i) =>
            let g ← freshG
            emitI (.mov .w64 (.reg g) (.mem (slotMem sc (8 * k))))
            moves := moves.push (.mov .w64 (.reg (GPR.phys (gpArg i))) (.reg g))
          | (true, j) =>
            let x ← freshX
            emitI (.sse .movsd (.xmm x) (.mem (slotMem sc (8 * k))))
            moves := moves.push (.sse .movsd (.xmm (XReg.phys j)) (.xmm x))
        for k in [0:rs.length] do
          match rs.getD k (false, 0) with
          | (false, i) =>
            let g ← freshG
            emitI (.mov .w64 (.reg g) (.mem (slotMem sc (8 * k))))
            moves := moves.push (.mov .w64 (.reg (GPR.phys (gpArg i))) (.reg g))
          | (true, j) =>
            let x ← freshX
            emitI (.sse .movsd (.xmm x) (.mem (slotMem sc (8 * k))))
            moves := moves.push (.sse .movsd (.xmm (XReg.phys j)) (.xmm x))
    | _, _ => pure ()
  -- (3) write the argument registers: hidden sret pointer in %rdi, then the rest
  if let some o := sretOp then
    emitI (.mov .w64 (.reg (GPR.phys .rdi)) o)
  for ins in moves do
    emitI ins
  -- %al = number of XMM registers used (variadic calls only)
  if variadic then
    if st.nSse == 0 then
      emitI (.alu .xor .w32 (.reg (GPR.phys .rax)) (.reg (GPR.phys .rax)))
    else
      emitI (.mov .w32 (.reg (GPR.phys .rax)) (.imm (st.nSse : Int)))
  -- the call itself
  match callee with
  | .global sym _ => emitI (.call (.sym sym))
  | _ => emitI (.call (.ind (.reg (← intReg callee))))
  -- collect the result
  match ret with
  | .none => pure ()
  | .scalar d ty =>
    if ty == .f80 then
      f80Pop d
    else if ty.isFloat then
      emitI (.sse (ssePair .movss .movsd ty) (.xmm (xOf d)) (.xmm (XReg.phys 0)))
    else
      emitI (.mov (Width.ofTy ty) (.reg (gOf d)) (.reg (GPR.phys .rax)))
  | .agg d info =>
    if info.sse128 then
      -- `_Decimal128`: the whole 16 bytes came back in one xmm register
      emitI (.sse .movapd (.mem (← addrMem d)) (.xmm (XReg.phys 0)))
    else if info.x87Complex && info.size == 32 then
      -- `long double _Complex`: the real part is in %st0, the imaginary part in %st1
      let m ← addrMem d
      emitI (.x87 (.fstpMem 10 m))
      emitI (.x87 (.fstpMem 10 { m with disp := m.disp + 16 }))
    else
      unless (eightbyteCls info).isEmpty do
        let m ← addrMem d
        let cls := eightbyteCls info
        -- return registers are numbered per class: %rax/%rdx for INTEGER eightbytes,
        -- %xmm0/%xmm1 for SSE ones (an {int,double} struct returns rax + xmm0)
        let mut gi := 0
        let mut si := 0
        for j in [0:cls.length] do
          let n := min 8 (info.size - 8 * j)
          if cls.getD j Cls.integer == Cls.sse then
            if n >= 8 then
              emitI (.sse .movsd (.mem { m with disp := m.disp + (8 * j : Int) }) (.xmm (XReg.phys si)))
            else
              emitI (.sse .movss (.mem { m with disp := m.disp + (8 * j : Int) }) (.xmm (XReg.phys si)))
            si := si + 1
          else
            storePieces (gpRet gi) { m with disp := m.disp + (8 * j : Int) } n
            gi := gi + 1

/-! ### Callee side: returns -/

/-- Callee side of a return: move the return value into its ABI registers (%rax/%rdx,
    %xmm0/%xmm1, x87 st0 for `long double`, or through the hidden sret pointer), then
    emit `ret` (the epilogue is filled in by `CG.Frame`). -/
def lowerRet (f : IR.Func) (v : Option IR.Val) : MBuilder Unit := do
  match f.ret, v with
  | .void, _ => pure ()
  | .scalar ty, some v =>
    if ty == .f80 then
      f80Push v
    else if ty.isFloat then
      let x ← xmmReg ty v
      emitI (.sse (ssePair .movss .movsd ty) (.xmm (XReg.phys 0)) (.xmm x))
    else
      let g ← intReg v
      emitI (.mov (Width.ofTy ty) (.reg (GPR.phys .rax)) (.reg g))
  | .scalar _, none => cgFail "missing return value"
  | .agg info, some v =>
    if info.sse128 then
      -- `_Decimal128`: the whole 16 bytes go out in one xmm register
      let m ← addrMem v
      emitI (.sse .movapd (.xmm (XReg.phys 0)) (.mem m))
    else if info.x87Complex && info.size == 32 then
      -- `long double _Complex`: load the imaginary part first, then the real part,
      -- so %st0 holds the real and %st1 the imaginary part
      let m ← addrMem v
      emitI (.x87 (.fldMem 10 { m with disp := m.disp + 16 }))
      emitI (.x87 (.fldMem 10 m))
    else if (eightbyteCls info).isEmpty then
      -- MEMORY class: copy [v] → [sret] and return the sret pointer in %rax
      let sl ← sretSlot
      let g ← freshG
      emitI (.mov .w64 (.reg g) (.mem (slotMem sl 0)))
      copyBytes { base := .reg g, disp := 0 } (← addrMem v) info.size
      emitI (.mov .w64 (.reg (GPR.phys .rax)) (.reg g))
    else
      -- register class: load the eightbytes into %rax/%rdx and %xmm0/%xmm1
      let m ← addrMem v
      let sc ← scratchSlot 16
      copyBytes (slotMem sc 0) m info.size
      let cls := eightbyteCls info
      -- return registers are numbered per class: %rax/%rdx for INTEGER eightbytes,
      -- %xmm0/%xmm1 for SSE ones (an {int,double} struct returns rax + xmm0)
      let mut gi := 0
      let mut si := 0
      for j in [0:cls.length] do
        if cls.getD j Cls.integer == Cls.sse then
          emitI (.sse .movsd (.xmm (XReg.phys si)) (.mem (slotMem sc (8 * j))))
          si := si + 1
        else
          emitI (.mov .w64 (.reg (gpRet gi)) (.mem (slotMem sc (8 * j))))
          gi := gi + 1
  | .agg info, none =>
    -- no value to move; a MEMORY-class return still yields the hidden sret pointer
    if (eightbyteCls info).isEmpty then
      let sl ← sretSlot
      emitI (.mov .w64 (.reg (GPR.phys .rax)) (.mem (slotMem sl 0)))
  emitI .ret

/-! ### Variadic functions -/

/-- Placement state after the named parameters of `f` (for the `va_list` initialisers). -/
def namedState (f : IR.Func) : AbiState :=
  f.params.foldl (fun (st : AbiState) (p : IR.Param) =>
    match p with
    | .scalar _ ty => (placeArg st (scalarCls ty) (IR.Ty.size ty) (if ty == .f80 then 16 else 8)).1
    | .agg _ i => (placeArg st (argCls i) i.size i.align).1) (initState f)

/-- A fresh assembly label, unique across the whole module. -/
private def freshAbiLabel : MBuilder String := do
  let n := (← get).nextG
  modify fun s => { s with nextG := s.nextG + 1 }
  return s!".L{(← get).fn.name}.va{n}"

/-- Store the `w`-sized value of `v` at `[ap + off]`. -/
private def vaField (ap : IR.Val) (off : Int) (w : Width) (v : GPR) : MBuilder Unit := do
  let m ← addrMem ap
  emitI (.mov w (.mem { m with disp := m.disp + off }) (.reg v))

/-- `va_start(ap)`: initialise the `__va_list_tag` at `ap` — gp_offset/fp_offset past the
    named arguments, overflow area above the named stack arguments, register save area. -/
def lowerVaStart (ap : IR.Val) : MBuilder Unit := do
  let st := namedState (← get).fn
  let g ← freshG
  emitI (.lea .w64 g (slotMem (← vaSaveSlot) 0))
  vaField ap 16 .w64 g
  let o ← freshG
  emitI (.lea .w64 o (incomingMem st.nStk))
  vaField ap 8 .w64 o
  let g2 ← freshG
  emitI (.mov .w32 (.reg g2) (.imm (8 * st.nGp)))
  vaField ap 0 .w32 g2
  let g3 ← freshG
  emitI (.mov .w32 (.reg g3) (.imm (48 + 16 * st.nSse)))
  vaField ap 4 .w32 g3

/-- Compute in `a` the address of the next va_arg: if the u32 field at `[m + foff]` is
    below `bound`, take it from the register save area (field advances by `fadv`); else
    from the overflow area (which advances by `oadv`). -/
private def vaArgAddr (m : Mem) (foff bound fadv oadv : Int)
    (a off base ovf : GPR) : MBuilder Unit := do
  emitI (.mov .w32 (.reg off) (.mem { m with disp := m.disp + foff }))
  emitI (.mov .w64 (.reg base) (.mem { m with disp := m.disp + 16 }))
  emitI (.mov .w64 (.reg ovf) (.mem { m with disp := m.disp + 8 }))
  let ldone ← freshAbiLabel
  let lover ← freshAbiLabel
  emitI (.alu .cmp .w32 (.reg off) (.imm bound))
  emitI (.jcc .ae lover)
  emitI (.lea .w64 a { base := .reg base, index := some (off, 1), disp := 0 })
  emitI (.alu .add .w32 (.mem { m with disp := m.disp + foff }) (.imm fadv))
  emitI (.jmp (.sym ldone))
  emitLabel lover
  emitI (.alu .add .w64 (.mem { m with disp := m.disp + 8 }) (.imm oadv))
  emitI (.mov .w64 (.reg a) (.reg ovf))
  emitLabel ldone

/-- `va_arg(ap, ty)` for scalar `ty`. -/
def lowerVaArg (d : IR.VReg) (ty : IR.Ty) (ap : IR.Val) : MBuilder Unit := do
  let m ← addrMem ap
  if ty == .f80 then
    -- long double: always from the overflow area, 16-byte aligned
    let a ← freshG
    emitI (.mov .w64 (.reg a) (.mem { m with disp := m.disp + 8 }))
    emitI (.alu .add .w64 (.reg a) (.imm 15))
    emitI (.alu .and .w64 (.reg a) (.imm (-16 : Int)))
    emitI (.mov .w64 (.mem { m with disp := m.disp + 8 }) (.reg a))
    emitI (.alu .add .w64 (.mem { m with disp := m.disp + 8 }) (.imm 16))
    emitI (.x87 (.fldMem 10 { base := .reg a, disp := 0 }))
    emitI (.x87 (.fstpMem 10 (slotMem (← f80Slot d) 0)))
  else
    let a ← freshG
    let off ← freshG
    let base ← freshG
    let ovf ← freshG
    if ty.isFloat then
      vaArgAddr m 4 176 16 8 a off base ovf
      emitI (.sse (ssePair .movss .movsd ty) (.xmm (xOf d)) (.mem { base := .reg a, disp := 0 }))
    else
      vaArgAddr m 0 48 8 8 a off base ovf
      emitI (.mov (Width.ofTy ty) (.reg (gOf d)) (.mem { base := .reg a, disp := 0 }))

/-- `va_arg(ap, T)` for aggregate `T`.  A register-class aggregate (at most 16
    bytes, classifiable into eightbytes) is read from the register save area when
    all of its eightbytes still fit (`gp_offset`/`fp_offset` checks, psABI
    §3.5.7) — the GP eightbytes from `reg_save_area + gp_offset`, the SSE ones
    from `reg_save_area + fp_offset`, and both offsets advance by what was
    consumed; when any eightbyte does not fit, the whole argument is read from
    the overflow area (aligned to `max(8, min(align, 16))`). -/
def lowerVaArgAgg (d : IR.Val) (info : IR.AggInfo) (ap : IR.Val) : MBuilder Unit := do
  let m ← addrMem ap
  let cls := argCls info
  if cls.isEmpty then
    -- MEMORY class: always from the overflow area
    let a ← freshG
    emitI (.mov .w64 (.reg a) (.mem { m with disp := m.disp + 8 }))
    let al := max 8 (min info.align 16)
    if al > 8 then
      emitI (.alu .add .w64 (.reg a) (.imm (al - 1 : Int)))
      emitI (.alu .and .w64 (.reg a) (.imm (-(al : Int))))
    emitI (.mov .w64 (.mem { m with disp := m.disp + 8 }) (.reg a))
    emitI (.alu .add .w64 (.mem { m with disp := m.disp + 8 }) (.imm (abiAlignUp info.size 8)))
    copyBytes (← addrMem d) { base := .reg a, disp := 0 } info.size
  else
    -- register class: take the whole argument from the register save area when
    -- every eightbyte fits, from the overflow area otherwise
    let gpN := (cls.filter (· == Cls.integer)).length
    let fpN := (cls.filter (· == Cls.sse)).length
    let off ← freshG
    let foff ← freshG
    let base ← freshG
    let a ← freshG
    let gpa ← freshG
    let fpa ← freshG
    emitI (.mov .w32 (.reg off) (.mem { m with disp := m.disp + 0 }))
    emitI (.mov .w32 (.reg foff) (.mem { m with disp := m.disp + 4 }))
    emitI (.mov .w64 (.reg a) (.mem { m with disp := m.disp + 8 }))
    emitI (.mov .w64 (.reg base) (.mem { m with disp := m.disp + 16 }))
    let lov ← freshAbiLabel
    let ldone ← freshAbiLabel
    if gpN > 0 then
      -- fits iff gp_offset + 8*gpN ≤ 48; offsets are multiples of 8, so this is
      -- equivalent to gp_offset < 56 - 8*gpN
      emitI (.alu .cmp .w32 (.reg off) (.imm (56 - 8 * gpN : Int)))
      emitI (.jcc .ae lov)
    if fpN > 0 then
      emitI (.alu .cmp .w32 (.reg foff) (.imm (192 - 16 * fpN : Int)))
      emitI (.jcc .ae lov)
    -- register path: GP eightbytes from reg_save_area + gp_offset (8 bytes apart),
    -- SSE eightbytes from reg_save_area + fp_offset (16 bytes apart)
    emitI (.lea .w64 gpa { base := .reg base, index := some (off, 1), disp := 0 })
    emitI (.lea .w64 fpa { base := .reg base, index := some (foff, 1), disp := 0 })
    if gpN > 0 then
      emitI (.alu .add .w32 (.mem { m with disp := m.disp + 0 }) (.imm (8 * gpN : Int)))
    if fpN > 0 then
      emitI (.alu .add .w32 (.mem { m with disp := m.disp + 4 }) (.imm (16 * fpN : Int)))
    let mut gpI := 0
    let mut fpI := 0
    let dm ← addrMem d
    if info.sse128 then
      -- `_Decimal128`: 16 bytes from reg_save_area + fp_offset in one go
      let x ← freshX
      emitI (.sse .movapd (.xmm x) (.mem { base := .reg fpa, disp := 0 }))
      emitI (.sse .movapd (.mem dm) (.xmm x))
    else
      for k in [0:cls.length] do
        let n := min 8 (info.size - 8 * k)
        let src : Mem :=
          if cls.getD k Cls.integer == Cls.sse then
            { base := .reg fpa, disp := (16 * fpI : Int) }
          else
            { base := .reg gpa, disp := (8 * gpI : Int) }
        copyBytes { dm with disp := dm.disp + (8 * k : Int) } src n
        if cls.getD k Cls.integer == Cls.sse then
          fpI := fpI + 1
        else
          gpI := gpI + 1
    emitI (.jmp (.sym ldone))
    emitLabel lov
    -- overflow path
    let al := max 8 (min info.align 16)
    if al > 8 then
      emitI (.alu .add .w64 (.reg a) (.imm ((al - 1 : Int))))
      emitI (.alu .and .w64 (.reg a) (.imm (-(al : Int))))
    emitI (.mov .w64 (.mem { m with disp := m.disp + 8 }) (.reg a))
    emitI (.alu .add .w64 (.mem { m with disp := m.disp + 8 }) (.imm (abiAlignUp info.size 8)))
    copyBytes (← addrMem d) { base := .reg a, disp := 0 } info.size
    emitLabel ldone

/-- `va_copy(dst, src)`: the `va_list` is 24 bytes of plain memory. -/
def lowerVaCopy (d s : IR.Val) : MBuilder Unit := do
  copyBytes (← addrMem d) (← addrMem s) 24

end C23.CG
