/-
  Tests.Unit.CG — unit test group "cg". Code-generator vectors on hand-built IR (structure checks):
  instruction selection (`isel:`/`float:`), System V ABI parameter passing (`abi:`), register
  allocation (`regalloc:`) and stack-frame finalisation (`frame:`) over the pipeline
  `selectFunc → allocate → finalize`.
  OWNER: see tasks_manifest.json (Wave 1 writes the vectors; Wave 2 implementations must pass them).
-/
import C23.Test.Unit
import C23.CG.Main

namespace Tests.Unit.CG
open C23 C23.IR C23.X86 C23.Test

/-! ### Hand-built IR helpers -/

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

/-- Instruction selection of `f` (`none` = selection failed). -/
def sel (f : IR.Func) : Option CG.MFunc := (CG.selectFunc mod0 f).toOption

/-- Machine instructions of the selection result (empty when selection failed). -/
def selI (f : IR.Func) : Array X86.Instr :=
  match sel f with
  | none => #[]
  | some mf => mf.items.filterMap (fun it => match it with | .instr i => some i | .label _ => none)

def anyI (p : X86.Instr → Bool) (f : IR.Func) : Bool := (selI f).any p
def allI (p : X86.Instr → Bool) (f : IR.Func) : Bool := (selI f).all p

/-! ### Instruction predicates -/

def isAlu (op : AluOp) (w : Width) : X86.Instr → Bool
  | .alu o ww _ _ => o == op && ww == w
  | _ => false

def isUnary (op : UnaryOp) (w : Width) : X86.Instr → Bool
  | .unary o ww _ => o == op && ww == w
  | _ => false

def isShift (op : ShiftOp) : X86.Instr → Bool
  | .shift o _ _ _ => o == op
  | _ => false

def isSetcc (c : Cond) : X86.Instr → Bool
  | .setcc cc _ => cc == c
  | _ => false

def isSse (op : SseOp) : X86.Instr → Bool
  | .sse o _ _ => o == op
  | _ => false

def isCvt (op : CvtOp) : X86.Instr → Bool
  | .cvt o _ _ _ => o == op
  | _ => false

/-- Integer-only instruction classes (no SSE / x87). -/
def isIntClass : X86.Instr → Bool
  | .sse .. | .cvt .. | .x87 .. => false
  | _ => true

/-- The instruction writes physical register `r` (from the def/use contract). -/
def writesReg (r : Reg) (i : X86.Instr) : Bool :=
  i.gprDefUse.1.any (fun g => match g with | .phys p => p == r | _ => false)

/-- The instruction reads physical register `r`. -/
def readsReg (r : Reg) (i : X86.Instr) : Bool :=
  i.gprDefUse.2.any (fun g => match g with | .phys p => p == r | _ => false)

/-- Physical GPRs written before the first `call` (argument setup). -/
def regsBeforeCall (mf : CG.MFunc) : List Reg := Id.run do
  let mut out : List Reg := []
  for it in mf.items do
    match it with
    | .instr (.call _) => return out.reverse
    | .instr i => out := out ++ (i.gprDefUse.1.filterMap (fun g =>
        match g with | .phys p => some p | _ => none))
    | .label _ => pure ()
  return out.reverse

/-- Physical xmm numbers written before the first `call`. -/
def xmmsBeforeCall (mf : CG.MFunc) : List Nat := Id.run do
  let mut out : List Nat := []
  for it in mf.items do
    match it with
    | .instr (.call _) => return out.reverse
    | .instr (.sse _ (.xmm (.phys n)) _) => out := n :: out
    | _ => pure ()
  return out.reverse

/-- `%al` is set to the immediate `n` before the first call (variadic ABI rule). -/
def setsAl (n : Int) (mf : CG.MFunc) : Bool := Id.run do
  for it in mf.items do
    match it with
    | .instr (.call _) => return false
    | .instr (.mov _ (.reg (.phys .rax)) (.imm k)) => if k == n then return true
    | .instr (.alu .xor _ (.reg (.phys .rax)) (.reg (.phys .rax))) => if n == 0 then return true
    | _ => pure ()
  return false

/-! ### isel: integer instruction selection -/

def addI32 : IR.Func := fnOf #[.bin 1 .add .i32 (.imm 1) (.imm 2)] (.ret none)
def subI64 : IR.Func := fnOf #[.bin 1 .sub .i64 (.imm 7) (.imm 2)] (.ret none)
def mulI64 : IR.Func := fnOf #[.bin 1 .mul .i64 (.imm 7) (.imm 6)] (.ret none)
def logicI32 : IR.Func :=
  fnOf #[.bin 1 .and .i32 (.imm 12) (.imm 10), .bin 2 .or .i32 (.imm 12) (.imm 3),
        .bin 3 .xor .i32 (.imm 12) (.imm 5)] (.ret none)
