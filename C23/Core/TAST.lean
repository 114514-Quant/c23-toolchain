/-
  C23.Core.TAST — LOCKED CORE CONTRACT.
  Fully typed AST produced by Sema and consumed by IR lowering.

  Invariants Sema MUST establish (lowering relies on them; `IR.Verify`/tests check them):
  * Every expression carries its (qualified) type. Value category is determined by the node:
    lvalues are exactly `var`, `strLit`, `deref`, `member` (of an lvalue base), `compoundLit`.
  * ALL implicit conversions are explicit `cast` nodes: lvalue conversion (`.lvalueToRvalue`),
    array/function decay, integer promotions, usual arithmetic conversions, argument conversions,
    assignment conversions, conversion to `bool` for conditions (`.toBool`).
  * `binary` arithmetic operands already have the node's type (after usual arithmetic conversions);
    shift operands are individually promoted; comparison operands have a common type and the result is `int`.
  * Pointer arithmetic uses `ptrAdd` / `ptrDiff` with the element size (bytes) resolved.
  * Struct member access carries the byte offset (and bit-field placement).
  * `sizeof`/`alignof`/`offsetof`/enumerators/integer constant expressions are folded to `intConst`
    (except `sizeof` of a VLA, which is `vlaSizeof`).
-/
import C23.Core.Types

namespace C23.TAST

set_option maxHeartbeats 4000000

/-- Reference to a variable/function. Locals are numbered per function (index into `TFunction.locals`). -/
inductive SymRef where
  | local (id : Nat)
  | global (name : String)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

inductive CastKind where
  | lvalueToRvalue     -- read the value of an lvalue (drops qualifiers)
  | arrayDecay         -- array lvalue → pointer to first element
  | funcDecay          -- function designator → pointer to function
  | intToInt           -- integer conversions incl. promotions, to/from enum, bool target is `toBool`
  | intToFloat
  | floatToInt
  | floatToFloat
  | intToPtr
  | ptrToInt
  | ptrToPtr           -- pointer conversions (incl. qualification changes, void*)
  | nullToPtr          -- null pointer constant (0, (void*)0, nullptr) → pointer type
  | toBool             -- scalar → bool (compare with 0)
  | toVoid             -- discard value
  | noop               -- same representation (e.g. adding qualifiers, nullptr_t → nullptr_t)
  deriving Repr, BEq, Inhabited, DecidableEq

inductive UnOp where
  | neg | bitNot | logNot
  deriving Repr, BEq, Inhabited, DecidableEq

inductive BinOp where
  | add | sub | mul | div | mod | shl | shr | bitAnd | bitXor | bitOr
  deriving Repr, BEq, Inhabited, DecidableEq

inductive CmpOp where
  | lt | gt | le | ge | eq | ne
  deriving Repr, BEq, Inhabited, DecidableEq

/-- Read-modify-write operation of an atomic fetch builtin (phase 2). -/
inductive AtomicOp where
  | add | sub | and | or | xor | nand
  deriving Repr, BEq, Inhabited, DecidableEq

