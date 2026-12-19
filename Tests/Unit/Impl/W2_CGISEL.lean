/-
  Tests.Unit.Impl.W2_CGISEL — implementer-owned unit tests of task W2-CGISEL (group "impl-w2-cgisel").
  Focused structural checks of the integer/pointer instruction selection added on top of the seed
  skeleton: 8/16-bit arithmetic, widened 8/16-bit division, neg/not, truncation to narrow types,
  narrow copies, memcpy/memzero, alloca and trap.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_CGISEL
open C23 C23.IR C23.X86 C23.CG C23.Test

def mod0 : IR.Module := { globals := #[], funcs := #[], externs := [] }

/-- Single-block, no-parameter function `t` returning void. -/
def fnOf (insts : Array IR.Inst) (term : IR.Term) : IR.Func :=
  { name := "t", params := [], ret := .void,
    blocks := #[{ label := 0, insts := insts, term := term }],
    slots := #[], numVRegs := 32 }

/-- Machine instructions of the selection of `f` (empty when selection failed). -/
def selI (f : IR.Func) : Array X86.Instr :=
  match (CG.selectFunc mod0 f).toOption with
  | none => #[]
  | some mf => mf.items.filterMap (fun it => match it with | .instr i => some i | .label _ => none)

def anyI (p : X86.Instr → Bool) (f : IR.Func) : Bool := (selI f).any p

def isAlu (op : AluOp) (w : Width) : X86.Instr → Bool
  | .alu o ww _ _ => o == op && ww == w
  | _ => false

def isUnary (op : UnaryOp) (w : Width) : X86.Instr → Bool
  | .alu _ _ _ _ => false
  | .unary o ww _ => o == op && ww == w
  | _ => false

def isMovzx (dw sw : Width) : X86.Instr → Bool
  | .movzx a b _ _ => a == dw && b == sw
  | _ => false

/-- A `movzx dw sw` reading physical register `r`. -/
def movzxFrom (dw sw : Width) (r : Reg) : X86.Instr → Bool
  | .movzx a b _ (.reg (.phys p)) => a == dw && b == sw && p == r
  | _ => false

def isRepMovsb : X86.Instr → Bool | .repMovsb => true | _ => false
def isRepStosb : X86.Instr → Bool | .repStosb => true | _ => false

/-- The instruction writes physical register `r`. -/
def writesReg (r : Reg) (i : X86.Instr) : Bool :=
  i.gprDefUse.1.any (fun g => match g with | .phys p => p == r | _ => false)

def i8sdiv : IR.Func := fnOf #[.bin 1 .sdiv .i8 (.imm 100) (.imm 3)] (.ret none)
def i8srem : IR.Func := fnOf #[.bin 1 .srem .i8 (.imm 100) (.imm 3)] (.ret none)
def i16udiv : IR.Func := fnOf #[.bin 1 .udiv .i16 (.imm 1000) (.imm 3)] (.ret none)
def i16urem : IR.Func := fnOf #[.bin 1 .urem .i16 (.imm 1000) (.imm 3)] (.ret none)
def i64sdiv : IR.Func := fnOf #[.bin 1 .sdiv .i64 (.imm 100) (.imm 3)] (.ret none)
def negI64 : IR.Func := fnOf #[.un 1 .neg .i64 (.imm 5)] (.ret none)
def notI32 : IR.Func := fnOf #[.un 1 .not .i32 (.imm 5)] (.ret none)
def truncI8 : IR.Func := fnOf #[.conv 1 .trunc .i64 .i8 (.imm 300)] (.ret none)
def copyI8 : IR.Func := fnOf #[.copy 1 .i8 (.imm 7)] (.ret none)
def memcpyFn : IR.Func := fnOf #[.memcpy (.slot 0 0) (.slot 1 0) 24] (.ret none)
def memzeroFn : IR.Func := fnOf #[.memzero (.slot 0 0) 24] (.ret none)
def allocaFn : IR.Func := fnOf #[.alloca 1 (.imm 40) 16] (.ret none)
def trapFn : IR.Func := fnOf #[.trap] (.unreachable)
def i8cmp : IR.Func := fnOf #[.cmp 1 .slt .i8 (.imm 1) (.imm 2)] (.ret none)
def i8load : IR.Func := fnOf #[.load 1 .i8 (.slot 0 0)] (.ret none)

def cases : List Case := [
  check "cgisel: i8 add runs at w8" (fun _ => anyI (isAlu .add .w8)
    (fnOf #[.bin 1 .add .i8 (.imm 1) (.imm 2)] (.ret none))) "no addb",
  check "cgisel: i16 sub runs at w16" (fun _ => anyI (isAlu .sub .w16)
    (fnOf #[.bin 1 .sub .i16 (.imm 2) (.imm 1)] (.ret none))) "no subw",
  check "cgisel: i8 sdiv widens both operands with movsx" (fun _ =>
    anyI (fun | .movsx _ sw _ _ => sw == .w8 | _ => false) i8sdiv) "no movsbl of a byte",
  check "cgisel: i8 sdiv divides at w32" (fun _ => anyI (isUnary .idiv .w32) i8sdiv) "no idivl",
  check "cgisel: i8 sdiv truncates the quotient back with movzx" (fun _ =>
    anyI (movzxFrom .w32 .w8 .rax) i8sdiv) "quotient not truncated from al",
  check "cgisel: i8 srem takes the remainder from rdx" (fun _ =>
    anyI (movzxFrom .w32 .w8 .rdx) i8srem) "remainder not truncated from dl",
  check "cgisel: i16 udiv widens with movzx" (fun _ =>
    anyI (fun | .movzx _ sw _ _ => sw == .w16 | _ => false) i16udiv) "no movzwq",
  check "cgisel: i16 udiv divides at w32" (fun _ => anyI (isUnary .div .w32) i16udiv) "no divl",
  check "cgisel: i16 urem takes the remainder from rdx" (fun _ =>
    anyI (movzxFrom .w32 .w16 .rdx) i16urem) "remainder not truncated from dx",
  check "cgisel: i64 sdiv still divides at w64" (fun _ => anyI (isUnary .idiv .w64) i64sdiv) "no idivq",
  check "cgisel: neg selects unary neg" (fun _ => anyI (isUnary .neg .w64) negI64) "no negq",
  check "cgisel: not selects unary not" (fun _ => anyI (isUnary .not .w32) notI32) "no notl",
  check "cgisel: trunc to i8 keeps only the low byte" (fun _ =>
    anyI (isMovzx .w32 .w8) truncI8) "no movzbl",
  check "cgisel: narrow copy zero-extends" (fun _ => anyI (isMovzx .w32 .w8) copyI8) "no movzbl",
  check "cgisel: memcpy selects rep movsb" (fun _ => anyI isRepMovsb memcpyFn) "no rep movsb",
  check "cgisel: memcpy sets rdi, rsi and rcx" (fun _ =>
    (selI memcpyFn).any (writesReg .rdi) &&
    (selI memcpyFn).any (writesReg .rsi) &&
    (selI memcpyFn).any (writesReg .rcx)) "missing rep movsb setup",
  check "cgisel: memzero selects rep stosb" (fun _ => anyI isRepStosb memzeroFn) "no rep stosb",
  check "cgisel: alloca grows the stack" (fun _ => anyI (isAlu .sub .w64) allocaFn) "no subq",
  check "cgisel: alloca result is the new stack pointer" (fun _ =>
    anyI (fun | .mov _ (.reg _) (.reg (.phys .rsp)) => true | _ => false) allocaFn) "no mov %rsp",
  check "cgisel: trap selects ud2" (fun _ => anyI (fun | .ud2 => true | _ => false) trapFn) "no ud2",
  check "cgisel: i8 compare runs at w8" (fun _ => anyI (isAlu .cmp .w8) i8cmp) "no cmpb",
  check "cgisel: i8 load zero-extends" (fun _ => anyI (isMovzx .w32 .w8) i8load) "no movzbl",
  -- 8-bit multiply widens to 32 bits (the printer has no `imulb`)
  check "cgisel: i8 mul never selects an 8-bit imul" (fun _ =>
    let f := fnOf #[.bin 1 .mul .i8 (.imm 3) (.imm 7)] (.ret none)
    !(anyI (fun | .imul2 w _ _ => w == .w8 | .imul3 w _ _ _ => w == .w8 | _ => false) f)) "imulb",
  check "cgisel: i8 mul multiplies at w32" (fun _ =>
    let f := fnOf #[.bin 1 .mul .i8 (.imm 3) (.imm 7)] (.ret none)
    anyI (fun | .imul2 w _ _ => w == .w32 | .imul3 w _ _ _ => w == .w32 | _ => false) f) "no 32-bit imul",
  check "cgisel: i8 mul truncates the product back with movzx" (fun _ =>
    let f := fnOf #[.bin 1 .mul .i8 (.imm 3) (.imm 7)] (.ret none)
    -- the product vreg (the imul destination) is truncated back to 8 bits
    (selI f).any (fun i => match i with
      | .imul2 _ d _ | .imul3 _ d _ _ =>
        (selI f).any (fun | .movzx a b _ (.reg s) => a == .w32 && b == .w8 && s == d | _ => false)
      | _ => false)) "product not truncated",
  -- alloca with >16-byte alignment re-aligns %rsp itself
  check "alloca with 32-byte alignment re-aligns %rsp" (fun _ =>
    let f := fnOf #[.alloca 1 (.imm 40) 32] (.ret none)
    anyI (fun | .alu .and .w64 (.reg (.phys .rsp)) _ => true | _ => false) f) "no andq"
]

def group : Group := { name := "impl-w2-cgisel", cases := cases }

end Tests.Unit.Impl.W2_CGISEL
