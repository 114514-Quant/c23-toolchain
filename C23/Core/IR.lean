/-
  C23.Core.IR — LOCKED CORE CONTRACT.
  Target-independent intermediate representation: functions of basic blocks over virtual registers
  (not SSA: a vreg may be assigned more than once). Memory is byte addressed; pointers are `i64`.

  Semantics (implemented by `IR.Interp`, the executable reference semantics):
  * Integer ops are two's complement modulo 2^width of the instruction type (`BitVec` semantics).
    `sdiv/srem` truncate toward zero; division by zero and `INT_MIN / -1` are undefined (interp: error).
    Shift counts ≥ width are undefined (interp: error).
  * `cmp` produces an `i32` 0/1. Float compares: `foeq/folt/fole/fogt/foge` are ordered (false on NaN),
    `fune` is unordered-or-not-equal (true on NaN) — exactly C's `==,<,<=,>,>=` and `!=`.
  * `conv`: sext/zext/trunc between integer widths; fpext/fptrunc between float formats;
    fptosi/fptoui truncate toward zero; sitofp/uitofp round to nearest-even; bitcast reinterprets bits.
  * `f80` is the x87 80-bit extended format stored in 16 bytes.
-/
import C23.Core.Basic
import C23.Core.Types

namespace C23.IR

set_option maxHeartbeats 4000000

inductive Ty where
  | i8 | i16 | i32 | i64 | f32 | f64 | f80
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

def Ty.size : Ty → Nat
  | .i8 => 1 | .i16 => 2 | .i32 => 4 | .i64 => 8 | .f32 => 4 | .f64 => 8 | .f80 => 16

def Ty.bits : Ty → Nat
  | .i8 => 8 | .i16 => 16 | .i32 => 32 | .i64 => 64 | .f32 => 32 | .f64 => 64 | .f80 => 80

def Ty.isFloat : Ty → Bool
  | .f32 | .f64 | .f80 => true
  | _ => false

def Ty.isInt (t : Ty) : Bool := !t.isFloat

abbrev VReg := Nat
abbrev Label := Nat

inductive Val where
  | reg (r : VReg)
  /-- Integer immediate, interpreted modulo 2^width of the using instruction's type. -/
  | imm (v : Int)
  /-- Floating immediate: raw bits of the using instruction's float type. -/
  | fimm (bits : Nat)
  /-- Address of a global symbol plus addend. -/
  | global (sym : String) (addend : Int)
  /-- Address of stack slot `s` of the current function plus addend. -/
  | slot (s : Nat) (addend : Int)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive BinOp where
  | add | sub | mul | sdiv | udiv | srem | urem | and | or | xor | shl | lshr | ashr
  | fadd | fsub | fmul | fdiv
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive UnOp where
  | neg | not | fneg
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive CmpOp where
  | eq | ne | slt | sle | sgt | sge | ult | ule | ugt | uge
  | foeq | fune | folt | fole | fogt | foge
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive ConvOp where
  | sext | zext | trunc | fpext | fptrunc | fptosi | fptoui | sitofp | uitofp | bitcast
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- Layout of an aggregate passed/returned by value: size, alignment and the scalar leaves
    (byte offset, type) in order — enough for System V eightbyte classification. -/
structure AggInfo where
  size : Nat
  align : Nat
  scalars : List (Nat × Ty)
  /-- `long double _Complex` (P3): psABI class COMPLEX_X87 -- passed in memory like any MEMORY-class
      aggregate, but returned in `%st0` (real part) and `%st1` (imaginary part) instead of through a
      hidden sret pointer. `false` for every struct/union, including `struct { long double re, im; }`,
      which has the same size and leaves. -/
  x87Complex : Bool := false
  /-- `_Decimal128` (FIX-P2-MAN99): psABI class SSE+SSEUP -- the whole 16-byte value travels in ONE
      XMM register (argument and return), unlike `struct { double a, b; }` (two SSE eightbytes, two
      registers). `false` for every other type. -/
  sse128 : Bool := false
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive Arg where
  | scalar (ty : Ty) (v : Val)
  /-- Aggregate argument passed by value; `addr` points to the source object. -/
  | agg (addr : Val) (info : AggInfo)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive CallRet where
  | none
  | scalar (dst : VReg) (ty : Ty)
  /-- Aggregate result written to memory at `dst`. -/
  | agg (dst : Val) (info : AggInfo)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- Atomic read-modify-write operation (phase 2). -/
inductive AtomicRMWOp where
  | xchg | add | sub | and | or | xor | nand
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- Operand of an inline `asm` block (phase 2, docs/PHASE2.md §Inline asm).
    Register/immediate inputs carry `val`; memory operands (`m`, `=m`, `+m`) carry the object's
    address in `addr`; register outputs name the receiving vreg in `dst`. `+r` outputs carry both
    `dst` and the initial `val`. `ty` is the operand's scalar type. -/