def addI8 : IR.Func := fnOf #[.bin 1 .add .i8 (.imm 1) (.imm 2)] (.ret none)
def addI16 : IR.Func := fnOf #[.bin 1 .add .i16 (.imm 1) (.imm 2)] (.ret none)
def sdivI64 : IR.Func := fnP [(0, .i64)] #[.bin 1 .sdiv .i64 (.reg 0) (.imm 2)] (.ret none)
def sremI64 : IR.Func := fnP [(0, .i64)] #[.bin 1 .srem .i64 (.reg 0) (.imm 2)] (.ret none)
def udivI64 : IR.Func := fnP [(0, .i64)] #[.bin 1 .udiv .i64 (.reg 0) (.imm 2)] (.ret none)
def shlI32 : IR.Func := fnP [(0, .i32)] #[.bin 1 .shl .i32 (.reg 0) (.imm 3)] (.ret none)
def ashrI32 : IR.Func := fnP [(0, .i32)] #[.bin 1 .ashr .i32 (.reg 0) (.imm 3)] (.ret none)
def lshrI32 : IR.Func := fnP [(0, .i32)] #[.bin 1 .lshr .i32 (.reg 0) (.imm 3)] (.ret none)
def cmpEqI32 : IR.Func := fnOf #[.cmp 1 .eq .i32 (.imm 1) (.imm 2)] (.ret none)
def cmpSltI32 : IR.Func := fnOf #[.cmp 1 .slt .i32 (.imm 1) (.imm 2)] (.ret none)
def cmpUltI32 : IR.Func := fnOf #[.cmp 1 .ult .i32 (.imm 1) (.imm 2)] (.ret none)
def cmpSgtI64 : IR.Func := fnOf #[.cmp 1 .sgt .i64 (.imm 1) (.imm 2)] (.ret none)
def cmpUleI32 : IR.Func := fnOf #[.cmp 1 .ule .i32 (.imm 1) (.imm 2)] (.ret none)
def copyI64 : IR.Func := fnOf #[.copy 1 .i64 (.imm 7)] (.ret none)
def sextI32 : IR.Func := fnOf #[.conv 1 .sext .i32 .i64 (.imm 5)] (.ret none)
def zextI8 : IR.Func := fnOf #[.conv 1 .zext .i8 .i32 (.imm 5)] (.ret none)
def truncI64 : IR.Func := fnOf #[.conv 1 .trunc .i64 .i32 (.imm 5)] (.ret none)
def loadI32 : IR.Func := fnS #[(8, 8)] #[.load 1 .i32 (.slot 0 0)] (.ret none)
def storeGlobal : IR.Func := fnOf #[.store .i64 (.global "g" 0) (.imm 1)] (.ret none)
def callDirect : IR.Func := fnOf #[.call .none (.global "f" 0) [] false 0] (.ret none)
def callIndirect : IR.Func := fnP [(0, .i64)] #[.call .none (.reg 0) [] false 0] (.ret none)
def retI64 : IR.Func :=
  { fnOf #[] (.ret (some (.imm 42))) with ret := .scalar .i64 }
def trapFn : IR.Func := fnOf #[.trap] (.ret none)
def brFn : IR.Func :=
  { fnOf #[] (.br (.imm 1) 1 2) with
    blocks := #[{ label := 0, insts := #[], term := .br (.imm 1) 1 2 },
                { label := 1, insts := #[], term := .ret none },
                { label := 2, insts := #[], term := .ret none }] }
def switchFn : IR.Func :=
  { fnOf #[] (.switch (.imm 1) .i32 [(1, 1), (2, 2)] 3) with
    blocks := #[{ label := 0, insts := #[], term := .switch (.imm 1) .i32 [(1, 1), (2, 2)] 3 },
                { label := 1, insts := #[], term := .ret none },
                { label := 2, insts := #[], term := .ret none },
                { label := 3, insts := #[], term := .ret none }] }

def iselCases : List Case := [
  check "isel: i32 add selection succeeds" (fun _ => (sel addI32).isSome) "selectFunc failed on i32 add",
  check "isel: i32 add selects alu add w32" (fun _ => anyI (isAlu .add .w32) addI32) "no addl",
  check "isel: i64 sub selects alu sub w64" (fun _ => anyI (isAlu .sub .w64) subI64) "no subq",
  check "isel: i64 mul selects imul" (fun _ =>
    anyI (fun | .imul2 _ _ _ => true | .imul3 _ _ _ _ => true | _ => false) mulI64) "no imul",
  check "isel: i32 and selects alu and w32" (fun _ => anyI (isAlu .and .w32) logicI32) "no andl",
  check "isel: i32 or selects alu or w32" (fun _ => anyI (isAlu .or .w32) logicI32) "no orl",
  check "isel: i32 xor selects alu xor w32" (fun _ => anyI (isAlu .xor .w32) logicI32) "no xorl",
  check "isel: i8 add selection succeeds" (fun _ => (sel addI8).isSome) "selectFunc failed on i8 add",
  check "isel: i16 add selection succeeds" (fun _ => (sel addI16).isSome) "selectFunc failed on i16 add",
  check "isel: sdiv selects idiv w64" (fun _ => anyI (isUnary .idiv .w64) sdivI64) "no idivq",
  check "isel: sdiv sign-extends with cdq w64" (fun _ => anyI (fun | .cdq .w64 => true | _ => false) sdivI64) "no cqo",
  check "isel: srem takes remainder from rdx" (fun _ =>
    anyI (fun | .mov _ _ (.reg (.phys .rdx)) => true | _ => false) sremI64) "remainder not read from rdx",
  check "isel: udiv selects div w64" (fun _ => anyI (isUnary .div .w64) udivI64) "no divq",
  check "isel: udiv zeroes rdx" (fun _ =>
    anyI (fun | .alu .xor _ (.reg (.phys .rdx)) (.reg (.phys .rdx)) => true | _ => false) udivI64) "rdx not zeroed",
  check "isel: shl selects shift shl" (fun _ => anyI (isShift .shl) shlI32) "no shl",
  check "isel: ashr selects shift sar" (fun _ => anyI (isShift .sar) ashrI32) "no sar",
  check "isel: lshr selects shift shr" (fun _ => anyI (isShift .shr) lshrI32) "no shr",
  check "isel: eq compare selects setcc e" (fun _ => anyI (isSetcc .e) cmpEqI32) "no sete",
  check "isel: slt compare selects setcc l" (fun _ => anyI (isSetcc .l) cmpSltI32) "no setl",
  check "isel: ult compare selects setcc b" (fun _ => anyI (isSetcc .b) cmpUltI32) "no setb",
  check "isel: sgt compare selects setcc g" (fun _ => anyI (isSetcc .g) cmpSgtI64) "no setg",
  check "isel: ule compare selects setcc be" (fun _ => anyI (isSetcc .be) cmpUleI32) "no setbe",
  check "isel: compare result widened with movzx" (fun _ =>
    anyI (fun | .movzx _ _ _ _ => true | _ => false) cmpEqI32) "no movzx after setcc",
  check "isel: copy selects mov" (fun _ => anyI (fun | .mov _ _ _ => true | _ => false) copyI64) "no mov",
  check "isel: sext selects movsx" (fun _ => anyI (fun | .movsx _ _ _ _ => true | _ => false) sextI32) "no movsx",
  check "isel: zext selects movzx" (fun _ => anyI (fun | .movzx _ _ _ _ => true | _ => false) zextI8) "no movzx",
  check "isel: trunc selects mov w32" (fun _ => anyI (fun | .mov .w32 _ _ => true | _ => false) truncI64) "no movl",
  check "isel: load from slot selects mov from memory" (fun _ =>
    anyI (fun | .mov _ _ (.mem m) => (match m.base with | .slot _ => true | _ => false) | _ => false) loadI32)
    "no memory load",
  check "isel: store to global uses rip-relative memory" (fun _ =>
    anyI (fun | .mov _ (.mem m) _ => m.sym == some "g" | _ => false) storeGlobal) "no rip-relative store",
  check "isel: direct call selects call sym" (fun _ =>
    anyI (fun | .call (.sym s) => s == "f" | _ => false) callDirect) "no call f",
  check "isel: indirect call selects call ind" (fun _ =>
    anyI (fun | .call (.ind _) => true | _ => false) callIndirect) "no indirect call",
  check "isel: ret value placed in rax" (fun _ =>
    anyI (fun | .mov _ (.reg (.phys .rax)) _ => true | _ => false) retI64) "return value not in rax",
  check "isel: trap selects ud2" (fun _ => anyI (fun | .ud2 => true | _ => false) trapFn) "no ud2",
  check "isel: branch selects jcc and jmp" (fun _ =>
    anyI (fun | .jcc _ _ => true | _ => false) brFn && anyI (fun | .jmp _ => true | _ => false) brFn)
    "no jcc/jmp",
  check "isel: switch compares each case" (fun _ =>
    anyI (isAlu .cmp .w32) switchFn && anyI (fun | .jcc .e _ => true | _ => false) switchFn)
    "no compare chain",
  check "isel: block labels are function-scoped" (fun _ =>
    match sel brFn with
    | some mf => mf.items.contains (.label ".Lt.1")
    | none => false) "label .Lt.1 missing",
  check "isel: integer code emits no SSE/x87" (fun _ =>
    allI isIntClass addI32 && allI isIntClass sdivI64 && allI isIntClass brFn) "SSE/x87 in integer code"
]

/-! ### float: SSE2 / x87 instruction selection -/

def fadd64 : IR.Func := fnOf #[.bin 1 .fadd .f64 (.fimm 0) (.fimm 0)] (.ret none)
def fadd32 : IR.Func := fnOf #[.bin 1 .fadd .f32 (.fimm 0) (.fimm 0)] (.ret none)
def fsub64 : IR.Func := fnOf #[.bin 1 .fsub .f64 (.fimm 0) (.fimm 0)] (.ret none)
def fmul64 : IR.Func := fnOf #[.bin 1 .fmul .f64 (.fimm 0) (.fimm 0)] (.ret none)
def fdiv64 : IR.Func := fnOf #[.bin 1 .fdiv .f64 (.fimm 0) (.fimm 0)] (.ret none)
def fload64 : IR.Func := fnS #[(8, 8)] #[.load 1 .f64 (.slot 0 0)] (.ret none)
def fstore64 : IR.Func := fnS #[(8, 8)] #[.store .f64 (.slot 0 0) (.fimm 0)] (.ret none)
def fload32 : IR.Func := fnS #[(4, 4)] #[.load 1 .f32 (.slot 0 0)] (.ret none)
def fcmp64 : IR.Func := fnOf #[.cmp 1 .folt .f64 (.fimm 0) (.fimm 0)] (.ret none)
def fcmpeq64 : IR.Func := fnOf #[.cmp 1 .foeq .f64 (.fimm 0) (.fimm 0)] (.ret none)
def fcmpne64 : IR.Func := fnOf #[.cmp 1 .fune .f64 (.fimm 0) (.fimm 0)] (.ret none)
def fcmplt32 : IR.Func := fnOf #[.cmp 1 .folt .f32 (.fimm 0) (.fimm 0)] (.ret none)
def fneg64 : IR.Func := fnOf #[.un 1 .fneg .f64 (.fimm 0)] (.ret none)
def fpext32 : IR.Func := fnOf #[.conv 1 .fpext .f32 .f64 (.fimm 0)] (.ret none)
def fptrunc64 : IR.Func := fnOf #[.conv 1 .fptrunc .f64 .f32 (.fimm 0)] (.ret none)
def sitofpI64 : IR.Func := fnOf #[.conv 1 .sitofp .i64 .f64 (.imm 5)] (.ret none)
def fptosi32 : IR.Func := fnOf #[.conv 1 .fptosi .f64 .i32 (.fimm 0)] (.ret none)
def fadd80 : IR.Func := fnOf #[.bin 1 .fadd .f80 (.fimm 0) (.fimm 0)] (.ret none)
def fload80 : IR.Func := fnS #[(16, 16)] #[.load 1 .f80 (.slot 0 0)] (.ret none)
def fstore80 : IR.Func := fnS #[(16, 16)] #[.store .f80 (.slot 0 0) (.fimm 0)] (.ret none)

def floatCases : List Case := [
  check "float: f64 add selects addsd" (fun _ => anyI (isSse .addsd) fadd64) "no addsd",
  check "float: f32 add selects addss" (fun _ => anyI (isSse .addss) fadd32) "no addss",
  check "float: f64 sub selects subsd" (fun _ => anyI (isSse .subsd) fsub64) "no subsd",
  check "float: f64 mul selects mulsd" (fun _ => anyI (isSse .mulsd) fmul64) "no mulsd",
  check "float: f64 div selects divsd" (fun _ => anyI (isSse .divsd) fdiv64) "no divsd",
  check "float: f64 load selects movsd" (fun _ => anyI (isSse .movsd) fload64) "no movsd",
  check "float: f64 store selects movsd" (fun _ => anyI (isSse .movsd) fstore64) "no movsd",
  check "float: f32 load selects movss" (fun _ => anyI (isSse .movss) fload32) "no movss",
  -- C23 F.3 / IEC 60559: <, <=, >, >= are signalling comparisons (FE_INVALID on any NaN operand) → comis*;
  -- ==, != are quiet → ucomis* (raise only for sNaN).  Same selection as gcc.
  check "float: f64 ordered < selects signalling comisd" (fun _ => anyI (isSse .comisd) fcmp64 && !anyI (isSse .ucomisd) fcmp64) "no comisd (or ucomisd used)",
  check "float: f32 ordered < selects signalling comiss" (fun _ => anyI (isSse .comiss) fcmplt32 && !anyI (isSse .ucomiss) fcmplt32) "no comiss (or ucomiss used)",
  check "float: f64 == selects quiet ucomisd" (fun _ => anyI (isSse .ucomisd) fcmpeq64 && !anyI (isSse .comisd) fcmpeq64) "no ucomisd (or comisd used)",
  check "float: f64 != selects quiet ucomisd" (fun _ => anyI (isSse .ucomisd) fcmpne64 && !anyI (isSse .comisd) fcmpne64) "no ucomisd (or comisd used)",
  check "float: f64 negate selects xorpd" (fun _ => anyI (isSse .xorpd) fneg64) "no xorpd",
  check "float: f32→f64 selects cvtss2sd" (fun _ => anyI (isSse .cvtss2sd) fpext32) "no cvtss2sd",
  check "float: f64→f32 selects cvtsd2ss" (fun _ => anyI (isSse .cvtsd2ss) fptrunc64) "no cvtsd2ss",
  check "float: i64→f64 selects cvtsi2sd" (fun _ => anyI (isCvt .cvtsi2sd) sitofpI64) "no cvtsi2sd",
  check "float: f64→i32 selects cvttsd2si" (fun _ => anyI (isCvt .cvttsd2si) fptosi32) "no cvttsd2si",
  check "float: f80 add uses x87" (fun _ => anyI (fun | .x87 _ => true | _ => false) fadd80) "no x87",
  check "float: f80 load uses fld" (fun _ =>
    anyI (fun | .x87 (.fldMem n _) => n == 10 | _ => false) fload80) "no fldt",
  check "float: f80 store uses fstp" (fun _ =>
    anyI (fun | .x87 (.fstpMem n _) => n == 10 | _ => false) fstore80) "no fstpt",
  check "float: f64 code uses no x87" (fun _ => allI (fun | .x87 _ => false | _ => true) fadd64)
    "x87 in f64 code"
]

/-! ### abi: System V parameter passing -/

/-- Some instruction connects virtual register `k` with physical register `r`. -/
def paramFrom (k : Nat) (r : Reg) (f : IR.Func) : Bool :=
  anyI (fun i => i.gprsMentioned.contains (.virt k) && i.gprsMentioned.contains (.phys r)) f

def params6 : IR.Func :=
  fnP [(0, .i64), (1, .i64), (2, .i64), (3, .i64), (4, .i64), (5, .i64)]
    #[.bin 6 .add .i64 (.reg 0) (.reg 5)] (.ret none)

def call6 : IR.Func := fnOf #[.call .none (.global "f" 0)
  [.scalar .i64 (.imm 1), .scalar .i64 (.imm 2), .scalar .i64 (.imm 3),
   .scalar .i64 (.imm 4), .scalar .i64 (.imm 5), .scalar .i64 (.imm 6)] false 0] (.ret none)

def call7 : IR.Func := fnOf #[.call .none (.global "f" 0)
  [.scalar .i64 (.imm 1), .scalar .i64 (.imm 2), .scalar .i64 (.imm 3),
   .scalar .i64 (.imm 4), .scalar .i64 (.imm 5), .scalar .i64 (.imm 6),
   .scalar .i64 (.imm 7)] false 0] (.ret none)

def callRetI64 : IR.Func := fnOf #[.call (.scalar 1 .i64) (.global "f" 0) [] false 0] (.ret none)

def callVar : IR.Func :=
  fnOf #[.call .none (.global "f" 0) [.scalar .i64 (.imm 1)] true 0] (.ret none)

def callVarF64 : IR.Func :=
  fnOf #[.call .none (.global "f" 0) [.scalar .f64 (.fimm 0)] true 0] (.ret none)

/-- System V eightbyte layouts. -/
def aggII : IR.AggInfo := { size := 16, align := 8, scalars := [(0, .i64), (8, .i64)] }
def aggDD : IR.AggInfo := { size := 16, align := 8, scalars := [(0, .f64), (8, .f64)] }
def aggD : IR.AggInfo := { size := 8, align := 8, scalars := [(0, .f64)] }
def aggID : IR.AggInfo := { size := 16, align := 8, scalars := [(0, .i64), (8, .f64)] }
def aggDI : IR.AggInfo := { size := 16, align := 8, scalars := [(0, .f64), (8, .i64)] }
def aggIII : IR.AggInfo := { size := 24, align := 8, scalars := [(0, .i64), (8, .i64), (16, .i64)] }
def aggCC : IR.AggInfo := { size := 2, align := 1, scalars := [(0, .i8), (1, .i8)] }

def callAgg (info : IR.AggInfo) : IR.Func :=
  fnS #[(32, 8)] #[.call .none (.global "f" 0) [.agg (.slot 0 0) info] false 0] (.ret none)

def callSret : IR.Func :=
  fnS #[(32, 8)] #[.call (.agg (.slot 0 0) aggIII) (.global "f" 0) [] false 0] (.ret none)

/-- Callee returning a 24-byte struct: the hidden sret pointer takes %rdi, so the first
    named parameter arrives in %rsi. -/
def calleeSret : IR.Func :=
  { fnP [(0, .i64)] #[.store .i64 (.slot 0 0) (.reg 0)] (.ret none) with
    ret := .agg aggIII, slots := #[{ size := 24, align := 8 }] }

def vaStartFn : IR.Func :=
  { fnS #[(24, 8)] #[.vaStart (.slot 0 0)] (.ret none) with variadic := true }
def vaArgFn : IR.Func :=
  { fnS #[(24, 8)] #[.vaArg 1 .i32 (.slot 0 0)] (.ret none) with variadic := true }
def vaCopyFn : IR.Func :=
  { fnS #[(24, 8), (24, 8)] #[.vaCopy (.slot 1 0) (.slot 0 0)] (.ret none) with variadic := true }

/-- The call passes at least one argument on the stack (MEMORY class or exhausted registers):
    pushed, or stored into the outgoing argument area reserved via `MFunc.outgoingArgs`. -/
def usesStackArgs (f : IR.Func) : Bool :=
  (match sel f with | some mf => mf.outgoingArgs > 0 | none => false) ||
  anyI (fun | .mov _ _ (.mem m) => (match m.base with | .incomingArgs => true | _ => false)
            | .push _ => true | _ => false) f

def callWrites (r : Reg) (f : IR.Func) : Bool :=
  match sel f with
  | none => false
  | some mf => (regsBeforeCall mf).contains r

def callWritesX (n : Nat) (f : IR.Func) : Bool :=
  match sel f with
  | none => false
  | some mf => (xmmsBeforeCall mf).contains n

def callF80Arg : IR.Func :=
  fnOf #[.call .none (.global "f" 0) [.scalar .f80 (.fimm 0)] false 0] (.ret none)
def callF32Arg : IR.Func :=
  fnOf #[.call .none (.global "f" 0) [.scalar .f32 (.fimm 0)] false 0] (.ret none)
def callRetF64 : IR.Func :=
  fnOf #[.call (.scalar 1 .f64) (.global "f" 0) [] false 0] (.ret none)

def abiCases : List Case := [
  check "abi: param 1 arrives in rdi" (fun _ => paramFrom 0 .rdi params6) "param 0 not from rdi",
  check "abi: param 2 arrives in rsi" (fun _ => paramFrom 1 .rsi params6) "param 1 not from rsi",
  check "abi: param 3 arrives in rdx" (fun _ => paramFrom 2 .rdx params6) "param 2 not from rdx",
  check "abi: param 4 arrives in rcx" (fun _ => paramFrom 3 .rcx params6) "param 3 not from rcx",
  check "abi: param 5 arrives in r8" (fun _ => paramFrom 4 .r8 params6) "param 4 not from r8",
  check "abi: param 6 arrives in r9" (fun _ => paramFrom 5 .r9 params6) "param 5 not from r9",
  check "abi: call with 6 integer args succeeds" (fun _ => (sel call6).isSome) "6-arg call failed",
  check "abi: 7th integer argument goes on the stack" (fun _ =>
    (sel call7).isSome && usesStackArgs call7) "7th arg not on stack",
  check "abi: integer result read from rax" (fun _ =>
    anyI (fun | .mov _ _ (.reg (.phys .rax)) => true | _ => false) callRetI64)
    "result not read from rax",
  check "abi: variadic call sets %al to 0" (fun _ =>
    match sel callVar with | some mf => setsAl 0 mf | none => false) "%al not set to 0",
  check "abi: variadic call with double sets %al to 1" (fun _ =>
    match sel callVarF64 with | some mf => setsAl 1 mf | none => false) "%al not set to 1",
  check "abi: non-variadic call does not set %al" (fun _ =>
    !(anyI (fun | .mov _ (.reg (.phys .rax)) (.imm _) => true | _ => false) call6))
    "%al set on non-variadic call",
  check "abi: sret call passes hidden pointer in rdi" (fun _ =>
    (sel callSret).isSome && callWrites .rdi callSret) "no sret pointer in rdi",
  check "abi: sret callee receives first param in rsi" (fun _ =>
    (sel calleeSret).isSome && paramFrom 0 .rsi calleeSret) "param 0 not from rsi",
  check "abi: {i64,i64} passed in two GPRs" (fun _ =>
    (sel (callAgg aggII)).isSome && callWrites .rdi (callAgg aggII) && callWrites .rsi (callAgg aggII))
    "{i64,i64} not in rdi+rsi",
  check "abi: {double,double} passed in two XMMs" (fun _ =>
    (sel (callAgg aggDD)).isSome && callWritesX 0 (callAgg aggDD) && callWritesX 1 (callAgg aggDD))
    "{double,double} not in xmm0+xmm1",
  check "abi: {double} passed in xmm0" (fun _ =>
    (sel (callAgg aggD)).isSome && callWritesX 0 (callAgg aggD) && !(callWrites .rdi (callAgg aggD)))
    "{double} not in xmm0",
  check "abi: {i64,double} uses GPR then XMM" (fun _ =>
    (sel (callAgg aggID)).isSome && callWrites .rdi (callAgg aggID) && callWritesX 0 (callAgg aggID))
    "{i64,double} not in rdi+xmm0",
  check "abi: {double,i64} uses XMM then GPR" (fun _ =>
    (sel (callAgg aggDI)).isSome && callWritesX 0 (callAgg aggDI) && callWrites .rdi (callAgg aggDI))
    "{double,i64} not in xmm0+rdi",
  check "abi: 24-byte struct passed on the stack" (fun _ =>
    (sel (callAgg aggIII)).isSome && usesStackArgs (callAgg aggIII)) "24-byte struct not on stack",
  check "abi: {i8,i8} passed in a single GPR" (fun _ =>
    (sel (callAgg aggCC)).isSome && callWrites .rdi (callAgg aggCC) && !(callWrites .rsi (callAgg aggCC)))
    "{i8,i8} not in rdi alone",
  check "abi: long double argument passed in memory" (fun _ =>
    (sel callF80Arg).isSome && usesStackArgs callF80Arg) "long double not on stack",
  check "abi: float argument passed in xmm0" (fun _ =>
    (sel callF32Arg).isSome && callWritesX 0 callF32Arg) "float arg not in xmm0",
  check "abi: double result read from xmm0" (fun _ =>
    (sel callRetF64).isSome &&
    anyI (fun | .sse .movsd _ (.xmm (.phys 0)) => true | _ => false) callRetF64)
    "double result not from xmm0",
  check "abi: va_start compiles in variadic function" (fun _ => (sel vaStartFn).isSome)
    "va_start failed",
  check "abi: va_arg compiles in variadic function" (fun _ => (sel vaArgFn).isSome) "va_arg failed",
  check "abi: va_copy compiles in variadic function" (fun _ => (sel vaCopyFn).isSome) "va_copy failed"
]

/-! ### regalloc: register allocation -/

def allocOf (mf : Option CG.MFunc) : Option CG.MFunc :=
  match mf with | none => none | some f => (CG.allocate f).toOption

def alloc (f : IR.Func) : Option CG.MFunc := allocOf (sel f)

def allocI (f : IR.Func) : Array X86.Instr :=
  match alloc f with
  | none => #[]
  | some mf => mf.items.filterMap (fun it => match it with | .instr i => some i | .label _ => none)

def noVirtG (i : X86.Instr) : Bool :=
  i.gprsMentioned.all (fun g => match g with | .phys _ => true | _ => false)

def opndNoVirtX : Opnd → Bool
  | .xmm (.phys _) => true
  | .xmm (.virt _) => false
  | _ => true

def noVirtX (i : X86.Instr) : Bool :=
  match i with
  | .sse _ d s | .cvt _ _ d s => opndNoVirtX d && opndNoVirtX s
  | _ => true

/-- `n` values live simultaneously: every one is defined before any is used. -/
def liveN (n : Nat) : IR.Func := Id.run do
  let mut insts : Array IR.Inst := #[]
  for k in [1:n] do insts := insts.push (.load k .i64 (.slot 0 0))
  for k in [1:n / 2] do insts := insts.push (.bin (n + k) .add .i64 (.reg (2 * k - 1)) (.reg (2 * k)))
  return { fnS #[(8, 8)] insts (.ret none) with numVRegs := max 32 (n + n / 2) }

def liveAcrossCall : IR.Func :=
  fnS #[(8, 8)] #[.load 1 .i64 (.slot 0 0), .call .none (.global "f" 0) [] false 0,
         .bin 2 .add .i64 (.reg 1) (.reg 1)] (.ret none)

def slots2 : IR.Func :=
  fnS #[(8, 8), (4, 4)] #[.load 1 .i64 (.slot 0 0), .load 2 .i32 (.slot 1 0)] (.ret none)

def regallocCases : List Case := [
  check "regalloc: allocate succeeds" (fun _ => (alloc addI32).isSome) "allocate failed",
  check "regalloc: no virtual GPRs remain" (fun _ => (allocI addI32).all noVirtG)
    "virtual GPRs remain",
  check "regalloc: no virtual XMMs remain" (fun _ => (allocI fadd64).all noVirtX)
    "virtual XMMs remain",
  check "regalloc: IR frame slots preserved" (fun _ =>
    match alloc slots2 with
    | some mf => mf.slots.size ≥ 2 && mf.slots[0]! == (8, 8) && mf.slots[1]! == (4, 4)
    | none => false) "IR slots changed",
  check "regalloc: spills for 20 live values" (fun _ =>
    match alloc (liveN 20) with
    | some mf => mf.slots.size > 1
    | none => false) "no spill slots",
  check "regalloc: spill slots hold 8 bytes" (fun _ =>
    match alloc (liveN 20) with
    | some mf => (mf.slots.toList.drop 1).all (fun (s, _) => s ≥ 8)
    | none => false) "spill slot too small",
  check "regalloc: callee-saved set is valid" (fun _ =>
    match alloc liveAcrossCall with
    | some mf => mf.calleeSaved.all (fun r => CG.calleeSavedRegs.contains r)
    | none => false) "invalid callee-saved register",
  check "regalloc: no virtual registers around calls" (fun _ =>
    (allocI callDirect).all noVirtG && (allocI callDirect).all noVirtX)
    "virtual registers at call",
  check "regalloc: division keeps rax and rdx" (fun _ =>
    (allocI sdivI64).any (isUnary .idiv .w64) && (allocI sdivI64).all noVirtG) "idiv lost",
  check "regalloc: two-address ALU handled" (fun _ =>
    (alloc logicI32).isSome && (allocI logicI32).all noVirtG) "logic allocation failed",
  check "regalloc: 50 live values allocate" (fun _ =>
    (alloc (liveN 50)).isSome && (allocI (liveN 50)).all noVirtG) "50-value allocation failed",
  check "regalloc: values live across calls are stored" (fun _ =>
    match alloc liveAcrossCall with
    | some mf => mf.slots.size > 1 || !mf.calleeSaved.isEmpty
    | none => false) "live-across-call value has no home"
]

/-! ### frame: stack frame finalisation -/

def fin (f : IR.Func) : Option AsmProgram :=
  match alloc f with | none => none | some mf => (CG.finalize mf).toOption

def finI (f : IR.Func) : Array X86.Instr :=
  match fin f with
  | none => #[]
  | some p => p.filterMap (fun it => match it with | .instr i => some i | _ => none)

def anyF (p : X86.Instr → Bool) (f : IR.Func) : Bool := (finI f).any p
def allF (p : X86.Instr → Bool) (f : IR.Func) : Bool := (finI f).all p

/-- Every memory operand is real (no `.slot` / `.incomingArgs` pseudo bases): rewriting
    non-physical mems must change nothing. -/
def memsFinal (i : X86.Instr) : Bool :=
  i.mapMem (fun m => if m.isPhysical then m else { m with disp := m.disp + 1234567 }) == i

def instrFinal (i : X86.Instr) : Bool := memsFinal i && noVirtG i && noVirtX i

def rspSubs (f : IR.Func) : List Int :=
  (finI f).toList.filterMap (fun | .alu .sub .w64 (.reg (.phys .rsp)) (.imm n) => some n | _ => none)

/-- A load from a 16-byte-aligned frame slot resolves to a negative 16-aligned %rbp offset. -/
def isAlignedRbpSlot : X86.Instr → Bool
  | .mov _ _ (.mem m) =>
    (match m.base with | .reg (.phys .rbp) => true | _ => false) && m.disp < 0 && m.disp % 16 == 0
  | _ => false

def align16Slot : IR.Func := fnS #[(16, 16)] #[.load 1 .i64 (.slot 0 0)] (.ret none)
def slots2Load : IR.Func :=
  fnS #[(8, 8), (8, 8)] #[.load 1 .i64 (.slot 0 0), .load 2 .i64 (.slot 1 0)] (.ret none)
def staticFn : IR.Func := { fnOf #[.copy 1 .i64 (.imm 1)] (.ret none) with isStatic := true }

def frameCases : List Case := [
  check "frame: prologue pushes rbp" (fun _ =>
    anyF (fun | .push (.reg (.phys .rbp)) => true | _ => false) addI32) "no push %rbp",
  check "frame: rbp set from rsp" (fun _ =>
    anyF (fun | .mov .w64 (.reg (.phys .rbp)) (.reg (.phys .rsp)) => true | _ => false) addI32)
    "no mov %rsp, %rbp",
  check "frame: no slot pseudo-bases after finalize" (fun _ =>
    allF instrFinal loadI32 && allF instrFinal slots2Load) "pseudo base remains",
  check "frame: no virtual registers after finalize" (fun _ =>
    allF noVirtG sdivI64 && allF noVirtX sdivI64) "virtual register remains",
  -- The prologue (pushes, `mov %rsp,%rbp`, `sub $n,%rsp`, in any order) must leave %rsp 16-byte aligned:
  -- 8 (return address) + 8·#pushes + Σ n ≡ 0 (mod 16). Callee-saved registers may be pushed before or after the sub.
  check "frame: stack adjustment keeps 16-byte alignment" (fun _ =>
    let pro := (finI (liveN 20)).toList.takeWhile (fun
      | .push _ => true
      | .mov .w64 (.reg (.phys .rbp)) (.reg (.phys .rsp)) => true
      | .alu .sub .w64 (.reg (.phys .rsp)) (.imm _) => true
      | _ => false)
    let disp : Int := pro.foldl (fun acc i => match i with
      | .push _ => acc + 8
      | .alu .sub .w64 (.reg (.phys .rsp)) (.imm n) => acc + n
      | _ => acc) 0
    pro.any (fun | .alu .sub .w64 (.reg (.phys .rsp)) (.imm _) => true | _ => false) && (disp + 8) % 16 == 0)
    "frame size not 16-aligned",
  check "frame: ret expanded into epilogue" (fun _ =>
    anyF (fun | .ret => true | _ => false) addI32 &&
    anyF (fun | .leave => true | .pop (.reg (.phys .rbp)) => true | _ => false) addI32)
    "no epilogue",
  check "frame: symbol directives emitted" (fun _ =>
    match fin addI32 with
    | some p => p.contains (.section .text) && p.contains (.globl "t") &&
                p.contains (.symType "t" .func) && p.contains (.label "t")
    | none => false) "missing directives",
  check "frame: static function emits no globl" (fun _ =>
    match fin staticFn with
    | some p => !(p.contains (.globl "t")) && p.contains (.label "t")
    | none => false) "static function got globl",
  check "frame: 16-byte slot is 16-aligned in the frame" (fun _ =>
    anyF isAlignedRbpSlot align16Slot) "slot not 16-aligned",
  check "frame: frame covers every slot" (fun _ =>
    match rspSubs slots2Load with
    | [] => false
    | ns => ns.any (fun n => n ≥ 16)) "frame too small"
]

def group : Group := { name := "cg", cases := cases }
where
  cases : List Case := iselCases ++ floatCases ++ abiCases ++ regallocCases ++ frameCases

end Tests.Unit.CG
