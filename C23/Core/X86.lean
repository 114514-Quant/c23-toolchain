/-
  C23.Core.X86 — LOCKED CORE CONTRACT.
  x86-64 machine instructions shared by the code generator (which may use virtual registers and
  frame-slot pseudo addresses) and the assembler/encoder (which accepts only physical registers and
  real addressing modes). AT&T syntax is used for printing/parsing (`Asm.Print`/`Asm.Parse`).

  Field order convention: `dst` then `src` (Intel order) in constructors; printers emit AT&T order.
-/
import C23.Core.Basic
import C23.Core.Debug

namespace C23.X86

set_option maxHeartbeats 4000000

inductive Reg where
  | rax | rcx | rdx | rbx | rsp | rbp | rsi | rdi
  | r8 | r9 | r10 | r11 | r12 | r13 | r14 | r15
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- Hardware register number 0..15 (used in ModRM/SIB/REX). -/
def Reg.num : Reg → Nat
  | .rax => 0 | .rcx => 1 | .rdx => 2 | .rbx => 3 | .rsp => 4 | .rbp => 5 | .rsi => 6 | .rdi => 7
  | .r8 => 8 | .r9 => 9 | .r10 => 10 | .r11 => 11 | .r12 => 12 | .r13 => 13 | .r14 => 14 | .r15 => 15

def Reg.all : List Reg :=
  [.rax, .rcx, .rdx, .rbx, .rsp, .rbp, .rsi, .rdi, .r8, .r9, .r10, .r11, .r12, .r13, .r14, .r15]

def Reg.ofNum? (n : Nat) : Option Reg := Reg.all[n]?

/-- Operand width. -/
inductive Width where
  | w8 | w16 | w32 | w64     -- AT&T suffixes b, w, l, q
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

def Width.bytes : Width → Nat
  | .w8 => 1 | .w16 => 2 | .w32 => 4 | .w64 => 8

def Width.suffix : Width → String
  | .w8 => "b" | .w16 => "w" | .w32 => "l" | .w64 => "q"

/-- General purpose register: physical or virtual (before register allocation). -/
inductive GPR where
  | phys (r : Reg)
  | virt (n : Nat)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- SSE register: physical xmm0..xmm15 or virtual. -/
inductive XReg where
  | phys (n : Nat)
  | virt (n : Nat)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive Base where
  | none
  | reg (r : GPR)
  /-- `sym(%rip)` addressing: `Mem.sym` must be set; `disp` is the addend. -/
  | rip
  /-- Pseudo base: frame slot `n` of the current function (resolved by `CG.Frame` to `%rbp`-relative). -/
  | slot (n : Nat)
  /-- Pseudo base: incoming stack argument area (`16(%rbp)` + disp after the prologue). -/
  | incomingArgs
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- Segment override (phase 2: `%fs:` for thread-local storage). -/
inductive SegReg where
  | fs | gs
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- Relocation modifier of a symbolic displacement (phase 2): `sym@tpoff` (R_X86_64_TPOFF32),
    `sym@gottpoff(%rip)` (GOTTPOFF), `sym@GOTPCREL(%rip)` (GOTPCREL / REX_GOTPCRELX), `sym@PLT`. -/
inductive SymMod where
  | none | tpoff | gottpoff | gotpcrel | plt
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- Memory operand `seg:sym@mod + disp(base, index, scale)`. -/
structure Mem where
  base : Base := .none
  index : Option (GPR × Nat) := none   -- scale ∈ {1,2,4,8}
  disp : Int := 0
  sym : Option String := none
  /-- phase 2: segment override prefix -/
  seg : Option SegReg := none
  /-- phase 2: relocation modifier of `sym` -/
  symMod : SymMod := .none
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive Opnd where
  | reg (r : GPR)
  | xmm (x : XReg)
  | imm (v : Int)
  | mem (m : Mem)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive Cond where
  | o | no | b | ae | e | ne | be | a | s | ns | p | np | l | ge | le | g
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- Condition code number used in Jcc/SETcc/CMOVcc encodings (0x0..0xF). -/
def Cond.num : Cond → Nat
  | .o => 0 | .no => 1 | .b => 2 | .ae => 3 | .e => 4 | .ne => 5 | .be => 6 | .a => 7
  | .s => 8 | .ns => 9 | .p => 10 | .np => 11 | .l => 12 | .ge => 13 | .le => 14 | .g => 15

