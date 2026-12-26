/-
  Tests.Unit.Impl.W2_CGABI — implementer-owned unit tests of task W2-CGABI (group "impl-w2-cgabi").
  Focused checks of the System V AMD64 ABI layer: eightbyte classification, argument placement
  (register assignment, all-or-nothing, stack alignment), sret detection and the varargs
  lowering family.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_CGABI
open C23 C23.IR C23.X86 C23.CG C23.Test

/-! ### Harness (mirrors Tests/Unit/CG.lean) -/

def mod0 : IR.Module := { globals := #[], funcs := #[], externs := [] }

/-- Single-block, no-parameter function `t` returning void. -/
def fnOf (insts : Array IR.Inst) (term : IR.Term) : IR.Func :=
  { name := "t", params := [], ret := .void,
    blocks := #[{ label := 0, insts := insts, term := term }],
    slots := #[], numVRegs := 32 }

/-- Single-block function with scalar parameters. -/
def fnP (ps : List (IR.VReg × IR.Ty)) (insts : Array IR.Inst) (term : IR.Term) : IR.Func :=
  { fnOf insts term with params := ps.map (fun (r, t) => .scalar r t) }

/-- Single-block function with frame slots. -/
def fnS (ss : Array (Nat × Nat)) (insts : Array IR.Inst) (term : IR.Term) : IR.Func :=
  { fnOf insts term with slots := ss.map (fun (s, a) => { size := s, align := a }) }

/-- Machine instructions of the selection of `f` (empty when selection failed). -/
def instsOf (f : IR.Func) : Array X86.Instr :=
  match (CG.selectFunc mod0 f).toOption with
  | none => #[]
  | some mf => mf.items.filterMap (fun it => match it with | .instr i => some i | .label _ => none)

def anyI (p : X86.Instr → Bool) (f : IR.Func) : Bool := (instsOf f).any p

def countI (p : X86.Instr → Bool) (f : IR.Func) : Nat :=
  (instsOf f).foldl (fun n i => if p i then n + 1 else n) 0

/-- A `mov w` where exactly one operand is a memory access. -/
def isMemMov (w : Width) : X86.Instr → Bool
  | .mov ww a b => ww == w && (match a, b with
      | .mem _, .mem _ => false
      | .mem _, _ => true
      | _, .mem _ => true
      | _, _ => false)
  | _ => false

/-! ### Classification fixtures -/

def aggII : IR.AggInfo := { size := 16, align := 8, scalars := [(0, .i64), (8, .i64)] }
def aggDD : IR.AggInfo := { size := 16, align := 8, scalars := [(0, .f64), (8, .f64)] }
def aggID : IR.AggInfo := { size := 16, align := 8, scalars := [(0, .i64), (8, .f64)] }
def aggIII : IR.AggInfo := { size := 24, align := 8, scalars := [(0, .i64), (8, .i64), (16, .i64)] }
def aggCC : IR.AggInfo := { size := 2, align := 1, scalars := [(0, .i8), (1, .i8)] }
def aggLD : IR.AggInfo := { size := 32, align := 16, scalars := [(0, .f80), (16, .f64)] }

/-- Exact-list matchers (avoid relying on a `BEq (List Cls)` instance). -/
def isOneInt : List Cls → Bool
  | [Cls.integer] => true | _ => false
def isOneSse : List Cls → Bool
  | [Cls.sse] => true | _ => false
def isTwoInt : List Cls → Bool
  | [Cls.integer, Cls.integer] => true | _ => false
def isTwoSse : List Cls → Bool
  | [Cls.sse, Cls.sse] => true | _ => false
def isIntSse : List Cls → Bool
  | [Cls.integer, Cls.sse] => true | _ => false

/-- Six INTEGER eightbytes exactly exhaust the GP register file. -/
def st6 : AbiState :=
  (List.range 6).foldl (fun st _ => (placeArg st [Cls.integer] 8 8).1) ({ nGp := 0, nSse := 0, nStk := 0 } : AbiState)

/-! ### Varargs fixtures -/

def vaStart0 : IR.Func :=
  { fnS #[(24, 8)] #[.vaStart (.slot 0 0)] (.ret none) with variadic := true }

/-- Variadic function with two named i64 parameters: gp_offset starts at 16. -/
def vaStart2 : IR.Func :=
  { fnP [(0, .i64), (1, .i64)] #[.vaStart (.slot 0 0)] (.ret none) with
    variadic := true, slots := #[{ size := 24, align := 8 }] }

def vaArgI32 : IR.Func :=
  { fnS #[(24, 8)] #[.vaArg 1 .i32 (.slot 0 0)] (.ret none) with variadic := true }

def vaArgF64 : IR.Func :=
  { fnS #[(24, 8)] #[.vaArg 1 .f64 (.slot 0 0)] (.ret none) with variadic := true }

def vaCopyFn : IR.Func :=
  { fnS #[(24, 8), (24, 8)] #[.vaCopy (.slot 1 0) (.slot 0 0)] (.ret none) with variadic := true }

/-- Variadic call passing one 16-byte `{i64,i64}` aggregate by value. -/
def callVarAggII : IR.Func :=
  fnS #[(16, 8)] #[.call .none (.global "f" 0) [.agg (.slot 0 0) aggII] true 0] (.ret none)

/-- Variadic call passing one 16-byte `{double,double}` aggregate by value. -/
def callVarAggDD : IR.Func :=
  fnS #[(16, 8)] #[.call .none (.global "f" 0) [.agg (.slot 0 0) aggDD] true 0] (.ret none)

/-- `va_arg(ap, {i64,i64})` into slot 1, `ap` in slot 0. -/
def vaArgAggII : IR.Func :=
  { fnS #[(24, 8), (16, 8)] #[.vaArgAgg (.slot 1 0) aggII (.slot 0 0)] (.ret none) with
    variadic := true }

/-- `va_arg(ap, {double,double})` into slot 1, `ap` in slot 0. -/
def vaArgAggDD : IR.Func :=
  { fnS #[(24, 8), (16, 8)] #[.vaArgAgg (.slot 1 0) aggDD (.slot 0 0)] (.ret none) with
    variadic := true }

/-- `va_arg(ap, {i64,double})` into slot 1, `ap` in slot 0. -/
def vaArgAggID : IR.Func :=
  { fnS #[(24, 8), (16, 8)] #[.vaArgAgg (.slot 1 0) aggID (.slot 0 0)] (.ret none) with
    variadic := true }

/-- `va_arg(ap, 24-byte struct)` (MEMORY class) into slot 1, `ap` in slot 0. -/
def vaArgAggIII : IR.Func :=
  { fnS #[(24, 8), (24, 8)] #[.vaArgAgg (.slot 1 0) aggIII (.slot 0 0)] (.ret none) with
    variadic := true }

/-! ### sret fixtures -/

def fRetIII : IR.Func := { fnOf #[] (.ret none) with ret := .agg aggIII }
def fRetII : IR.Func := { fnOf #[] (.ret none) with ret := .agg aggII }

def cases : List Case := [
  -- classification of scalars
  check "cgabi: long double classifies as MEMORY" (fun _ => (scalarCls .f80).isEmpty)
    "long double not MEMORY",
  check "cgabi: integer scalars classify as INTEGER" (fun _ =>
    isOneInt (scalarCls .i64) && isOneInt (scalarCls .i32) && isOneInt (scalarCls .i16) &&
    isOneInt (scalarCls .i8)) "integer scalars not INTEGER",
  check "cgabi: float scalars classify as SSE" (fun _ =>
    isOneSse (scalarCls .f32) && isOneSse (scalarCls .f64)) "float scalars not SSE",
  -- classification of aggregates
  check "cgabi: {i64,i64} is two INTEGER eightbytes" (fun _ => isTwoInt (eightbyteCls aggII))
    "{i64,i64} wrong",
  check "cgabi: {double,double} is two SSE eightbytes" (fun _ => isTwoSse (eightbyteCls aggDD))
    "{double,double} wrong",
  check "cgabi: {i64,double} is INTEGER then SSE" (fun _ => isIntSse (eightbyteCls aggID))
    "{i64,double} wrong",
  check "cgabi: 24-byte struct is MEMORY" (fun _ => (eightbyteCls aggIII).isEmpty)
    "24-byte struct not MEMORY",
  check "cgabi: {i8,i8} packs into one INTEGER eightbyte" (fun _ => isOneInt (eightbyteCls aggCC))
    "{i8,i8} wrong",
  check "cgabi: struct with long double is MEMORY" (fun _ => (eightbyteCls aggLD).isEmpty)
    "long-double struct not MEMORY",
  -- alignment helper
  check "cgabi: abiAlignUp rounds up" (fun _ =>
    abiAlignUp 1 16 == 16 && abiAlignUp 17 16 == 32 && abiAlignUp 5 8 == 8 &&
    abiAlignUp 0 8 == 0) "abiAlignUp wrong",
  -- argument placement
  check "cgabi: six INTEGER args fill the GP register file" (fun _ =>
    st6.nGp == 6 && st6.nSse == 0 && st6.nStk == 0) "six INTEGER args wrong",
  check "cgabi: 7th INTEGER argument goes on the stack" (fun _ =>
    match placeArg st6 [Cls.integer] 8 8 with
    | (_, ArgLoc.stack off) => off == 0
    | _ => false) "7th INTEGER arg not on stack",
  check "cgabi: INTEGER+SSE pair takes one GPR and one XMM" (fun _ =>
    match placeArg { nGp := 0, nSse := 0, nStk := 0 } [Cls.integer, Cls.sse] 16 8 with
    | (st, ArgLoc.regs [(g1, i1), (g2, i2)]) =>
      st.nGp == 1 && st.nSse == 1 && !g1 && i1 == 0 && g2 && i2 == 0
    | _ => false) "INTEGER+SSE pair wrong",
  check "cgabi: register assignment is all-or-nothing" (fun _ =>
    match placeArg { nGp := 5, nSse := 0, nStk := 0 } [Cls.integer, Cls.integer] 16 8 with
    | (_, ArgLoc.stack _) => true
    | _ => false) "two-eightbyte aggregate split",
  check "cgabi: MEMORY-class argument keeps 16-byte stack alignment" (fun _ =>
    match placeArg { nGp := 0, nSse := 0, nStk := 1 } [] 16 16 with
    | (_, ArgLoc.stack off) => off == 16
    | _ => false) "MEMORY arg not 16-aligned",
  -- sret detection
  check "cgabi: 24-byte return is sret" (fun _ => retIsSret fRetIII) "24-byte return not sret",
  check "cgabi: 16-byte return is not sret" (fun _ => !retIsSret fRetII)
    "16-byte return marked sret",
  check "cgabi: void return is not sret" (fun _ => !retIsSret (fnOf #[] (.ret none)))
    "void return marked sret",
  -- varargs lowering
  check "cgabi: va_start sets fp_offset to 48" (fun _ =>
    anyI (fun | .mov .w32 _ (.imm 48) => true | _ => false) vaStart0)
    "va_start does not set fp_offset to 48",
  check "cgabi: va_start sets gp_offset past named params" (fun _ =>
    anyI (fun | .mov .w32 _ (.imm 16) => true | _ => false) vaStart2)
    "va_start does not set gp_offset to 16",
  check "cgabi: va_arg(int) compares gp_offset against 48" (fun _ =>
    anyI (fun | .alu .cmp .w32 _ (.imm 48) => true | _ => false) vaArgI32)
    "va_arg(int) does not compare against 48",
  check "cgabi: va_arg(double) compares fp_offset against 176" (fun _ =>
    anyI (fun | .alu .cmp .w32 _ (.imm 176) => true | _ => false) vaArgF64)
    "va_arg(double) does not compare against 176",
  check "cgabi: va_copy copies the 24-byte va_list" (fun _ =>
    countI (isMemMov .w64) vaCopyFn >= 6)
    "va_copy does not copy 24 bytes",
  -- variadic calls classify small aggregates (F1)
  check "cgabi: variadic call passes a 16-byte INTEGER aggregate in GP registers"
    (fun _ =>
      anyI (fun | .mov .w64 (.reg (GPR.phys .rdi)) (.reg _) => true | _ => false) callVarAggII &&
      anyI (fun | .mov .w64 (.reg (GPR.phys .rsi)) (.reg _) => true | _ => false) callVarAggII)
    "variadic aggregate not passed in GP registers",
  check "cgabi: variadic aggregate call counts aggregate SSE eightbytes in %al"
    (fun _ =>
      anyI (fun | .mov .w32 (.reg (GPR.phys .rax)) (.imm 2) => true | _ => false) callVarAggDD)
    "%al not 2 for a two-SSE-eightbyte aggregate",
  check "cgabi: variadic call with no SSE argument zeroes %al"
    (fun _ =>
      anyI (fun | .alu .xor .w32 (.reg (GPR.phys .rax)) (.reg (GPR.phys .rax)) => true | _ => false) callVarAggII)
    "%al not zeroed for an all-INTEGER variadic call",
  -- aggregate va_arg reads the register save area (F3)
  check "cgabi: va_arg({i64,i64}) checks gp_offset against 40 (exact fit allowed)"
    (fun _ => anyI (fun | .alu .cmp .w32 _ (.imm 40) => true | _ => false) vaArgAggII)
    "gp_offset bound wrong for a two-GP aggregate",
  check "cgabi: va_arg({double,double}) checks fp_offset against 160 (exact fit allowed)"
    (fun _ => anyI (fun | .alu .cmp .w32 _ (.imm 160) => true | _ => false) vaArgAggDD)
    "fp_offset bound wrong for a two-SSE aggregate",
  check "cgabi: va_arg({i64,double}) checks gp_offset 48 and fp_offset 176"
    (fun _ =>
      anyI (fun | .alu .cmp .w32 _ (.imm 48) => true | _ => false) vaArgAggID &&
      anyI (fun | .alu .cmp .w32 _ (.imm 176) => true | _ => false) vaArgAggID)
    "mixed aggregate bounds wrong",
  check "cgabi: va_arg of a MEMORY aggregate never touches the register save area"
    (fun _ =>
      !anyI (fun | .alu .cmp .w32 _ (.imm 40) => true | _ => false) vaArgAggIII &&
      !anyI (fun | .alu .cmp .w32 _ (.imm 160) => true | _ => false) vaArgAggIII)
    "MEMORY aggregate va_arg checks the register area"
]

def group : Group := { name := "impl-w2-cgabi", cases := cases }

end Tests.Unit.Impl.W2_CGABI