/-- Compiler builtins callable from C (see docs/DESIGN.md §Builtins). -/
inductive Builtin where
  | vaStart          -- __builtin_va_start(ap [, last])  (C23 form: only `ap` matters)
  | vaEnd            -- __builtin_va_end(ap)
  | vaCopy           -- __builtin_va_copy(dst, src)
  | alloca           -- __builtin_alloca(size)
  | addOverflow      -- __builtin_add_overflow(a, b, resultPtr) → bool  (math result, C23 ckd_add)
  | subOverflow
  | mulOverflow
  | expect           -- __builtin_expect(e, c) → e
  | unreachable      -- __builtin_unreachable()
  | trap             -- __builtin_trap()
  | bswap16 | bswap32 | bswap64
  | clz | ctz | popcount        -- on unsigned int / unsigned long / unsigned long long (by argument type)
  -- Phase 2 atomics (docs/PHASE2.md §Atomics). Sema maps `__atomic_*`, `__c11_atomic_*`, `__sync_*`
  -- and the `<stdatomic.h>` generic functions onto these; memory-order arguments are integer
  -- expressions (`__ATOMIC_RELAXED` = 0 … `__ATOMIC_SEQ_CST` = 5) that lowering may ignore
  -- (every atomic operation is implemented sequentially consistent). `ptr` points to the object.
  /-- `(ptr, order)` → `*ptr` -/
  | atomicLoad
  /-- `(ptr, value, order)` → void -/
  | atomicStore
  /-- `(ptr, value, order)` → previous value -/
  | atomicExchange
  /-- `(ptr, expectedPtr, desired, successOrder, failureOrder)` → `bool`; on failure the current value
      is stored to `*expectedPtr`. -/
  | atomicCmpxchg (weak : Bool)
  /-- `(ptr, value, order)` → previous value (`fetchFirst = true`, `__atomic_fetch_add`) or the new
      value (`false`, `__atomic_add_fetch`). -/
  | atomicFetch (op : AtomicOp) (fetchFirst : Bool)
  /-- `(order)` → void; `signalOnly` = `atomic_signal_fence` (compiler barrier only). -/
  | atomicFence (signalOnly : Bool)
  /-- `(size, ptr)` → `bool` -/
  | atomicIsLockFree
  /-- `(ptr, order)` → `bool` (byte-sized flag) -/
  | atomicTestAndSet
  /-- `(ptr, order)` → void -/
  | atomicClear
  /-- `__builtin_frame_address(level)` / `__builtin_return_address(level)` → `void *` -/
  | frameAddress
  | returnAddress
  /-- GNU bit-parity, find-first-set, and data-cache prefetch builtins (PH3-L2-BUILTINS). -/
  | parity
  | ffs
  | prefetch
  deriving Repr, BEq, Inhabited, DecidableEq

/-- Statement markers (phase 2): no run-time effect. `srcLoc` starts a new source line for the debug
    line table (emitted by Sema before each statement when `LangOpts.debug`); `fallthrough` is the
    `[[fallthrough]];` / `__attribute__((fallthrough));` statement (for `-Wimplicit-fallthrough`). -/
inductive Marker where
  | srcLoc (l : SrcLoc)
  | fallthrough
  deriving Repr, BEq, Inhabited

/-- `format(archetype, fmtIndex, firstArg)` attribute of a declared function (phase 2, -Wformat).
    `archetype` ∈ printf, scanf, strftime, strfmon; indices are 1-based as in GCC. -/
structure FormatAttr where
  func : String
  archetype : String
  fmtIndex : Nat
  firstArg : Nat
  deriving Repr, BEq, Inhabited

/-- Floating constant already rounded to its type: `bits` is the IEEE binary32/binary64 pattern,
    or the 80-bit x87 extended pattern for long double. -/
structure FloatBits where
  kind : FloatKind
  bits : Nat
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