inductive AluOp where
  | add | or | adc | sbb | and | sub | xor | cmp
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive UnaryOp where
  | not | neg | mul | imul | div | idiv | inc | dec
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive ShiftOp where
  | rol | ror | shl | shr | sar
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- Scalar SSE/SSE2 operations (`dst` is an xmm register unless noted). -/
inductive SseOp where
  | movss | movsd          -- xmm←xmm/m, m←xmm
  | movaps | movapd        -- xmm←xmm
  | movdToX | movqToX      -- xmm ← r32/m32, xmm ← r64/m64   (movd / movq)
  | movdFromX | movqFromX  -- r32/m32 ← xmm, r64/m64 ← xmm
  | addss | addsd | subss | subsd | mulss | mulsd | divss | divsd
  | sqrtss | sqrtsd | minss | minsd | maxss | maxsd
  | ucomiss | ucomisd | comiss | comisd
  | cvtss2sd | cvtsd2ss
  | andps | andpd | andnps | andnpd | orps | orpd | xorps | xorpd
  | pxor
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- Integer ↔ float conversions; the instruction's width (w32 or w64) is that of the integer operand. -/
inductive CvtOp where
  | cvtsi2ss | cvtsi2sd        -- xmm ← r/m (int)
  | cvttss2si | cvttsd2si      -- r ← xmm/m (truncate)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- x87 operations used for `long double`. Memory forms take the format width in bytes
    (fld/fstp: 4, 8, 10; fild/fistp: 2, 4, 8). `st i` forms take a stack index. -/
inductive X87Op where
  | fldMem (bytes : Nat) (m : Mem)
  | fstpMem (bytes : Nat) (m : Mem)
  | fildMem (bytes : Nat) (m : Mem)
  | fistpMem (bytes : Nat) (m : Mem)
  | fisttpMem (bytes : Nat) (m : Mem)
  | fldSt (i : Nat)
  | fstpSt (i : Nat)
  | fxch (i : Nat)
  | faddp | fsubp | fsubrp | fmulp | fdivp | fdivrp     -- st(1) op= st(0), pop
  | fchs | fabs | fldz | fld1
  | fucomip (i : Nat)                                  -- compare st(0) with st(i), set EFLAGS, pop
  | fnstcw (m : Mem) | fldcw (m : Mem)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- Branch/call target. -/
inductive Target where
  /-- Label or symbol name (direct rel32/rel8; external symbols get a PLT32/PC32 relocation). -/
  | sym (name : String)
  /-- Indirect through register or memory. -/
  | ind (o : Opnd)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- phase 2 (DBG1): call-frame-information directives emitted by the code generator with `-g`
    (GNU as `.cfi_*` syntax); the assembler turns them into `.debug_frame` CIE/FDE records.
    Offsets are in bytes; `offset r n` = register `r` saved at CFA + `n`. -/
inductive Cfi where
  /-- `.cfi_startproc` -/
  | startproc
  /-- `.cfi_endproc` -/
  | endproc
  /-- `.cfi_def_cfa %r, n` -/
  | defCfa (r : Reg) (off : Int)
  /-- `.cfi_def_cfa_offset n` -/
  | defCfaOffset (off : Int)
  /-- `.cfi_def_cfa_register %r` -/
  | defCfaRegister (r : Reg)
  /-- `.cfi_offset %r, n` -/
  | offset (r : Reg) (off : Int)
  /-- `.cfi_restore %r` -/
  | restore (r : Reg)
  /-- `.cfi_remember_state` -/
  | rememberState
  /-- `.cfi_restore_state` -/
  | restoreState
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- Legacy 8-bit high-byte registers (`%ah`/`%ch`/`%dh`/`%bh`, hardware encoding 4..7 WITHOUT REX).
    x86-64 forbids combining these with any REX-requiring operand (`%r8`..`%r15`, `%spl`/`%bpl`/`%sil`/`%dil`). -/
inductive HiReg where
  | ah | ch | dh | bh
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

def HiReg.num : HiReg → Nat
  | .ah => 4 | .ch => 5 | .dh => 6 | .bh => 7

def HiReg.name : HiReg → String
  | .ah => "ah" | .ch => "ch" | .dh => "dh" | .bh => "bh"