structure AsmOperand where
  constraint : String
  ty : Ty
  name : Option String := none
  dst : Option VReg := none
  val : Option Val := none
  addr : Option Val := none
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- Inline `asm` block: the GNU template (with `%0`, `%[name]`, `%%` …), operands and clobbers. -/
structure AsmBlock where
  template : String
  outputs : List AsmOperand := []
  inputs : List AsmOperand := []
  clobbers : List String := []
  isVolatile : Bool := false
  /-- basic asm (no operands; `%` is not special) -/
  basic : Bool := false
  loc : SrcLoc := {}
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive Inst where
  | bin (dst : VReg) (op : BinOp) (ty : Ty) (a b : Val)
  | un (dst : VReg) (op : UnOp) (ty : Ty) (a : Val)
  /-- `dst : i32` ← 0/1 -/
  | cmp (dst : VReg) (op : CmpOp) (ty : Ty) (a b : Val)
  | conv (dst : VReg) (op : ConvOp) (fromTy toTy : Ty) (a : Val)
  | copy (dst : VReg) (ty : Ty) (a : Val)
  | load (dst : VReg) (ty : Ty) (addr : Val)
  | store (ty : Ty) (addr : Val) (v : Val)
  /-- Copy `size` bytes; regions do not overlap (struct assignment/arguments). -/
  | memcpy (dst src : Val) (size : Nat)
  /-- Set `size` bytes to zero. -/
  | memzero (dst : Val) (size : Nat)
  /-- Call. `fixedArgs` = number of named parameters when `variadic` (the rest are `...` args). -/
  | call (ret : CallRet) (callee : Val) (args : List Arg) (variadic : Bool) (fixedArgs : Nat)
  /-- Dynamic stack allocation (VLA / `__builtin_alloca`): `dst : i64` ← address, size in bytes. -/
  | alloca (dst : VReg) (size : Val) (align : Nat)
  /-- `va_start(ap)`: `ap` = address of a `__va_list_tag`. Only in variadic functions. -/
  | vaStart (ap : Val)
  /-- `dst ← va_arg(ap, ty)` for scalar `ty`. -/
  | vaArg (dst : VReg) (ty : Ty) (ap : Val)
  /-- `va_arg(ap, T)` for aggregate `T`: copy the argument into memory at `dst`. -/
  | vaArgAgg (dst : Val) (info : AggInfo) (ap : Val)
  | vaCopy (dst src : Val)
  | trap
  -- Phase 2 (docs/PHASE2.md). Atomics are sequentially consistent and must not be removed,
  -- merged or reordered with other memory accesses by the optimiser.
  /-- `dst ← *addr` (atomic load) -/
  | atomicLoad (dst : VReg) (ty : Ty) (addr : Val)
  /-- `*addr ← v` (atomic store) -/
  | atomicStore (ty : Ty) (addr : Val) (v : Val)
  /-- `dst ← *addr; *addr ← op(*addr, v)` atomically (`xchg`: `*addr ← v`) -/
  | atomicRMW (dst : VReg) (op : AtomicRMWOp) (ty : Ty) (addr : Val) (v : Val)
  /-- `dst ← *addr; if dst = expected then *addr ← desired` atomically (dst = old value) -/
  | cmpxchg (dst : VReg) (ty : Ty) (addr : Val) (expected desired : Val)
  /-- memory fence (`signalOnly` = compiler barrier only) -/
  | fence (signalOnly : Bool)
  /-- `dst : i64` ← address of thread-local object `sym + addend` (local-exec TLS model) -/
  | tlsAddr (dst : VReg) (sym : String) (addend : Int)
  /-- debug line marker: following instructions belong to source line `loc` (no run-time effect) -/
  | dbgLoc (loc : SrcLoc)
  /-- inline assembly -/
  | asm (a : AsmBlock)
  /-- `dst : i64` ← `__builtin_frame_address(level)` / `__builtin_return_address(level)` -/
  | frameAddr (dst : VReg) (level : Nat)
  | retAddr (dst : VReg) (level : Nat)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive Term where
  /-- Return; the value type is given by the function's `RetKind`. For `RetKind.agg` the value is
      the ADDRESS of the object to return. -/
  | ret (v : Option Val)
  | jmp (l : Label)
  /-- Branch on `c ≠ 0` (c is an `i32`). -/
  | br (c : Val) (t f : Label)
  | switch (v : Val) (ty : Ty) (cases : List (Int × Label)) (dflt : Label)
  | unreachable
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

structure Block where
  label : Label
  insts : Array Inst
  term : Term
  deriving Repr, BEq, Inhabited

structure Slot where
  size : Nat
  align : Nat
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

/-- L3-DBG2 (ELEC-500 MAN110): a named local object or parameter of a function, for `-g`. `slot` is
    the frame slot holding it (`none`: no memory home, e.g. promoted to a register by an optimisation
    pass — every pass that removes or renumbers slots must keep `Func.dbgVars` consistent). The type
    is the C type; `Module.dbgTags` resolves its struct/union/enum tags. -/