mutual
  inductive TExpr where
    | mk (kind : TExprKind) (ty : QType) (loc : SrcLoc)
    deriving Repr, BEq

  inductive TExprKind where
    /-- Integer constant of the node's integer/enum/bool/pointer(null) type, value in range. -/
    | intConst (v : Int)
    | floatConst (f : FloatBits)
    /-- Decimal floating constant (FIX-P2-MAN99): the IEEE 754-2008 BID bit pattern (`bits < 2^(8*size)`)
        of the node's `CType.decimal k` type, as produced by `C23.Lex.Literal.Decimal`. -/
    | decConst (k : DecKind) (bits : Nat)
    /-- String literal object (lvalue of array type). `sym` is a TU-unique global name
        (see `TUnit.strings`). -/
    | strLit (sym : String)
    /-- Variable or function designator (lvalue). -/
    | var (sym : SymRef)
    | unary (op : UnOp) (e : TExpr)
    | binary (op : BinOp) (a b : TExpr)
    /-- Comparison of operands of a common type; result type `int`. -/
    | cmp (op : CmpOp) (a b : TExpr)
    /-- `p + i` / `p - i` (negate = true): `p` pointer, `i` integer (already converted to `long`),
        `elemSize` in bytes (`none` = VLA element, use `vlaElemSize`). -/
    | ptrAdd (p i : TExpr) (negate : Bool) (elemSize : Option Nat) (vlaElemSize : Option TExpr)
    /-- `p - q` for pointers to the same element type; result `ptrdiff_t`. -/
    | ptrDiff (a b : TExpr) (elemSize : Option Nat) (vlaElemSize : Option TExpr)
    | logAnd (a b : TExpr)
    | logOr (a b : TExpr)
    | cond (c t e : TExpr)
    | comma (a b : TExpr)
    /-- Simple assignment; `rhs` already converted to the unqualified type of `lhs`. -/
    | assign (lhs rhs : TExpr)
    /-- `lhs op= rhs`: compute `(compTy)lhs op rhs` in `compTy` (rhs already converted to `compTy`,
        or to `long` for pointer `+=`/`-=`), then convert back to the type of `lhs`.
        For pointer targets `ptrElemSize` is the element size. -/
    | compoundAssign (op : BinOp) (lhs rhs : TExpr) (compTy : QType) (ptrElemSize : Option Nat)
    /-- `++e`, `--e`, `e++`, `e--` on a modifiable lvalue; `delta` is 1 for arithmetic types or the
        element size for pointers. -/
    | incDec (pre : Bool) (inc : Bool) (e : TExpr) (delta : Nat)
    | cast (kind : CastKind) (e : TExpr)
    | addrOf (e : TExpr)
    | deref (e : TExpr)
    /-- `base.member` where `base` is a struct/union lvalue or rvalue; `offset` in bytes.
        For bit-fields `bitField` gives the placement and the node type is the declared field type. -/
    | member (base : TExpr) (offset : Nat) (bitField : Option BitField)
    /-- Call through a pointer-to-function expression; arguments already converted
        (prototype conversions for fixed params, default argument promotions for `...`). -/
    | call (f : TExpr) (args : List TExpr)
    /-- Compound literal: an unnamed object (`obj`, a local or a TU-level global) initialised by `init`. -/
    | compoundLit (obj : SymRef) (init : TInit)
    /-- `sizeof` applied to a VLA type or expression (runtime value of type `size_t`). -/
    | vlaSizeof (size : TExpr)
    /-- `__builtin_va_arg(ap, T)`; node type is `T`. -/
    | vaArg (ap : TExpr)
    | builtin (b : Builtin) (args : List TExpr)
    /-- Phase 2 (GNU) statement expression: run `body`, then the value is `result` (`none` = void). -/
    | stmtExpr (body : List TStmt) (result : Option TExpr)
    deriving Repr, BEq

  /-- Initializer of an automatic object, flattened to stores at byte offsets.
      If `zeroFill` the whole object is first set to zero. -/
  inductive TInit where
    | mk (zeroFill : Bool) (items : List InitItem)
    deriving Repr, BEq

  inductive InitItem where
    /-- Store scalar/struct value `e` at `offset` (with bit-field placement if any). -/
    | store (offset : Nat) (e : TExpr) (bitField : Option BitField)
    /-- Copy string literal code units (element size `unitSize`) into an array at `offset`,
        `count` units total (zero-padded / truncated per §6.7.10). -/
    | string (offset : Nat) (units : Array Nat) (unitSize : Nat) (count : Nat)
    deriving Repr, BEq

  /-- Phase 2 (GNU extended asm) operand after Sema: `e` is an lvalue for outputs, an rvalue
      (already converted) for inputs. -/
  structure TAsmOperand where
    name : Option String
    constraint : String
    e : TExpr
    deriving Repr, BEq

  /-- Phase 2 (GNU asm statement) after Sema. -/
  structure TAsm where
    template : String
    outputs : List TAsmOperand
    inputs : List TAsmOperand
    clobbers : List String
    labels : List String := []
    isVolatile : Bool := false
    basic : Bool := false
    loc : SrcLoc := {}
    deriving Repr, BEq

  inductive TStmt where
    | expr (e : TExpr)
    /-- Declaration of local `id` with optional initializer (evaluated in order at this point).
        For VLAs the size expression is evaluated here (`LocalVar.vlaSize`). -/
    | declLocal (id : Nat) (init : Option TInit)
    | compound (items : List TStmt)
    | if_ (c : TExpr) (t : TStmt) (e : Option TStmt)
    | while_ (c : TExpr) (body : TStmt)
    | doWhile (body : TStmt) (c : TExpr)
    | for_ (init : Option TStmt) (cond : Option TExpr) (step : Option TExpr) (body : TStmt)
    /-- `switch` on a promoted integer expression. Case values are already converted to its type,
        unique, and listed in `cases`/`hasDefault`; the body contains the matching `case_`/`default_`. -/
    | switch_ (e : TExpr) (body : TStmt) (cases : List Int) (hasDefault : Bool)
    | case_ (v : Int) (s : TStmt)
    | caseRange (lo hi : Int) (s : TStmt)
    | default_ (s : TStmt)
    | break_
    | continue_
    /-- Return; the value is already converted to the function's return type. -/
    | return_ (e : Option TExpr)
    | goto_ (label : String)
    | label (name : String) (s : TStmt)
    | null
    /-- Phase 2 (GNU): asm statement. -/
    | asm (a : TAsm)
    /-- Phase 2: marker without run-time effect (debug line, `[[fallthrough]]`). -/
    | marker (m : Marker)
    deriving Repr, BEq
