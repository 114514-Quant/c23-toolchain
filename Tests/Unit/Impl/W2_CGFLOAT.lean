/-
  Tests.Unit.Impl.W2_CGFLOAT — implementer-owned unit tests of task W2-CGFLOAT (group
  "impl-w2-cgfloat"). Focused checks of the float instruction selection beyond the Wave-1
  `float:` vectors: f32/f64 SSE arithmetic, NaN-exact comparisons, int↔float conversions
  (including the unsigned 64-bit sequences) and the x87 f80 (long double) sequences.
  Every case must pass.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_CGFLOAT
open C23 C23.Test

/-! ### Hand-built IR helpers (mirroring `Tests.Unit.CG`) -/

def mod0 : IR.Module := { globals := #[], funcs := #[], externs := [] }

/-- Single-block, no-parameter function `t` returning void. -/
def fnOf (insts : Array IR.Inst) (term : IR.Term) : IR.Func :=
  { name := "t", params := [], ret := .void,
    blocks := #[{ label := 0, insts := insts, term := term }],
    slots := #[], numVRegs := 32 }

/-- Instruction selection of `f` (`none` = selection failed). -/
def selIs (f : IR.Func) : Array X86.Instr :=
  match (CG.selectFunc mod0 f).toOption with
  | none => #[]
  | some mf => mf.items.filterMap (fun it => match it with | .instr i => some i | _ => none)

def anyIs (p : X86.Instr → Bool) (f : IR.Func) : Bool := (selIs f).any p
def allIs (p : X86.Instr → Bool) (f : IR.Func) : Bool := (selIs f).all p

/-- Selection succeeds and every instruction satisfies `p`. -/
def allOk (p : X86.Instr → Bool) (f : IR.Func) : Bool :=
  match (CG.selectFunc mod0 f).toOption with
  | none => false
  | some _ => allIs p f

/-! ### Instruction predicates -/

def isSse (op : X86.SseOp) : X86.Instr → Bool
  | X86.Instr.sse o _ _ => o == op
  | _ => false

def isCvt (op : X86.CvtOp) : X86.Instr → Bool
  | X86.Instr.cvt o _ _ _ => o == op
  | _ => false

def isSetcc (c : X86.Cond) : X86.Instr → Bool
  | X86.Instr.setcc cc _ => cc == c
  | _ => false

def isCmov (c : X86.Cond) : X86.Instr → Bool
  | X86.Instr.cmov cc _ _ _ => cc == c
  | _ => false

def isJcc (c : X86.Cond) : X86.Instr → Bool
  | X86.Instr.jcc cc _ => cc == c
  | _ => false

def isCmovAny : X86.Instr → Bool
  | X86.Instr.cmov _ _ _ _ => true
  | _ => false

def isX87 : X86.Instr → Bool
  | X86.Instr.x87 _ => true
  | _ => false

def isFld (bytes : Nat) : X86.Instr → Bool
  | X86.Instr.x87 (X86.X87Op.fldMem n _) => n == bytes
  | _ => false

def isFst (bytes : Nat) : X86.Instr → Bool
  | X86.Instr.x87 (X86.X87Op.fstpMem n _) => n == bytes
  | _ => false

def isFisttp : X86.Instr → Bool
  | X86.Instr.x87 (X86.X87Op.fisttpMem _ _) => true
  | _ => false

def isFucomip : X86.Instr → Bool
  | X86.Instr.x87 (X86.X87Op.fucomip _) => true
  | _ => false

def noX87 : X86.Instr → Bool
  | X86.Instr.x87 _ => false
  | _ => true

/-! ### Test programs -/

def fsub32 : IR.Func := fnOf #[.bin 1 .fsub .f32 (.fimm 0) (.fimm 0)] (.ret none)
def fmul32 : IR.Func := fnOf #[.bin 1 .fmul .f32 (.fimm 0) (.fimm 0)] (.ret none)
def fdiv32 : IR.Func := fnOf #[.bin 1 .fdiv .f32 (.fimm 0) (.fimm 0)] (.ret none)
def fneg32 : IR.Func := fnOf #[.un 1 .fneg .f32 (.fimm 0)] (.ret none)
def fcmp32 : IR.Func := fnOf #[.cmp 1 .foeq .f32 (.fimm 0) (.fimm 0)] (.ret none)
def fcmp64 : IR.Func := fnOf #[.cmp 1 .fune .f64 (.fimm 0) (.fimm 0)] (.ret none)
def fadd80 : IR.Func := fnOf #[.bin 1 .fadd .f80 (.fimm 0) (.fimm 0)] (.ret none)
def fneg80 : IR.Func := fnOf #[.un 1 .fneg .f80 (.fimm 0)] (.ret none)
def fcmp80 : IR.Func := fnOf #[.cmp 1 .foeq .f80 (.fimm 0) (.fimm 0)] (.ret none)
def fptosi80 : IR.Func := fnOf #[.conv 1 .fptosi .f80 .i64 (.fimm 0)] (.ret none)
def fconv80 : IR.Func := fnOf #[.conv 1 .fpext .f32 .f80 (.fimm 0)] (.ret none)
def ftrunc80 : IR.Func := fnOf #[.conv 1 .fptrunc .f80 .f32 (.fimm 0)] (.ret none)
def fptoui64 : IR.Func := fnOf #[.conv 1 .fptoui .f64 .i64 (.fimm 0)] (.ret none)
def fptoui80 : IR.Func := fnOf #[.conv 1 .fptoui .f80 .i64 (.fimm 0)] (.ret none)
def fload32 : IR.Func := fnOf #[.load 1 .f32 (.slot 0 0)] (.ret none)
def fload80 : IR.Func := fnOf #[.load 1 .f80 (.slot 0 0)] (.ret none)
def fstore80 : IR.Func := fnOf #[.store .f80 (.slot 0 0) (.fimm 0)] (.ret none)

/-! ### Cases -/

def cases : List Case := [
  check "f32 sub selects subss" (fun _ => anyIs (isSse .subss) fsub32) "no subss",
  check "f32 mul selects mulss" (fun _ => anyIs (isSse .mulss) fmul32) "no mulss",
  check "f32 div selects divss" (fun _ => anyIs (isSse .divss) fdiv32) "no divss",
  check "f32 negate selects xorps" (fun _ => anyIs (isSse .xorps) fneg32) "no xorps",
  check "f32 compare selects ucomiss" (fun _ => anyIs (isSse .ucomiss) fcmp32) "no ucomiss",
  check "f32 ordered-eq result via sete" (fun _ => anyIs (isSetcc .e) fcmp32) "no sete",
  check "f64 unordered-ne result via setp" (fun _ => anyIs (isSetcc .p) fcmp64) "no setp",
  check "f32 load selects movss" (fun _ => anyIs (isSse .movss) fload32) "no movss",
  check "f80 add uses x87" (fun _ => anyIs isX87 fadd80) "no x87",
  check "f80 negate uses fchs" (fun _ => anyIs (fun i => i == X86.Instr.x87 X86.X87Op.fchs) fneg80) "no fchs",
  check "f80 compare uses fucomip" (fun _ => anyIs isFucomip fcmp80) "no fucomip",
  check "f80 load uses fld 10" (fun _ => anyIs (isFld 10) fload80) "no fld 10",
  check "f80 store uses fstp 10" (fun _ => anyIs (isFst 10) fstore80) "no fstp 10",
  check "f80 to i64 truncates via fisttp" (fun _ => anyIs isFisttp fptosi80) "no fisttp",
  check "f32 to f80 loads via fld 4" (fun _ => anyIs (isFld 4) fconv80) "no fld 4",
  check "f80 to f32 stores via fstp 4" (fun _ => anyIs (isFst 4) ftrunc80) "no fstp 4",
  check "f80 add allocates a 16-byte slot"
    (fun _ => match (CG.selectFunc mod0 fadd80).toOption with
      | some mf => mf.slots.contains (16, 16)
      | none => false) "no 16-byte slot",
  check "f64 to u64 range-checks via ucomisd + jb, no cmov"
    (fun _ => anyIs (isSse .ucomisd) fptoui64 && anyIs (isJcc .b) fptoui64
      && !(anyIs isCmovAny fptoui64)) "bad f64->u64 shape",
  check "f80 to u64 range-checks via fucomip + fisttp, no cmov"
    (fun _ => anyIs isFucomip fptoui80 && anyIs isFisttp fptoui80
      && !(anyIs isCmovAny fptoui80)) "bad f80->u64 shape",
  check "f32 code uses no x87" (fun _ => allOk noX87 fload32) "x87 in f32 code"
]

def group : Group := { name := "impl-w2-cgfloat", cases := cases }

end Tests.Unit.Impl.W2_CGFLOAT
