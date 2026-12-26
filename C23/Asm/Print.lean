/-
  C23.Asm.Print — print `X86.AsmProgram` as GNU-as compatible AT&T syntax (`c23cc -S`).
  Must round-trip with `Asm.Parse` (`parse (print p) = p` for programs produced by the code
  generator: physical registers, real addressing modes).

  GNU as (and clang's integrated assembler) require every register operand to be named at
  the instruction's operand width (`movl %edi, %eax`, not `movl %rdi, %rax`), so each
  instruction class names its GPR operands via `printOprW` / `printGPRW` at its own width.

  OWNER: task W2-ASMTEXT.
-/
import C23.Core.X86

def C23.X86.Reg.name : Reg → String
  | .rax => "rax" | .rcx => "rcx" | .rdx => "rdx" | .rbx => "rbx"
  | .rsp => "rsp" | .rbp => "rbp" | .rsi => "rsi" | .rdi => "rdi"
  | .r8 => "r8" | .r9 => "r9" | .r10 => "r10" | .r11 => "r11"
  | .r12 => "r12" | .r13 => "r13" | .r14 => "r14" | .r15 => "r15"

/-- Register name at a given width (`%rax`/`%eax`/`%ax`/`%al`, `%r8d`, `%spl`, ...). -/
def C23.X86.Reg.at : Reg → Width → String
  | .rax, .w64 => "rax" | .rcx, .w64 => "rcx" | .rdx, .w64 => "rdx" | .rbx, .w64 => "rbx"
  | .rsp, .w64 => "rsp" | .rbp, .w64 => "rbp" | .rsi, .w64 => "rsi" | .rdi, .w64 => "rdi"
  | r, .w64 => r.name
  | .rax, .w32 => "eax" | .rcx, .w32 => "ecx" | .rdx, .w32 => "edx" | .rbx, .w32 => "ebx"
  | .rsp, .w32 => "esp" | .rbp, .w32 => "ebp" | .rsi, .w32 => "esi" | .rdi, .w32 => "edi"
  | r, .w32 => r.name ++ "d"
  | .rax, .w16 => "ax" | .rcx, .w16 => "cx" | .rdx, .w16 => "dx" | .rbx, .w16 => "bx"
  | .rsp, .w16 => "sp" | .rbp, .w16 => "bp" | .rsi, .w16 => "si" | .rdi, .w16 => "di"
  | r, .w16 => r.name ++ "w"
  | .rax, .w8 => "al" | .rcx, .w8 => "cl" | .rdx, .w8 => "dl" | .rbx, .w8 => "bl"
  | .rsp, .w8 => "spl" | .rbp, .w8 => "bpl" | .rsi, .w8 => "sil" | .rdi, .w8 => "dil"
  | r, .w8 => r.name ++ "b"


def C23.X86.AluOp.name : AluOp → String
  | .add => "add" | .or => "or" | .adc => "adc" | .sbb => "sbb"
  | .and => "and" | .sub => "sub" | .xor => "xor" | .cmp => "cmp"

def C23.X86.ShiftOp.name : ShiftOp → String
  | .rol => "rol" | .ror => "ror" | .shl => "shl" | .shr => "shr" | .sar => "sar"

def C23.X86.Cond.name : Cond → String
  | .o => "o" | .no => "no" | .b => "b" | .ae => "ae" | .e => "e" | .ne => "ne" | .be => "be" | .a => "a" | .s => "s" | .ns => "ns" | .p => "p" | .np => "np" | .l => "l" | .ge => "ge" | .le => "le" | .g => "g"

namespace C23.Asm


open C23.X86

/-! ## Register names -/


def printGPR : GPR → String
  | .phys r => "%" ++ r.at .w64
  | .virt n => s!"%v{n}"

def printGPRW (w : Width) (g : GPR) : String :=
  match g with
  | .phys r => "%" ++ r.at w
  | .virt n => s!"%v{n}"

def printXReg : XReg → String
  | .phys n => s!"%xmm{n}"
  | .virt n => s!"%xv{n}"

/-- Memory operand `sym + disp(base,index,scale)` in AT&T syntax. -/
def printMem (m : Mem) : String :=
  let idxS : String :=
    match m.index with
    | none => ""
    | some (g, s) => "," ++ printGPR g ++ "," ++ toString s
  -- phase 2: relocation modifier and segment prefix
  let modS : String := match m.symMod with
    | .none => "" | .tpoff => "@tpoff" | .gottpoff => "@gottpoff" | .gotpcrel => "@GOTPCREL" | .plt => "@PLT"
  let segS : String := match m.seg with
    | some .fs => "%fs:" | some .gs => "%gs:" | none => ""
  let head : String :=
    match m.sym with
    | some s => if m.disp == 0 then s ++ modS else s ++ modS ++ (if m.disp > 0 then "+" else "") ++ toString m.disp
    | none => toString m.disp
  let head := segS ++ head
  match m.base, m.index with
  | .none, .none => head
  | _, _ =>
    let baseS : String :=
      match m.base with
      | .none => "" | .rip => "%rip" | .reg r => printGPRW .w64 r
      | .slot _ | .incomingArgs => ""   -- pseudo bases are resolved before printing
    head ++ "(" ++ baseS ++ idxS ++ ")"

def printOpr : Opnd → String
  | .reg r => printGPR r
  | .xmm x => printXReg x
  | .imm v => "$" ++ toString v
  | .mem m => printMem m

/-- Operand printer that names GPR operands at width `w` (memory base/index registers
    always stay 64-bit names). -/
def printOprW (w : Width) : Opnd → String
  | .reg r => printGPRW w r
  | .xmm x => printXReg x
  | .imm v => "$" ++ toString v
  | .mem m => printMem m

/-- x87 format-size letter for a memory load/store of `n` bytes. -/
def x87Size (n : Nat) : String :=
  match n with | 2 => "s" | 4 => "l" | 8 => "q" | _ => "t"

/-- `fld`/`fstp` size letters: 4 → `s`, 8 → `l`, 10 → `t` (matches `Asm.parseX87`). -/
def x87StSize (n : Nat) : String :=
  match n with | 8 => "l" | 10 => "t" | _ => "s"

/-- `fild`-style size letters: 2 → `s`, 4 → `l`, 8 → `ll`. -/
def x87IntSize (n : Nat) : String :=
  match n with | 2 => "s" | 4 => "l" | _ => "ll"

def x87Name : X87Op → String
  | .fldMem n m => "fld" ++ x87StSize n ++ " " ++ printMem m
  | .fstpMem n m => "fstp" ++ x87StSize n ++ " " ++ printMem m
  | .fildMem n m => "fild" ++ x87IntSize n ++ " " ++ printMem m
  | .fistpMem n m => "fistp" ++ x87Size n ++ " " ++ printMem m
  | .fisttpMem n m => "fisttp" ++ x87Size n ++ " " ++ printMem m
  | .fldSt i => "fld %st(" ++ toString i ++ ")"
  | .fstpSt i => "fstp %st(" ++ toString i ++ ")"
  | .fxch i => "fxch %st(" ++ toString i ++ ")"
  | .fucomip i => "fucomip %st(" ++ toString i ++ ")"
  | .fnstcw m => "fnstcw " ++ printMem m
  | .fldcw m => "fldcw " ++ printMem m
  | .faddp => "faddp"
  | .fsubp => "fsubp"
  | .fsubrp => "fsubrp"
  | .fmulp => "fmulp"
  | .fdivp => "fdivp"
  | .fdivrp => "fdivrp"
  | .fchs => "fchs"
  | .fabs => "fabs"
  | .fldz => "fldz"
  | .fld1 => "fld1"
def printUnaryName : UnaryOp → String
  | .not => "not" | .neg => "neg" | .mul => "mul" | .imul => "imul"
  | .div => "div" | .idiv => "idiv" | .inc => "inc" | .dec => "dec"
/-- Width of the GPR operand of an SSE integer-transfer instruction (`movd`: 32-bit,
    `movq`: 64-bit); every other SSE op only takes xmm / memory operands. -/
def sseGprW : SseOp → Width
  | .movdToX => .w32 | .movdFromX => .w32
  | .movqToX => .w64 | .movqFromX => .w64
  | _ => .w64

def printSseName : SseOp → String
  | .movdToX => "movd" | .movqToX => "movq" | .movdFromX => "movd" | .movqFromX => "movq"
  | .movss => "movss" | .movsd => "movsd" | .movaps => "movaps" | .movapd => "movapd" | .addss => "addss" | .addsd => "addsd" | .subss => "subss" | .subsd => "subsd" | .mulss => "mulss" | .mulsd => "mulsd" | .divss => "divss" | .divsd => "divsd" | .sqrtss => "sqrtss" | .sqrtsd => "sqrtsd" | .minss => "minss" | .minsd => "minsd" | .maxss => "maxss" | .maxsd => "maxsd" | .ucomiss => "ucomiss" | .ucomisd => "ucomisd" | .comiss => "comiss" | .comisd => "comisd" | .cvtss2sd => "cvtss2sd" | .cvtsd2ss => "cvtsd2ss" | .andps => "andps" | .andpd => "andpd" | .andnps => "andnps" | .andnpd => "andnpd" | .orps => "orps" | .orpd => "orpd" | .xorps => "xorps" | .xorpd => "xorpd" | .pxor => "pxor"
/-- phase 2 (DBG1): one `.cfi_*` directive in GNU as syntax. -/
def printCfi : Cfi → String
  | .startproc => ".cfi_startproc"
  | .endproc => ".cfi_endproc"
  | .defCfa r n => ".cfi_def_cfa %" ++ r.name ++ ", " ++ toString n
  | .defCfaOffset n => ".cfi_def_cfa_offset " ++ toString n
  | .defCfaRegister r => ".cfi_def_cfa_register %" ++ r.name
  | .offset r n => ".cfi_offset %" ++ r.name ++ ", " ++ toString n
  | .restore r => ".cfi_restore %" ++ r.name
  | .rememberState => ".cfi_remember_state"
  | .restoreState => ".cfi_restore_state"

def printTarget : Target → String
  | .sym n => n
  | .ind o => "*" ++ printOpr o
/-- Print one instruction in GNU-as AT&T syntax (operands in src, dst order). -/
def printInstrRest : Instr → String
  | .call t => "call " ++ printTarget t
  | .ret => "ret"
  | .leave => "leave"
  | .syscall => "syscall"
  | .nop => "nop"
  | .ud2 => "ud2"
  | .repMovsb => "rep movsb"
  | .repStosb => "rep stosb"
  | .cdq w => match w with
      | .w16 => "cwtd" | .w32 => "cltd" | _ => "cqto"
  | .cltq => "cltq"
  | .sse op dst src =>
      let w := sseGprW op
      printSseName op ++ " " ++ printOprW w src ++ ", " ++ printOprW w dst
  | .cvt op w dst src =>
      let nm : String := match op with
        | .cvtsi2ss => "cvtsi2ss" | .cvtsi2sd => "cvtsi2sd"
        | .cvttss2si => "cvttss2si" | .cvttsd2si => "cvttsd2si"
      let sfx : String := match op, w with
        | .cvtsi2ss, .w32 => "l" | .cvtsi2ss, _ => "q"
        | .cvtsi2sd, .w32 => "l" | .cvtsi2sd, _ => "q"
        | .cvttss2si, .w32 => "" | .cvttss2si, _ => "q"
        | .cvttsd2si, .w32 => "" | .cvttsd2si, _ => "q"
      -- the integer operand (source of cvtsi2s*, destination of cvtt*s2si) is at width `w`
      let srcS : String := match op with
        | .cvtsi2ss | .cvtsi2sd => printOprW w src
        | _ => printOpr src
      let dstS : String := match op with
        | .cvttss2si | .cvttsd2si => printOprW w dst
        | _ => printOpr dst
      nm ++ sfx ++ " " ++ srcS ++ ", " ++ dstS
  | .x87 op => x87Name op
  | .imul2 w dst src => "imul" ++ w.suffix ++ " " ++ printOprW w src ++ ", " ++ printGPRW w dst
  | .imul3 w dst src imm =>
      "imul" ++ w.suffix ++ " $" ++ toString imm ++ ", " ++ printOprW w src ++ ", " ++ printGPRW w dst
  -- phase 2 (the encoder support is task PH2-ASM-EXT)
  | .xchg w dst src => "xchg" ++ w.suffix ++ " " ++ printGPRW w src ++ ", " ++ printOprW w dst
  | .xadd w dst src => "xadd" ++ w.suffix ++ " " ++ printGPRW w src ++ ", " ++ printOprW w dst
  | .cmpxchg w dst src => "cmpxchg" ++ w.suffix ++ " " ++ printGPRW w src ++ ", " ++ printOprW w dst
  | .mfence => "mfence" | .lfence => "lfence" | .sfence => "sfence" | .pause => "pause"
  | .cpuid => "cpuid" | .rdtsc => "rdtsc" | .hlt => "hlt" | .int3 => "int3"
  | .bswap w r => "bswap" ++ w.suffix ++ " " ++ printGPRW w r
  | .bsf w d src => "bsf" ++ w.suffix ++ " " ++ printOprW w src ++ ", " ++ printGPRW w d
  | .bsr w d src => "bsr" ++ w.suffix ++ " " ++ printOprW w src ++ ", " ++ printGPRW w d
  | .popcnt w d src => "popcnt" ++ w.suffix ++ " " ++ printOprW w src ++ ", " ++ printGPRW w d
  | .asmUses _ _ => "# asm uses" | .asmDefs _ _ => "# asm defs"
  | .dbgLoc f l c => ".loc " ++ toString f ++ " " ++ toString l ++ " " ++ toString c
  | .cfi d => printCfi d
  | _ => ""

/-- Print an 8-bit instruction on a legacy high-byte register (`%ah`/`%ch`/`%dh`/`%bh`). -/
def printHi8 (i : Hi8Instr) : String :=
  match i with
  | .movImm d v => "movb $" ++ toString v ++ ", %" ++ d.name
  | .movToHi d src => "movb " ++ printOprW .w8 src ++ ", %" ++ d.name
  | .movFromHi dst s => "movb %" ++ s.name ++ ", " ++ printOprW .w8 dst
  | .movHiHi d s => "movb %" ++ s.name ++ ", %" ++ d.name
  | .aluImm op d v => op.name ++ "b $" ++ toString v ++ ", %" ++ d.name
  | .aluToHi op d src => op.name ++ "b " ++ printOprW .w8 src ++ ", %" ++ d.name
  | .aluFromHi op dst s => op.name ++ "b %" ++ s.name ++ ", " ++ printOprW .w8 dst
  | .aluHiHi op d s => op.name ++ "b %" ++ s.name ++ ", %" ++ d.name
  | .unary op d => printUnaryName op ++ "b %" ++ d.name
  | .shift op d cnt =>
      op.name ++ "b " ++
        (match cnt with | some n => "$" ++ toString n | none => "%cl") ++ ", %" ++ d.name
  | .testImm d v => "testb $" ++ toString v ++ ", %" ++ d.name
  | .testHi a b => "testb %" ++ a.name ++ ", %" ++ b.name
  | .testOp h other => "testb " ++ printOprW .w8 other ++ ", %" ++ h.name
  | .movzx dw d s => "movzb" ++ dw.suffix ++ " %" ++ s.name ++ ", " ++ printGPRW dw d
  | .movsx dw d s => "movsb" ++ dw.suffix ++ " %" ++ s.name ++ ", " ++ printGPRW dw d
  | .xchgHi h other => "xchgb " ++ printOprW .w8 other ++ ", %" ++ h.name
  | .xchgHiHi a b => "xchgb %" ++ a.name ++ ", %" ++ b.name

/-- Print one instruction in GNU-as AT&T syntax (operands in src, dst order). -/
def printInstr : Instr → String
  | .mov w dst src => "mov" ++ w.suffix ++ " " ++ printOprW w src ++ ", " ++ printOprW w dst
  | .movabs dst v => "movabsq $" ++ toString v ++ ", " ++ printGPRW .w64 dst
  | .movzx dw sw dst src =>
      "movz" ++ sw.suffix ++ dw.suffix ++ " " ++ printOprW sw src ++ ", " ++ printGPRW dw dst
  | .movsx dw sw dst src =>
      "movs" ++ sw.suffix ++ dw.suffix ++ " " ++ printOprW sw src ++ ", " ++ printGPRW dw dst
  | .lea w dst m => "lea" ++ w.suffix ++ " " ++ printMem m ++ ", " ++ printGPRW w dst
  | .cmov c w dst src =>
      -- no size suffix: the parser takes the width from the destination register name
      "cmov" ++ c.name ++ " " ++ printOprW w src ++ ", " ++ printGPRW w dst
  | .alu op w dst src => op.name ++ w.suffix ++ " " ++ printOprW w src ++ ", " ++ printOprW w dst
  | .test w a b => "test" ++ w.suffix ++ " " ++ printOprW w b ++ ", " ++ printOprW w a
  | .unary op w dst => printUnaryName op ++ w.suffix ++ " " ++ printOprW w dst
  | .shift op w dst cnt =>
      op.name ++ w.suffix ++ " " ++
        (match cnt with | some n => "$" ++ toString n | none => "%cl") ++ ", " ++ printOprW w dst
  | .setcc c dst => "set" ++ c.name ++ " " ++ printOprW .w8 dst
  | .pop dst => "popq " ++ printOpr dst
  | .push src => "pushq " ++ printOpr src
  | .jmp t => "jmp " ++ printTarget t
  | .jcc c t => "j" ++ c.name ++ " " ++ t
  | .lock i => "lock " ++ printInstr i
  | .hi8 h => printHi8 h
  | i => printInstrRest i

/-- Print one struct/union member as `name:ty@off[:bitSize[:bitOffset]]` (the form
    `Asm.Parse.dbgMemberOf` reads back). -/
def printDbgMember (m : Debug.Member) : String :=
  m.name ++ ":" ++ m.ty ++ "@" ++ toString m.offset ++
    (if m.bitSize == 0 then "" else ":" ++ toString m.bitSize ++ ":" ++ toString m.bitOffset)

/-- Print a `Debug.DType` as the argument list of `.dbg_type` (after the key): the exact
    inverse of `Asm.Parse.dbgTypeOf`. -/
def printDbgType (t : Debug.DType) : String :=
  let k : Option Debug.TypeKey → String
    | some s => s | none => ""
  match t with
  | .base nm sz en => "base, " ++ nm ++ ", " ++ toString sz ++ ", " ++ toString en
  | .qualified tag to =>
      let nm : String := match tag with
        | 0x26 => "const" | 0x35 => "volatile" | 0x37 => "restrict" | _ => "atomic"
      nm ++ ", " ++ k to
  | .pointer to => "pointer, " ++ k to
  | .typedef nm to => "typedef, " ++ nm ++ ", " ++ k to
  | .struct u nm sz comp ms =>
      (if u then "union" else "struct") ++ ", " ++ (nm.getD "") ++ ", " ++ toString sz ++
        ", " ++ (if comp then "1" else "0") ++
        String.join (ms.map (fun m => ", " ++ printDbgMember m))
  | .enum nm sz und vs =>
      "enum, " ++ (nm.getD "") ++ ", " ++ toString sz ++ ", " ++ k und ++
        String.join (vs.map (fun p => ", " ++ p.1 ++ "=" ++ toString p.2))
  | .array el cnt => "array, " ++ el ++ ", " ++ (cnt.map toString |>.getD "")
  | .func ret ps vari pro =>
      "func, " ++ k ret ++ ", " ++ (if vari then "1" else "0") ++ ", " ++
        (if pro then "1" else "0") ++
        String.join (ps.map (fun p => ", " ++ p))

/-- Print a `Debug.Var` location and options as the tail of `.dbg_var`. -/
def printDbgVar (v : Debug.Var) : String :=
  let loc : String := match v.loc with
    | .none => "none"
    | .breg r o => "breg, " ++ toString r ++ ", " ++ toString o
    | .addr s => "addr, " ++ s
    | .tls s => "tls, " ++ s
  loc ++
    (if v.line != 0 then ", line=" ++ toString v.line else "") ++
    (match v.func with | some f => ", func=" ++ f | none => "") ++
    (if v.isParam then ", param=1" else "") ++
    (if v.external then ", external=1" else "")

/-- Print one program item as one output line (no trailing newline). -/
def printItem : AsmItem → String
  | .instr i => "  " ++ printInstr i
  | .label l => l ++ ":"
  | .section s =>
      -- `.text/.data/.bss` are GNU-as directives; `.rodata` and the phase-2 sections are
      -- not (`.rodata`/`.init_array` alone are "unknown pseudo-op"), so they need the
      -- `.section` form.
      match s with
      | .text => ".text" | .data => ".data" | .bss => ".bss"
      | .rodata => ".section .rodata"
      | .tdata => ".section .tdata,\"awT\",@progbits"
      | .tbss => ".section .tbss,\"awT\",@nobits"
      | .initArray => ".section .init_array,\"aw\""
      | .finiArray => ".section .fini_array,\"aw\""
  | .globl n => ".globl " ++ n
  | .weak n => ".weak " ++ n
  | .symType n t =>
      ".type " ++ n ++ "," ++
        (match t with | .func => "@function" | .object => "@object" | .notype => "@notype")
  | .symSize n s => ".size " ++ n ++ "," ++ toString s
  | .align n => ".balign " ++ toString n
  | .data d =>
      match d with
      | .bytes b => ".byte " ++ String.intercalate "," (b.toList.map (fun v => toString v.toNat))
      | .zero n => ".zero " ++ toString n
      | .addr sym addend size =>
          let v : String :=
            if sym == "" then toString addend
            else if addend == 0 then sym
            else sym ++ (if addend > 0 then "+" else "") ++ toString addend
          if size == 4 then ".long " ++ v else ".quad " ++ v
  -- phase 2
  | .sectionNamed n fl ty => ".section " ++ n ++ ",\"" ++ fl ++ "\"" ++ (if ty == "" then "" else ",@" ++ ty)
  | .file n name => ".file " ++ toString n ++ " \"" ++ name ++ "\""
  | .loc f l c => ".loc " ++ toString f ++ " " ++ toString l ++ " " ++ toString c
  | .setSym n t => ".set " ++ n ++ ", " ++ t
  | .localSym n => ".local " ++ n
  -- L3-DBG2 records (MAN110): the textual form the assembler reads back (Asm.Parse)
  | .dbgType k t => ".dbg_type " ++ k ++ ", " ++ printDbgType t
  | .dbgVar v => ".dbg_var " ++ v.name ++ ", " ++ v.ty ++ ", " ++ printDbgVar v
  | .dbgFunc f t => ".dbg_func " ++ f ++ ", " ++ t

/-- Print a whole program as a `.s` file (GNU-as compatible; readable back by `Asm.parseAsm`). -/
def printAsm (p : AsmProgram) : String :=
  String.intercalate "\n" (p.toList.map printItem) ++ "\n"