end

instance : Inhabited TExprKind := ⟨.intConst 0⟩
instance : Inhabited TExpr := ⟨.mk (.intConst 0) default {}⟩
instance : Inhabited TInit := ⟨.mk false []⟩
instance : Inhabited InitItem := ⟨.string 0 #[] 1 0⟩
instance : Inhabited TStmt := ⟨.null⟩

def TExpr.ty : TExpr → QType
  | .mk _ t _ => t

def TExpr.kind : TExpr → TExprKind
  | .mk k _ _ => k

def TExpr.loc : TExpr → SrcLoc
  | .mk _ _ l => l

/-- A local object (parameter, automatic or block-scope static is NOT a local: statics are globals). -/
structure LocalVar where
  name : String
  ty : QType
  align : Nat
  isParam : Bool := false
  /-- VLA: runtime size in bytes is given by this expression evaluated at the declaration. -/
  vlaSize : Option TExpr := none
  loc : SrcLoc := {}
  /-- Phase 2: `[[maybe_unused]]` / `__attribute__((unused))` (no -Wunused-variable, -Wunused-parameter). -/
  maybeUnused : Bool := false
  /-- Phase 2: declared with `register`. -/
  isRegister : Bool := false
  /-- ELEC-500 MAN120 (L3-DBG3-TYPEDEF): typedef name the declaration was written with, when its declared type
      is exactly a typedef name (`my_size s;`); debug information only (DW_AT_type → DW_TAG_typedef), never
      semantics. `none` = not declared through a typedef name (or not recorded). -/
  tyName : Option String := none
  deriving Repr, BEq, Inhabited


