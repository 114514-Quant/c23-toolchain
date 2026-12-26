/-
  Tests.Unit.P2.INLINEASM — unit tests of task PH2-ASM-CG (group "p2-inlineasm", phase 2 / ELEC-500):
  constraint handling, operand substitution and code generation of `IR.Inst.asm`
  (C23.CG.InlineAsm).  The vectors hand-build an `IR.Func` containing one `asm` block, run
  `CG.selectFunc` and check the emitted machine instructions: input/output moves, the
  `asmUses`/`asmDefs` markers and their order, the substituted template body, fixed-letter and
  matching-digit constraints, clobbers, and the rejected-constraint diagnostics.  A final
  pipeline check runs `codegenFunc` and verifies the result assembles.
  Case names must start with the prefix "p2-inlineasm:" (required by verify_task).
-/
import C23
import C23.Test.Unit
import C23.CG.InlineAsm

namespace Tests.Unit.P2.INLINEASM
open C23 C23.IR C23.X86 C23.Test

/-! ### Hand-built IR helpers -/

def mod0 : IR.Module := { globals := #[], funcs := #[], externs := [] }

def fnOf (insts : Array IR.Inst) : IR.Func :=
  { name := "t", params := [], ret := .void,
    blocks := #[{ label := 0, insts := insts, term := .ret none }],
    slots := #[], numVRegs := 32 }

/-- The vreg `n` as an IR value. -/
def vreg (n : Nat) : IR.Val := .reg n

/-- The immediate `v` as an IR value. -/
def ival (v : Int) : IR.Val := .imm v

/-- The symbol `s`+`a` as an IR value. -/
def gval (s : String) (a : Int) : IR.Val := .global s a

/-- Register output with constraint `c` receiving vreg `d`. -/
def ro (c : String) (ty : IR.Ty) (d : IR.VReg) : IR.AsmOperand :=
  { constraint := c, ty := ty, dst := some d }

/-- Read-modify-write register output with an initial value. -/
def rmw (c : String) (ty : IR.Ty) (d : IR.VReg) (v : IR.Val) : IR.AsmOperand :=
  { constraint := c, ty := ty, dst := some d, val := some v }

/-- Input with a value. -/
def rin (c : String) (ty : IR.Ty) (v : IR.Val) : IR.AsmOperand :=
  { constraint := c, ty := ty, val := some v }

/-- Memory operand with an address. -/
def rmem (c : String) (ty : IR.Ty) (a : IR.Val) : IR.AsmOperand :=
  { constraint := c, ty := ty, addr := some a }

def blk (tpl : String) (outs ins : List IR.AsmOperand) (clob : List String := []) : IR.AsmBlock :=
  { template := tpl, outputs := outs, inputs := ins, clobbers := clob }

def basicBlk (tpl : String) : IR.AsmBlock := { template := tpl, basic := true }

/-! ### helpers over the selection result -/

/-- Selection result (`none` = selection failed). -/
def selA (a : IR.AsmBlock) : Option CG.MFunc :=
  (CG.selectFunc mod0 (fnOf #[.asm a])).toOption

/-- Machine instructions of the selection (empty when selection failed). -/
def selI (a : IR.AsmBlock) : Array X86.Instr :=
  match selA a with
  | none => #[]
  | some mf => mf.items.filterMap (fun it => match it with | .instr i => some i | .label _ => none)

def okA (a : IR.AsmBlock) : Bool := (selA a).isSome
def badA (a : IR.AsmBlock) : Bool := (selA a).isNone

/-- Index of the first selected instruction satisfying `p`. -/
def idxOf (p : X86.Instr → Bool) (a : IR.AsmBlock) : Option Nat :=
  (selI a).findIdx? p

def isNop : X86.Instr → Bool
  | .nop => true
  | _ => false

def isMovToPhys (r : Reg) : X86.Instr → Bool
  | .mov _ (.reg (.phys p)) _ => p == r
  | _ => false

def isMovToVirt (v : IR.VReg) : X86.Instr → Bool
  | .mov _ (.reg (.virt n)) _ => n == v
  | _ => false

def isPushR (r : Reg) : X86.Instr → Bool
  | .push (.reg (.phys p)) => p == r
  | _ => false

def isPopR (r : Reg) : X86.Instr → Bool
  | .pop (.reg (.phys p)) => p == r
  | _ => false

def isUnaryOn (op : UnaryOp) (w : Width) (r : Reg) : X86.Instr → Bool
  | .unary o ww (.reg (.phys p)) => o == op && ww == w && p == r
  | _ => false

def isAddRR (d r : Reg) : X86.Instr → Bool
  | .alu .add .w32 (.reg (.phys p)) (.reg (.phys q)) => p == d && q == r
  | _ => false

def isAddRI (d : Reg) (v : Int) : X86.Instr → Bool
  | .alu .add .w32 (.reg (.phys p)) (.imm v') => p == d && v' == v
  | _ => false

def isIncMemRip (s : String) : X86.Instr → Bool
  | .unary .inc _ (.mem m) => m.base == .rip && m.sym == some s
  | _ => false

def isLeaTo (r : Reg) : X86.Instr → Bool
  | .lea _ (.phys p) _ => p == r
  | _ => false

def isMovFromMemBase (r : Reg) : X86.Instr → Bool
  | .alu .add _ (.reg (.phys p)) (.mem m) => m.base == .reg (.phys r)
  | _ => false

def isUsesAny : X86.Instr → Bool
  | .asmUses _ _ => true
  | _ => false

def isDefsAny : X86.Instr → Bool
  | .asmDefs _ _ => true
  | _ => false

/-- The `asmUses` marker lists `r` as read. -/
def usesM (r : Reg) (a : IR.AsmBlock) : Bool :=
  (selI a).any (fun i => match i with | .asmUses gs _ => gs.contains r | _ => false)

/-- The `asmDefs` marker lists `r` as written. -/
def defsM (r : Reg) (a : IR.AsmBlock) : Bool :=
  (selI a).any (fun i => match i with | .asmDefs gs _ => gs.contains r | _ => false)

/-- The `asmUses` marker lists xmm `k` as read. -/
def usesXm (k : Nat) (a : IR.AsmBlock) : Bool :=
  (selI a).any (fun i => match i with | .asmUses _ xs => xs.contains k | _ => false)

/-- The `asmDefs` marker lists xmm `k` as written. -/
def defsXm (k : Nat) (a : IR.AsmBlock) : Bool :=
  (selI a).any (fun i => match i with | .asmDefs _ xs => xs.contains k | _ => false)

/-! ### Asm blocks under test -/

/-- `=r` i32 output to vreg 8, `r` i32 input from vreg 0. -/
def extRR : IR.AsmBlock := blk "addl %1, %0" [ro "=r" .i32 8] [rin "r" .i32 (vreg 0)]

/-- Read-modify-write output `+r`, input `r`. -/
def extRW : IR.AsmBlock :=
  blk "addl %1, %0" [rmw "+r" .i32 8 (vreg 0)] [rin "r" .i32 (ival 1)]

/-- Matching-digit input `0`. -/
def extMatch : IR.AsmBlock :=
  blk "addl %1, %0" [ro "=r" .i32 8] [rin "0" .i32 (vreg 0)]

/-- `=x` f32 output to vreg 8, `x` f32 input from vreg 0. -/
def extXmm : IR.AsmBlock :=
  blk "addss %1, %0" [ro "=x" .f32 8] [rin "x" .f32 (vreg 0)]

/-- Memory input `m` whose address lives in vreg 0. -/
def extMem : IR.AsmBlock :=
  blk "addl %1, %0" [ro "=r" .i32 8] [rmem "m" .i32 (vreg 0)]

/-! ### Running the template substituter directly -/

/-- Run `CG.substTemplate` on a template (`none` = substitution failed). -/
def runSubst (tpl : String) (ops : Array CG.AOp) : Option String :=
  match (CG.substTemplate tpl ops).run
      { fn := fnOf #[], module := mod0, nextG := 0, nextX := 0, slots := #[] } with
  | .ok (s, _) => some s
  | .error _ => none

def opFixed (r : Reg) (ty : IR.Ty) : CG.AOp := { kind := .fixed r, ty := ty, reg := some r }
def opImm (v : Int) : CG.AOp := { kind := .imm, ty := .i32, val := some (IR.Val.imm v) }
def opGlob (s : String) (a : Int) : CG.AOp := { kind := .imm, ty := .i32, val := some (IR.Val.global s a) }
def opNamed (n : String) (r : Reg) : CG.AOp := { kind := .gpr, ty := .i32, name := some n, reg := some r }

/-- An unassigned `r`-class operand of type `ty`. -/
def opGpr (ty : IR.Ty) : CG.AOp := { kind := .gpr, ty := ty }

/-- `n` unassigned `r`-class i32 operands. -/
def gprs (n : Nat) : Array CG.AOp := (List.range n).toArray.map (fun _ => opGpr .i32)

/-- Run `CG.assignAsmRegs` on `ops` (`none` = assignment failed). -/
def runAssign (nOut : Nat) (ops : Array CG.AOp) : Option (Array CG.AOp) :=
  match (CG.assignAsmRegs nOut ops [] []).run
      { fn := fnOf #[], module := mod0, nextG := 0, nextX := 0, slots := #[] } with
  | .ok (r, _) => some r
  | .error _ => none

/-- The register assigned to operand `i` of a successful `runAssign`. -/
def regOf (i : Nat) (r : Option (Array CG.AOp)) : Option Reg :=
  match r with | some a => a[i]?.map (fun o => o.reg) |>.join | none => none

/-! ### Pipeline helpers -/

/-- `codegenFunc` of the single-`asm` function (`none` = failed). -/
def asmProg (a : IR.AsmBlock) : Option AsmProgram :=
  match CG.codegenFunc mod0 (fnOf #[.asm a]) with
  | .ok p => some p
  | .error _ => none

/-- The codegen output of `a` assembles. -/
def asmAssembles (a : IR.AsmBlock) : Bool :=
  match asmProg a with
  | some p => (C23.Asm.assemble "t" p).isOk
  | none => false

/-- Register allocation of the selected `asm` function succeeds. -/
def allocOk (a : IR.AsmBlock) : Bool :=
  match selA a with
  | none => false
  | some mf => (CG.allocate mf).toOption.isSome

def isMovRR (d r : Reg) (w : Width) : X86.Instr → Bool
  | .mov ww (.reg (.phys p)) (.reg (.phys q)) => ww == w && p == d && q == r
  | _ => false

def isIncMemRipDisp (s : String) (d : Int) : X86.Instr → Bool
  | .unary .inc _ (.mem m) => m.base == .rip && m.sym == some s && m.disp == d
  | _ => false

def isSseMovToVreg (v k : Nat) : X86.Instr → Bool
  | .sse _ (.xmm (.virt n)) (.xmm (.phys p)) => n == v && p == k
  | _ => false

/-- All selection items (instructions and labels) of `a`. -/
def selItems (a : IR.AsmBlock) : List CG.MItem :=
  match selA a with
  | none => []
  | some mf => mf.items.toList

/-- `p` selects before `q` does. -/
def before (p q : X86.Instr → Bool) (a : IR.AsmBlock) : Bool :=
  match idxOf p a, idxOf q a with
  | some i, some j => i < j
  | _, _ => false

/-- The template shape the front end appends to an `asm goto` with one output, one input and
    one label: the user body, then the dispatch arms writing the hidden selector output
    (operand 1) and jumping to the internal exit label. -/
def gotoTpl : String :=
  "movl %2, %0\n\tmovl $0, %1\n\tjmp .Lasmg%=_x\n" ++
  ".Lasmg%=_0:\n\tmovl $1, %1\n\tjmp .Lasmg%=_x\n.Lasmg%=_x:"

def gotoBlk : IR.AsmBlock :=
  blk gotoTpl [ro "=r" .i32 8, ro "=r" .i32 9] [rin "r" .i32 (vreg 0)]

def isMovImmTo (r : Reg) (v : Int) : X86.Instr → Bool
  | .mov _ (.reg (.phys p)) (.imm v') => p == r && v' == v
  | _ => false

def cases : List Case :=
  [ -- basic asm
    check "p2-inlineasm: basic: nop is emitted verbatim"
      (fun _ => (selI (basicBlk "nop")).any (fun i => isNop i)),
    check "p2-inlineasm: basic: label and two statements"
      (fun _ => ((selI (basicBlk "1: nop; nop")).filter (fun i => isNop i)).size == 2
        && (selItems (basicBlk "1: nop")).any (fun it =>
          match it with | .label _ => true | _ => false)),
    check "p2-inlineasm: basic: template is not substituted"
      (fun _ => okA (basicBlk "movl %eax, %ebx")
        && (selI (basicBlk "movl %eax, %ebx")).any (fun i => isMovRR .rbx .rax .w32 i)),
    check "p2-inlineasm: ext: =r/r selection succeeds" (fun _ => okA extRR),
    -- ext: markers and moves
    check "p2-inlineasm: ext: uses marker lists input register" (fun _ => usesM .rcx extRR),
    check "p2-inlineasm: ext: defs marker lists output register" (fun _ => defsM .rax extRR),
    check "p2-inlineasm: ext: input value moved into register" (fun _ => (selI extRR).any (isMovToPhys .rcx)),
    check "p2-inlineasm: ext: output moved into vreg" (fun _ => (selI extRR).any (isMovToVirt 8)),
    check "p2-inlineasm: ext: uses marker before defs marker" (fun _ => before isUsesAny isDefsAny extRR),
    check "p2-inlineasm: ext: input move before uses marker" (fun _ => before (isMovToPhys .rcx) isUsesAny extRR),
    check "p2-inlineasm: ext: defs marker before output move" (fun _ => before isDefsAny (isMovToVirt 8) extRR),
    -- rw: =+r
    check "p2-inlineasm: rw: +r both uses and defs" (fun _ => usesM .rax extRW && defsM .rax extRW),
    check "p2-inlineasm: rw: input value moved in" (fun _ => (selI extRW).any (isMovToPhys .rax)),
    check "p2-inlineasm: rw: result written back to vreg" (fun _ => (selI extRW).any (isMovToVirt 8)),
    -- match: %0 constraint
    check "p2-inlineasm: match: digit 0 shares output register" (fun _ => usesM .rax extMatch && defsM .rax extMatch
        && (selI extMatch).any (isMovToPhys .rax)),
    -- fixed registers
    check "p2-inlineasm: fixed: a goes to rax" (fun _ => (selI (blk "incl %0" [ro "=a" .i32 8] [])).any (isUnaryOn .inc .w32 .rax)),
    check "p2-inlineasm: fixed: b goes to rbx" (fun _ => (selI (blk "incl %0" [ro "=b" .i32 8] [])).any (isPushR .rbx)
        && (selI (blk "incl %0" [ro "=b" .i32 8] [])).any (isPopR .rbx)
        && defsM .rbx (blk "incl %0" [ro "=b" .i32 8] [])),
    check "p2-inlineasm: fixed: c goes to rcx" (fun _ => (selI (blk "incl %0" [ro "=c" .i32 8] [])).any (isUnaryOn .inc .w32 .rcx)),
    check "p2-inlineasm: fixed: d goes to rdx" (fun _ => (selI (blk "incl %0" [ro "=d" .i32 8] [])).any (isUnaryOn .inc .w32 .rdx)),
    check "p2-inlineasm: fixed: S goes to rsi" (fun _ => defsM .rsi (blk "movl %0, %1" [ro "=S" .i32 8] [rin "r" .i32 (vreg 0)])),
    check "p2-inlineasm: fixed: D goes to rdi" (fun _ => defsM .rdi (blk "incl %0" [ro "=D" .i32 8] [])),
    check "p2-inlineasm: q behaves like r" (fun _ => okA (blk "addl %1, %0" [ro "=q" .i32 8] [rin "q" .i32 (vreg 0)])),
    -- widths
    check "p2-inlineasm: width: %b0 is byte" (fun _ => (selI (blk "incb %b0" [ro "=r" .i64 8] [])).any (isUnaryOn .inc .w8 .rax)),
    check "p2-inlineasm: width: %w0 is word" (fun _ => (selI (blk "incw %w0" [ro "=r" .i64 8] [])).any (isUnaryOn .inc .w16 .rax)),
    check "p2-inlineasm: width: %k0 is dword" (fun _ => (selI (blk "incl %k0" [ro "=r" .i64 8] [])).any (isUnaryOn .inc .w32 .rax)),
    check "p2-inlineasm: width: %q0 is qword" (fun _ => (selI (blk "incq %q0" [ro "=r" .i64 8] [])).any (isUnaryOn .inc .w64 .rax)),
    -- immediates
    check "p2-inlineasm: imm: i is used as immediate" (fun _ => (selI (blk "addl %1, %0" [ro "=r" .i32 8]
        [rin "i" .i32 (ival 5)])).any (isAddRI .rax 5)),
    check "p2-inlineasm: imm: n is used as immediate" (fun _ => (selI (blk "addl %1, %0" [ro "=r" .i32 8]
        [rin "n" .i32 (ival 5)])).any (isAddRI .rax 5)),
    check "p2-inlineasm: imm: g with immediate" (fun _ => (selI (blk "addl %1, %0" [ro "=r" .i32 8]
        [rin "g" .i32 (ival 5)])).any (isAddRI .rax 5)),
    check "p2-inlineasm: imm: g with register" (fun _ => usesM .rcx (blk "addl %1, %0" [ro "=r" .i32 8]
        [rin "g" .i32 (vreg 0)])),
    check "p2-inlineasm: imm: i consumes no register" (fun _ => (selI (blk "addl %1, %0" [ro "=r" .i32 8]
        [rin "i" .i32 (ival 5)])).all (fun i => match i with | .asmUses gs _ => gs.isEmpty | _ => true)),
    -- memory operands
    check "p2-inlineasm: mem: address materialized with lea" (fun _ => (selI extMem).any (isLeaTo .rcx)),
    check "p2-inlineasm: mem: address register is used" (fun _ => usesM .rcx extMem),
    check "p2-inlineasm: mem: body reads through address register" (fun _ => (selI extMem).any (isMovFromMemBase .rcx)),
    check "p2-inlineasm: mem: global renders sym(%rip)" (fun _ => (selI (blk "incl %0" []
        [rmem "m" .i32 (gval "g" 0)])).any (isIncMemRip "g")),
    check "p2-inlineasm: mem: global with addend renders disp" (fun _ => (selI (blk "incl %0" []
        [rmem "m" .i32 (gval "g" 4)])).any (isIncMemRipDisp "g" 4)),
    check "p2-inlineasm: mem: =m output written in place" (fun _ => (selI (blk "incl %0" [rmem "=m" .i32 (gval "g" 0)] [])).any (isIncMemRip "g")),
    -- xmm
    check "p2-inlineasm: xmm: x operands use sse registers" (fun _ => usesXm 1 (extXmm) && defsXm 0 (extXmm)),
    check "p2-inlineasm: xmm: output written back to vreg" (fun _ => (selI extXmm).any (isSseMovToVreg 8 0)),
    -- clobbers
    check "p2-inlineasm: clobber: rax listed as def" (fun _ => defsM .rax (blk "nop" [] [] ["rax"])),
    check "p2-inlineasm: clobber: xmm3 listed as def" (fun _ => defsXm 3 (blk "nop" [] [] ["xmm3"])),
    check "p2-inlineasm: clobber: memory accepted" (fun _ => okA (blk "nop" [] [] ["memory"])),
    check "p2-inlineasm: clobber: cc accepted" (fun _ => okA (blk "nop" [] [] ["cc"])),
    check "p2-inlineasm: clobber: conflict with operand rejected" (fun _ => badA (blk "incl %0" [ro "=a" .i32 8] [] ["rax"])),
    check "p2-inlineasm: clobber: unknown clobber rejected" (fun _ => badA (blk "nop" [] [] ["blarg"])),
    -- diagnostics
    check "p2-inlineasm: diag: input with = rejected" (fun _ => badA (blk "addl %1, %0" [ro "=r" .i32 8] [rin "=r" .i32 (vreg 0)])),
    check "p2-inlineasm: diag: output without = rejected" (fun _ => badA (blk "addl %1, %0" [ro "r" .i32 8] [rin "r" .i32 (vreg 0)])),
    check "p2-inlineasm: diag: unknown letter rejected" (fun _ => badA (blk "addl %1, %0" [ro "=z" .i32 8] [rin "r" .i32 (vreg 0)])),
    check "p2-inlineasm: diag: multiple alternatives rejected" (fun _ => badA (blk "addl %1, %0" [ro "=rm" .i32 8] [rin "r" .i32 (vreg 0)])),
    check "p2-inlineasm: diag: float with r rejected" (fun _ => badA (blk "addl %1, %0" [ro "=r" .f32 8] [rin "r" .f32 (vreg 0)])),
    check "p2-inlineasm: diag: x with int rejected" (fun _ => badA (blk "addl %1, %0" [ro "=x" .i32 8] [rin "r" .i32 (vreg 0)])),
    check "p2-inlineasm: diag: =i output rejected" (fun _ => badA (blk "addl %0" [ro "=i" .i32 8] [])),
    check "p2-inlineasm: diag: digit output rejected" (fun _ => badA (blk "addl %0" [ro "0" .i32 8] [])),
    check "p2-inlineasm: diag: digit beyond outputs rejected" (fun _ => badA (blk "addl %1, %0" [ro "=r" .i32 8] [rin "1" .i32 (vreg 0)])),
    check "p2-inlineasm: diag: template beyond operands rejected" (fun _ => badA (blk "addl %5, %0" [ro "=r" .i32 8] [rin "r" .i32 (vreg 0)])),
    check "p2-inlineasm: diag: unknown name rejected" (fun _ => badA (blk "addl %[nope], %0" [ro "=r" .i32 8] [rin "r" .i32 (vreg 0)])),
    -- template substitution (run directly)
    eqStr "subst: %% escapes a percent"
      (fun _ => (runSubst "x %% y" #[]).getD "") "x % y",
    eqStr "subst: %0 renders output register"
      (fun _ => (runSubst "%0" #[opFixed .rax .i32]).getD "") "%eax",
    eqStr "subst: %b0 renders byte register"
      (fun _ => (runSubst "%b0" #[opFixed .rax .i32]).getD "") "%al",
    eqStr "subst: %w0 renders word register"
      (fun _ => (runSubst "%w0" #[opFixed .rax .i32]).getD "") "%ax",
    eqStr "subst: %k0 renders dword register"
      (fun _ => (runSubst "%k0" #[opFixed .rax .i32]).getD "") "%eax",
    eqStr "subst: %q0 renders quad register"
      (fun _ => (runSubst "%q0" #[opFixed .rax .i32]).getD "") "%rax",
    eqStr "subst: %c0 renders bare immediate"
      (fun _ => (runSubst "%c0" #[opImm 5]).getD "") "5",
    eqStr "subst: %P0 renders bare symbol"
      (fun _ => (runSubst "%P0" #[opGlob "g" 0]).getD "") "g",
    eqStr "subst: %[name] renders named operand"
      (fun _ => (runSubst "%[out]" #[opNamed "out" .rax]).getD "") "%eax",
    check "p2-inlineasm: subst: unknown operand number fails" (fun _ => (runSubst "%5" #[opFixed .rax .i32]).isNone),
    check "p2-inlineasm: subst: unknown operand name fails" (fun _ => (runSubst "%[nope]" #[opFixed .rax .i32]).isNone),
    -- operand width: without a modifier the register is named at the operand type's width
    eqStr "subst: char operand renders %al"
      (fun _ => (runSubst "%0" #[opFixed .rax .i8]).getD "") "%al",
    eqStr "subst: short operand renders %ax"
      (fun _ => (runSubst "%0" #[opFixed .rax .i16]).getD "") "%ax",
    eqStr "subst: int operand renders %eax"
      (fun _ => (runSubst "%0" #[opFixed .rax .i32]).getD "") "%eax",
    eqStr "subst: long operand renders %rax"
      (fun _ => (runSubst "%0" #[opFixed .rax .i64]).getD "") "%rax",
    eqStr "subst: char operand in r8 renders %r8b"
      (fun _ => (runSubst "%0" #[opFixed .r8 .i8]).getD "") "%r8b",
    eqStr "subst: short operand in r8 renders %r8w"
      (fun _ => (runSubst "%0" #[opFixed .r8 .i16]).getD "") "%r8w",
    eqStr "subst: int operand in r8 renders %r8d"
      (fun _ => (runSubst "%0" #[opFixed .r8 .i32]).getD "") "%r8d",
    eqStr "subst: long operand in r8 renders %r8"
      (fun _ => (runSubst "%0" #[opFixed .r8 .i64]).getD "") "%r8",
    -- the h modifier: high-byte registers of a/b/c/d only
    eqStr "subst: %h0 renders %ah"
      (fun _ => (runSubst "%h0" #[opFixed .rax .i32]).getD "") "%ah",
    eqStr "subst: %h1 on rcx renders %ch"
      (fun _ => (runSubst "%h1" #[opFixed .rax .i32, opFixed .rcx .i32]).getD "") "%ch",
    eqStr "subst: %h2 on rdx renders %dh"
      (fun _ => (runSubst "%h2" #[opFixed .rax .i32, opFixed .rcx .i32, opFixed .rdx .i32]).getD "") "%dh",
    eqStr "subst: %h3 on rbx renders %bh"
      (fun _ => (runSubst "%h3" #[opFixed .rax .i32, opFixed .rcx .i32, opFixed .rdx .i32, opFixed .rbx .i32]).getD "") "%bh",
    check "p2-inlineasm: subst: %h on rsi fails" (fun _ => (runSubst "%h0" #[opFixed .rsi .i32]).isNone),
    check "p2-inlineasm: subst: %h on r8 fails" (fun _ => (runSubst "%h0" #[opFixed .r8 .i32]).isNone),
    -- register pool: r8/r9 extend the five caller-saved operand registers
    check "p2-inlineasm: pool: first five operands take rax..rdi" (fun _ =>
      let r := runAssign 0 (gprs 5)
      regOf 0 r == some .rax && regOf 1 r == some .rcx && regOf 2 r == some .rdx
        && regOf 3 r == some .rsi && regOf 4 r == some .rdi),
    check "p2-inlineasm: pool: sixth operand takes r8" (fun _ =>
      regOf 5 (runAssign 0 (gprs 6)) == some .r8),
    check "p2-inlineasm: pool: seventh operand takes r9" (fun _ =>
      regOf 6 (runAssign 0 (gprs 7)) == some .r9),
    check "p2-inlineasm: pool: eighth operand fails" (fun _ =>
      (runAssign 0 (gprs 8)).isNone),
    check "p2-inlineasm: pool: fixed r8 operand reserves r8" (fun _ =>
      let r := runAssign 0 (#[opFixed .r8 .i32] ++ gprs 5)
      regOf 0 r == some .r8 && regOf 1 r == some .rax && regOf 5 r == some .rdi),
    check "p2-inlineasm: pool: six live operands allocate r8" (fun _ =>
      usesM .r8 (blk "incl %0\n\taddl %1, %0\n\taddl %2, %0\n\taddl %3, %0\n\taddl %4, %0"
        [ro "=r" .i32 8] [rin "r" .i32 (vreg 0), rin "r" .i32 (vreg 1), rin "r" .i32 (vreg 2),
          rin "r" .i32 (vreg 3), rin "r" .i32 (vreg 4)])),
    -- width through selection: the substituted body parses at the operand width
    check "p2-inlineasm: width-sel: incb on i8 output selects byte inc" (fun _ => (selI (blk "incb %0" [ro "=r" .i8 8] [])).any (isUnaryOn .inc .w8 .rax)),
    check "p2-inlineasm: width-sel: incw on i16 output selects word inc" (fun _ => (selI (blk "incw %0" [ro "=r" .i16 8] [])).any (isUnaryOn .inc .w16 .rax)),
    check "p2-inlineasm: width-sel: incl on i32 output selects dword inc" (fun _ => (selI (blk "incl %0" [ro "=r" .i32 8] [])).any (isUnaryOn .inc .w32 .rax)),
    check "p2-inlineasm: width-sel: incq on i64 output selects quad inc" (fun _ => (selI (blk "incq %0" [ro "=r" .i64 8] [])).any (isUnaryOn .inc .w64 .rax)),
    -- full pipeline
    check "p2-inlineasm: pipeline: ext assembles" (fun _ => asmAssembles extRR),
    check "p2-inlineasm: pipeline: rw assembles" (fun _ => asmAssembles extRW),
    check "p2-inlineasm: pipeline: match assembles" (fun _ => asmAssembles extMatch),
    check "p2-inlineasm: pipeline: fixed a assembles" (fun _ => asmAssembles (blk "incl %0" [ro "=a" .i32 8] [])),
    check "p2-inlineasm: pipeline: mem global assembles" (fun _ => asmAssembles (blk "incl %0" [] [rmem "m" .i32 (gval "g" 0)])),
    check "p2-inlineasm: pipeline: xmm assembles" (fun _ => asmAssembles extXmm),
    check "p2-inlineasm: pipeline: allocation succeeds" (fun _ => allocOk extRR),
    check "p2-inlineasm: pipeline: basic assembles" (fun _ => asmAssembles (basicBlk "nop; call foo; nop")),
    -- asm goto: the front end appends dispatch arms to the template and a hidden selector
    -- output as the last operand (0 on the fallthrough path, k+1 in the arm of target k)
    check "p2-inlineasm: goto: selection succeeds with a val-less selector output"
      (fun _ => okA gotoBlk),
    check "p2-inlineasm: goto: selector written back to its vreg" (fun _ => (selI gotoBlk).any (isMovToVirt 9)),
    check "p2-inlineasm: goto: user output still written back" (fun _ => (selI gotoBlk).any (isMovToVirt 8)),
    check "p2-inlineasm: goto: selector register listed as def" (fun _ => defsM .rcx gotoBlk),
    check "p2-inlineasm: goto: selector register not listed as use" (fun _ => !usesM .rcx gotoBlk),
    check "p2-inlineasm: goto: immediate arm writes 0 to selector" (fun _ => (selI gotoBlk).any (isMovImmTo .rcx 0)),
    check "p2-inlineasm: goto: taken arm writes 1 to selector" (fun _ => (selI gotoBlk).any (isMovImmTo .rcx 1)),
    check "p2-inlineasm: goto: input still moved into its register" (fun _ => (selI gotoBlk).any (isMovToPhys .rdx)),
    check "p2-inlineasm: goto: block assembles" (fun _ => asmAssembles gotoBlk),
    check "p2-inlineasm: goto: allocation succeeds" (fun _ => allocOk gotoBlk),
    check "p2-inlineasm: goto: two labels produce two arms" (fun _ =>
      let two := blk (gotoTpl ++ "\n.Lasmg%=_1:\n\tmovl $2, %1\n\tjmp .Lasmg%=_x")
        [ro "=r" .i32 8, ro "=r" .i32 9] [rin "r" .i32 (vreg 0)]
      (selI two).any (isMovImmTo .rcx 2)),
    check "p2-inlineasm: goto: hand-built %l reference still rejected"
      (fun _ => badA (blk "x %l0" [ro "=r" .i32 8] []))]

def group : Group := { name := "p2-inlineasm", cases := cases }

end Tests.Unit.P2.INLINEASM