/-- 8-bit instructions touching a legacy high-byte register (`%ah`/`%ch`/`%dh`/`%bh`). -/
inductive Hi8Instr where
  | movImm (dst : HiReg) (imm : Int)
  | movToHi (dst : HiReg) (src : Opnd)
  | movFromHi (dst : Opnd) (src : HiReg)
  | movHiHi (dst src : HiReg)
  | aluImm (op : AluOp) (dst : HiReg) (imm : Int)
  | aluToHi (op : AluOp) (dst : HiReg) (src : Opnd)
  | aluFromHi (op : AluOp) (dst : Opnd) (src : HiReg)
  | aluHiHi (op : AluOp) (dst src : HiReg)
  | unary (op : UnaryOp) (dst : HiReg)
  | shift (op : ShiftOp) (dst : HiReg) (count : Option Nat)
  | testImm (dst : HiReg) (imm : Int)
  | testHi (a b : HiReg)
  | testOp (hi : HiReg) (other : Opnd)
  | movzx (dw : Width) (dst : GPR) (src : HiReg)
  | movsx (dw : Width) (dst : GPR) (src : HiReg)
  | xchgHi (hi : HiReg) (other : Opnd)
  | xchgHiHi (a b : HiReg)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive Instr where
  | mov (w : Width) (dst src : Opnd)
  /-- `movabs $imm64, %r64` -/
  | movabs (dst : GPR) (imm : Int)
  /-- zero-extend `sw`→`dw` (`movzbl`, `movzwq`, ...). 32→64 zero extension is plain `movl`. -/
  | movzx (dw sw : Width) (dst : GPR) (src : Opnd)
  /-- sign-extend `sw`→`dw` (`movsbl`, `movslq`, ...). -/
  | movsx (dw sw : Width) (dst : GPR) (src : Opnd)
  | lea (w : Width) (dst : GPR) (m : Mem)
  | alu (op : AluOp) (w : Width) (dst src : Opnd)
  | test (w : Width) (a b : Opnd)
  /-- `imul src, dst` (two-operand) -/
  | imul2 (w : Width) (dst : GPR) (src : Opnd)
  /-- `imul $imm, src, dst` (three-operand) -/
  | imul3 (w : Width) (dst : GPR) (src : Opnd) (imm : Int)
  | unary (op : UnaryOp) (w : Width) (dst : Opnd)
  /-- shift by immediate (`count = some n`) or by `%cl` (`count = none`). -/
  | shift (op : ShiftOp) (w : Width) (dst : Opnd) (count : Option Nat)
  | setcc (c : Cond) (dst : Opnd)
  | cmov (c : Cond) (w : Width) (dst : GPR) (src : Opnd)
  /-- Sign-extend accumulator into the rdx family: `w16` cwtd, `w32` cltd (cdq), `w64` cqto (cqo). -/
  | cdq (w : Width)
  /-- `cltq` (cdqe): sign-extend eax into rax. -/
  | cltq
  | push (src : Opnd)
  | pop (dst : Opnd)
  | jmp (t : Target)
  | jcc (c : Cond) (target : String)
  | call (t : Target)
  | ret
  | leave
  | syscall
  | nop
  | ud2
  | repMovsb
  | repStosb
  | sse (op : SseOp) (dst src : Opnd)
  | cvt (op : CvtOp) (w : Width) (dst src : Opnd)
  | x87 (op : X87Op)
  -- Phase 2 (docs/PHASE2.md §x86 additions).
  /-- `lock` prefix on a read-modify-write instruction with a memory destination
      (`add/sub/and/or/xor/inc/dec/neg/not/xadd/cmpxchg/btsetc`) -/
  | lock (i : Instr)
  /-- `xchg %src, dst` (implicitly locked when `dst` is memory) -/
  | xchg (w : Width) (dst : Opnd) (src : GPR)
  /-- `xadd %src, dst`: `tmp ← dst + src; src ← dst; dst ← tmp` -/
  | xadd (w : Width) (dst : Opnd) (src : GPR)
  /-- `cmpxchg %src, dst`: compares the accumulator (`%al/%ax/%eax/%rax`) with `dst` -/
  | cmpxchg (w : Width) (dst : Opnd) (src : GPR)
  | mfence
  | lfence
  | sfence
  | pause
  | cpuid
  | rdtsc
  | hlt
  | int3
  | bswap (w : Width) (r : GPR)
  | bsf (w : Width) (dst : GPR) (src : Opnd)
  | bsr (w : Width) (dst : GPR) (src : Opnd)
  | popcnt (w : Width) (dst : GPR) (src : Opnd)
  /-- Pseudo-instruction (no encoding): the following inline-asm body reads these physical
      registers (register allocation keeps them live up to here). -/
  | asmUses (gprs : List Reg) (xmms : List Nat)
  /-- Pseudo-instruction (no encoding): the preceding inline-asm body wrote / clobbered these
      physical registers. -/
  | asmDefs (gprs : List Reg) (xmms : List Nat)
  /-- Pseudo-instruction (no encoding): DWARF line-table row for the following instructions,
      printed as `.loc file line col` (CG emits it for `IR.Inst.dbgLoc` with `-g`). -/
  | dbgLoc (file : Nat) (line : Nat) (col : Nat)
  /-- Pseudo-instruction (no encoding, phase 2 DBG1): call-frame-information directive (`.cfi_*`),
      emitted by the code generator with `-g`; the assembler records it for `.debug_frame`. -/
  | cfi (d : Cfi)
  /-- 8-bit instruction touching a legacy high-byte register (%ah/%ch/%dh/%bh). -/
  | hi8 (op : Hi8Instr)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive SectionKind where
  | text | data | rodata | bss
  /-- phase 2: thread-local data / bss (SHF_TLS) and constructor / destructor pointer arrays -/
  | tdata | tbss | initArray | finiArray
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