structure DbgLocal where
  name : String
  ty : C23.QType
  slot : Option Nat
  isParam : Bool := false
  line : Nat := 0
  /-- ELEC-500 MAN121 (L3-DBG3-TYPEDEF2): typedef name copied from the typed AST (MAN120 fields) for `-g`
      only (DW_TAG_typedef); never affects code generation. From `LocalVar.tyName`. -/
  tyName : Option String := none
  deriving Repr, BEq, Inhabited

inductive Param where
  | scalar (r : VReg) (ty : Ty)
  /-- Aggregate parameter: the callee receives it in its own stack slot `slot`. -/
  | agg (slot : Nat) (info : AggInfo)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive RetKind where
  | void
  | scalar (ty : Ty)
  | agg (info : AggInfo)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

structure Func where
  name : String
  params : List Param
  ret : RetKind
  variadic : Bool := false
  /-- `blocks[0]` is the entry block. Labels are unique. -/
  blocks : Array Block
  slots : Array Slot
  isStatic : Bool := false
  /-- Every vreg used is `< numVRegs`. -/
  numVRegs : Nat
  -- Phase 2 (all optional; docs/PHASE2.md §Attributes, §Debug, §Optimisation).
  isWeak : Bool := false
  sectionName : Option String := none
  /-- function alignment in bytes (0 = default) -/
  alignment : Nat := 0
  isUsed : Bool := false
  isInline : Bool := false
  noinline : Bool := false
  alwaysInline : Bool := false
  isConstructor : Bool := false
  isDestructor : Bool := false
  /-- `constructor(N)` / `destructor(N)` priority (GCC: 0–65535, 0–100 reserved for the implementation);
      `none` = no priority: listed in plain `.init_array` / `.fini_array` after every prioritised entry.
      A prioritised entry goes to `.init_array.NNNNN` / `.fini_array.NNNNN` (5-digit, zero-padded), which
      the linker sorts by priority (ELEC-500 MAN109). -/
  ctorPriority : Option Nat := none
  dtorPriority : Option Nat := none
  /-- source location of the definition (DWARF subprogram) -/
  loc : SrcLoc := {}
  /-- L3-DBG2 (`-g` only): the function's C type, and its named locals/parameters in declaration order -/
  dbgTy : Option C23.QType := none
  dbgVars : Array DbgLocal := #[]
  /-- ELEC-500 MAN121 (L3-DBG3-TYPEDEF2): typedef name copied from the typed AST (MAN120 fields) for `-g`
      only (DW_TAG_typedef); never affects code generation. From `TFunction.retTyName`. -/
  dbgRetTyName : Option String := none
  deriving Repr, BEq, Inhabited

structure Global where
  name : String
  size : Nat
  align : Nat
  /-- `none` → zero-initialised (.bss). -/
  init : Option (List DataItem)
  isStatic : Bool := false
  readOnly : Bool := false
  -- Phase 2 (all optional).
  /-- thread-local storage (`.tdata` / `.tbss`); accessed through `Inst.tlsAddr` -/
  tls : Bool := false
  isWeak : Bool := false
  sectionName : Option String := none
  isUsed : Bool := false
  loc : SrcLoc := {}
  /-- L3-DBG2 (`-g` only): the object's C type (`none` for compiler-generated objects such as string literals) -/
  dbgTy : Option C23.QType := none
  /-- ELEC-500 MAN121 (L3-DBG3-TYPEDEF2): typedef name copied from the typed AST (MAN120 fields) for `-g`
      only (DW_TAG_typedef); never affects code generation. From `TGlobal.tyName`. -/
  dbgTyName : Option String := none
  deriving Repr, BEq, Inhabited

structure Module where
  globals : Array Global
  funcs : Array Func
  /-- Undefined symbols referenced by this module. -/
  externs : List String
  -- Phase 2 (all optional).
  /-- undefined weak references -/
  weakRefs : List String := []
  /-- file-scope basic asm blocks -/
  toplevelAsm : List String := []
  /-- `alias` attributes: (name, target) -/
  aliases : List (String × String) := []
  /-- main source file (debug information) -/
  srcFile : String := ""
  /-- L3-DBG2 (`-g` only): the translation unit's tag table, for the types in `dbgTy` / `dbgVars` -/
  dbgTags : C23.TagTable := #[]
  /-- ELEC-500 MAN121 (L3-DBG3-TYPEDEF2): typedef name copied from the typed AST (MAN120 fields) for `-g`
      only (DW_TAG_typedef); never affects code generation. From `TUnit.typedefs` (filled by `lowerTUWith` under `-g`). -/
  dbgTypedefs : List (String × C23.QType) := []
  /-- ELEC-500 MAN121 (L3-DBG3-TYPEDEF2): typedef name copied from the typed AST (MAN120 fields) for `-g`
      only (DW_TAG_typedef); never affects code generation. From `TUnit.memberTyNames` (filled by `lowerTUWith` under `-g`). -/
  dbgMemberTyNames : List (C23.TagId × List (Option String)) := []
  deriving Repr, BEq, Inhabited

end C23.IR