structure TFunction where
  name : String
  ty : QType               -- function type
  params : List Nat        -- local ids of the parameters, in order
  locals : Array LocalVar
  body : TStmt
  isStatic : Bool := false
  isInline : Bool := false
  noreturn : Bool := false
  loc : SrcLoc := {}
  -- Phase 2 attributes (docs/PHASE2.md §Attributes; filled by `Sema.Attr`).
  /-- `__attribute__((weak))`: emitted with weak binding. -/
  isWeak : Bool := false
  /-- `__attribute__((section("name")))` -/
  sectionName : Option String := none
  /-- `__attribute__((aligned(N)))` on the function (0 = default) -/
  alignment : Nat := 0
  /-- `__attribute__((used))`: keep even if static and unreferenced -/
  isUsed : Bool := false
  /-- `[[maybe_unused]]` / `__attribute__((unused))` -/
  maybeUnused : Bool := false
  /-- `__attribute__((noinline))` / `((always_inline))` (used by the -O2 inliner) -/
  noinline : Bool := false
  alwaysInline : Bool := false
  /-- `__attribute__((constructor))` / `((destructor))`: listed in `.init_array` / `.fini_array` -/
  isConstructor : Bool := false
  isDestructor : Bool := false
  /-- `constructor(N)` / `destructor(N)` priority (GCC: 0–65535, 0–100 reserved for the implementation);
      `none` = no priority: listed in plain `.init_array` / `.fini_array` after every prioritised entry.
      A prioritised entry goes to `.init_array.NNNNN` / `.fini_array.NNNNN` (5-digit, zero-padded), which
      the linker sorts by priority (ELEC-500 MAN109). -/
  ctorPriority : Option Nat := none
  dtorPriority : Option Nat := none
  /-- ELEC-500 MAN120 (L3-DBG3-TYPEDEF): typedef name the return type was written with, when its declared type
      is exactly a typedef name (`my_size s;`); debug information only (DW_AT_type → DW_TAG_typedef), never
      semantics. `none` = not declared through a typedef name (or not recorded). -/
  retTyName : Option String := none
  deriving Repr, BEq, Inhabited

/-- Static-storage object (file-scope or block-scope static, string literal, compound literal at file scope).
    `init = none` means zero-initialised (.bss). `init = some items` gives the exact bytes/relocations;
    the total size of `items` equals the object size. -/
structure TGlobal where
  name : String
  ty : QType
  align : Nat
  init : Option (List DataItem)
  isStatic : Bool := false      -- internal linkage
  isThreadLocal : Bool := false -- single-threaded implementation: treated like static storage
  readOnly : Bool := false      -- const-qualified without mutable subobjects → .rodata
  loc : SrcLoc := {}
  -- Phase 2 attributes (docs/PHASE2.md §Attributes).
  isWeak : Bool := false
  sectionName : Option String := none
  isUsed : Bool := false
  maybeUnused : Bool := false
  /-- ELEC-500 MAN120 (L3-DBG3-TYPEDEF): typedef name the declaration was written with, when its declared type
      is exactly a typedef name (`my_size s;`); debug information only (DW_AT_type → DW_TAG_typedef), never
      semantics. `none` = not declared through a typedef name (or not recorded). -/
  tyName : Option String := none
  deriving Repr, BEq, Inhabited

structure TUnit where
  tags : TagTable
  globals : List TGlobal
  funcs : List TFunction
  /-- Referenced but not defined external symbols (functions/objects with external linkage). -/
  externs : List String
  -- Phase 2 fields (all optional).
  /-- Declared `__attribute__((weak))` but not defined: undefined weak references (resolve to 0). -/
  weakRefs : List String := []
  /-- File-scope basic `asm("...")` blocks, in source order. -/
  toplevelAsm : List String := []
  /-- `format` attributes of declared functions (for -Wformat). -/
  formats : List FormatAttr := []
  /-- `__attribute__((alias("target")))`: (name, target). -/
  aliases : List (String × String) := []
  /-- Main source file name (for debug information). -/
  srcFile : String := ""
  /-- ELEC-500 MAN120 (L3-DBG3-TYPEDEF): every typedef declared in the TU (file and block scope), in
      declaration order, for `DW_TAG_typedef` DIEs. Debug information only. -/
  typedefs : List (String × QType) := []
  /-- ELEC-500 MAN120 (L3-DBG3-TYPEDEF): per struct/union tag, the typedef name each member was declared
      with (parallel to `TagInfo.members`; `none` = no typedef name). Debug information only. -/
  memberTyNames : List (TagId × List (Option String)) := []
  deriving Repr, BEq, Inhabited

end C23.TAST