def SectionKind.name : SectionKind → String
  | .text => ".text" | .data => ".data" | .rodata => ".rodata" | .bss => ".bss"
  | .tdata => ".tdata" | .tbss => ".tbss" | .initArray => ".init_array" | .finiArray => ".fini_array"

inductive SymType where
  | func | object | notype
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- Assembly program item (one line of a `.s` file). -/
inductive AsmItem where
  | instr (i : Instr)
  | label (name : String)
  | section (s : SectionKind)
  | globl (name : String)
  | weak (name : String)
  | symType (name : String) (t : SymType)
  | symSize (name : String) (size : Nat)
  /-- `.balign n` (byte alignment) -/
  | align (n : Nat)
  | data (d : DataItem)
  -- Phase 2 (docs/PHASE2.md §x86 additions).
  /-- `.section name, "flags", @type` (flags e.g. `"ax"`, `"aw"`, `"awT"`, `""`; type `progbits`/`nobits`) -/
  | sectionNamed (name : String) (flags : String) (type : String)
  /-- `.file n "name"` (DWARF file table entry) -/
  | file (n : Nat) (name : String)
  /-- `.loc file line col` (DWARF line-table row for the following instructions) -/
  | loc (file : Nat) (line : Nat) (col : Nat)
  /-- `.set name, target` (symbol alias, used by `__attribute__((alias))`) -/
  | setSym (name : String) (target : String)
  /-- `.local name` -/
  | localSym (name : String)
  -- L3-DBG2 (ELEC-500 MAN110; C23/Core/Debug.lean). Emitted only with `-g`; no bytes in any
  -- allocated section — the assembler turns them into `.debug_info` / `.debug_abbrev` entries.
  /-- a type record named `key` -/
  | dbgType (key : C23.Debug.TypeKey) (t : C23.Debug.DType)
  /-- a variable or formal parameter -/
  | dbgVar (v : C23.Debug.Var)
  /-- the type of function symbol `sym` (`ty` names a `DType.func` record): its subprogram DIE gets
      `DW_AT_type` (return type) and `DW_AT_prototyped` from it -/
  | dbgFunc (sym : String) (ty : C23.Debug.TypeKey)
  deriving Repr, BEq, Inhabited

abbrev AsmProgram := Array AsmItem

/-- Is the instruction free of virtual registers and pseudo bases (i.e. encodable)? -/
def Mem.isPhysical (m : Mem) : Bool :=
  (match m.base with
   | .none | .rip => true
   | .reg (.phys _) => true
   | _ => false) &&
  (match m.index with
   | none => true
   | some (.phys r, s) => r != .rsp && (s == 1 || s == 2 || s == 4 || s == 8)
   | some (.virt _, _) => false)

def Opnd.isPhysical : Opnd → Bool
  | .reg (.phys _) => true
  | .xmm (.phys n) => n < 16
  | .imm _ => true
  | .mem m => m.isPhysical
  | _ => false

end C23.X86
