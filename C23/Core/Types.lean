/-
  C23.Core.Types — LOCKED CORE CONTRACT.
  C type representation for x86_64 Linux, System V AMD64 ABI, LP64.

  ABI decisions (also in docs/DESIGN.md):
  * `char` is signed. `wchar_t` = int. `char8_t` = unsigned char, `char16_t` = uint_least16_t (unsigned short),
    `char32_t` = uint_least32_t (unsigned int). `size_t` = unsigned long, `ptrdiff_t` = long, `intmax_t` = long.
  * `long double` = x87 80-bit extended, size 16, align 16.
  * `_BitInt(N)`, N <= 64: storage = smallest of 1/2/4/8 bytes holding N bits, alignment = size.
    N > 64 (P3 contract, FIX-P2-MAN36; enabled by task PH2-P3-BITINT-WIDE): x86-64 psABI layout --
    ceil(N/64) 8-byte chunks in little-endian order, alignment 8, passed and returned like a struct of
    `unsigned long` chunks. BITINT_MAXWIDTH (include/limits.h) stays 64 until that task raises it.
  * `T _Complex` (P3 contract, FIX-P2-MAN36; enabled by task PH2-P3-COMPLEX): `CType.complex k` = real part
    then imaginary part, size 2*sizeof(T), alignment of T; passed and returned like `struct { T re, im; }`
    except `long double _Complex` (psABI class COMPLEX_X87, see `IR.AggInfo.x87Complex`).
  * Decimal floating types (U3/D1 contract, FIX-P2-MAN99; enabled by task PH3-DFP-FRONT):
    `CType.decimal k` = `_Decimal32` / `_Decimal64` / `_Decimal128`, IEEE 754-2008 BID encoding exactly as
    GCC x86-64 (libgcc BID), size 4 / 8 / 16, alignment = size. psABI: `_Decimal32` and `_Decimal64` are
    class SSE (one XMM register, like float/double); `_Decimal128` is class SSE+SSEUP (a whole XMM
    register, `IR.AggInfo.sse128`). They are real floating types (§6.2.5p13) but NOT binary: `isFloating`
    stays "standard (binary) real floating", `isDecimal` selects them, `isArithmetic` includes both.
  * `bool` has width 1, size 1.
  * `__builtin_va_list` = `struct __va_list_tag[1]` (tag id 0 in every TagTable).
-/
import C23.Core.Basic

namespace C23

/-- Integer types (§6.2.5). `char` is distinct from `signed char`/`unsigned char` but signed. -/
inductive IntKind where
  | bool
  | char | schar | uchar
  | short | ushort
  | int | uint
  | long | ulong
  | llong | ullong
  | bitInt (signed : Bool) (width : Nat)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

def IntKind.isSigned : IntKind → Bool
  | .bool => false
  | .char => true
  | .schar => true
  | .uchar => false
  | .short => true
  | .ushort => false
  | .int => true
  | .uint => false
  | .long => true
  | .ulong => false
  | .llong => true
  | .ullong => false
  | .bitInt s _ => s

/-- Storage size in bytes. -/
def IntKind.size : IntKind → Nat
  | .bool | .char | .schar | .uchar => 1
  | .short | .ushort => 2
  | .int | .uint => 4
  | .long | .ulong | .llong | .ullong => 8
  | .bitInt _ w => if w ≤ 8 then 1 else if w ≤ 16 then 2 else if w ≤ 32 then 4 else (w + 63) / 64 * 8

/-- Width = number of value bits including the sign bit (§6.2.6.2). `bool` has width 1. -/
def IntKind.width : IntKind → Nat
  | .bool => 1
  | .bitInt _ w => w
  | k => 8 * k.size

/-- phase 2 (BW1, FIX-P2-MAN68): `_BitInt(N)` with N > 64 has no IR scalar type; it is an aggregate of
    `IntKind.limbs` 64-bit chunks (little-endian, alignment 8) lowered through memory and runtime helpers. -/
def IntKind.isWideBitInt : IntKind → Bool
  | .bitInt _ w => w > 64
  | _ => false

/-- Number of 64-bit chunks of a wide `_BitInt` (`ceil(N/64)`); 1 for every other integer kind. -/
def IntKind.limbs (k : IntKind) : Nat := if k.isWideBitInt then (k.width + 63) / 64 else 1

/-- Integer conversion rank (§6.3.1.1) encoded as a number; only comparisons are meaningful.
    standard types: bool 0 < char 80 < short 160 < int 320 < long 640 < long long 641.
    `_BitInt(N)` has rank 10*N - 1: below a standard type of the same width, above narrower ones. -/
def IntKind.rank : IntKind → Nat
  | .bool => 0
  | .char | .schar | .uchar => 80
  | .short | .ushort => 160
  | .int | .uint => 320
  | .long | .ulong => 640
  | .llong | .ullong => 641
  | .bitInt _ w => 10 * w - 1

/-- The corresponding unsigned type (§6.2.5p6). `bool` maps to itself. -/
def IntKind.toUnsigned : IntKind → IntKind
  | .char | .schar => .uchar
  | .short => .ushort
  | .int => .uint
  | .long => .ulong
  | .llong => .ullong
  | .bitInt _ w => .bitInt false w
  | k => k

def IntKind.isBitInt : IntKind → Bool
  | .bitInt _ _ => true
  | _ => false

/-- Minimum and maximum representable values. -/
def IntKind.minVal (k : IntKind) : Int :=
  if k.isSigned then -((2 : Int) ^ (k.width - 1)) else 0

def IntKind.maxVal (k : IntKind) : Int :=
  if k.isSigned then (2 : Int) ^ (k.width - 1) - 1 else (2 : Int) ^ k.width - 1

def IntKind.inRange (k : IntKind) (v : Int) : Bool :=
  decide (k.minVal ≤ v) && decide (v ≤ k.maxVal)

/-- Two's complement wrap of `v` into the range of `k` (the conversion rule for unsigned
    targets §6.3.1.3p2; also the implementation-defined rule we use for signed targets). -/
def IntKind.wrap (k : IntKind) (v : Int) : Int :=
  match k with
  | .bool => if v == 0 then 0 else 1
  | _ =>
    let m : Int := (2 : Int) ^ k.width
    let r := v % m   -- Int.emod: 0 ≤ r < m
    if k.isSigned && r > k.maxVal then r - m else r

inductive FloatKind where
  | float
  | double
  | longDouble
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

def FloatKind.size : FloatKind → Nat
  | .float => 4
  | .double => 8
  | .longDouble => 16

def FloatKind.align : FloatKind → Nat
  | .float => 4
  | .double => 8
  | .longDouble => 16

def FloatKind.rank : FloatKind → Nat
  | .float => 0
  | .double => 1
  | .longDouble => 2

/-- Decimal floating types (§6.2.5p13; FIX-P2-MAN99). -/
inductive DecKind where
  | d32
  | d64
  | d128
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

def DecKind.size : DecKind → Nat
  | .d32 => 4
  | .d64 => 8
  | .d128 => 16

def DecKind.align (k : DecKind) : Nat := k.size

/-- Conversion rank (§6.3.1.8: `_Decimal32` < `_Decimal64` < `_Decimal128`). -/
def DecKind.rank : DecKind → Nat
  | .d32 => 0
  | .d64 => 1
  | .d128 => 2

/-- Precision in decimal digits (`DEC32_MANT_DIG` 7, `DEC64_MANT_DIG` 16, `DEC128_MANT_DIG` 34). -/
def DecKind.prec : DecKind → Nat
  | .d32 => 7
  | .d64 => 16
  | .d128 => 34

/-- IEEE 754-2008 `emax` (96 / 384 / 6144): the largest finite value is
    `(10^prec - 1) * 10^(emax - prec + 1)`. `DECn_MAX_EXP` in `<float.h>` is `emax + 1`. -/
def DecKind.emax : DecKind → Nat
  | .d32 => 96
  | .d64 => 384
  | .d128 => 6144

def DecKind.name : DecKind → String
  | .d32 => "_Decimal32"
  | .d64 => "_Decimal64"
  | .d128 => "_Decimal128"

/-- Type qualifiers. `atomic` is accepted syntactically (`__STDC_NO_ATOMICS__` is defined). -/
structure Quals where
  const : Bool := false
  volatile : Bool := false
  restrict : Bool := false
  atomic : Bool := false
  /-- Optional minimum alignment override from typedef `__attribute__((aligned(N)))` (PH3-L2-TYPEDEF-ALIGN). -/
  align : Option Nat := none
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

def Quals.none : Quals := {}

def Quals.union (a b : Quals) : Quals :=
  { const := a.const || b.const, volatile := a.volatile || b.volatile,
    restrict := a.restrict || b.restrict, atomic := a.atomic || b.atomic,
    align := match a.align, b.align with
      | .some x, .some y => .some (max x y)
      | .some x, .none => .some x
      | .none, .some y => .some y
      | .none, .none => .none }

/-- Qualifier equality ignoring GNU typedef alignment overrides (used by type compatibility). -/
def Quals.cvrEq (a b : Quals) : Bool :=
  a.const == b.const && a.volatile == b.volatile && a.restrict == b.restrict && a.atomic == b.atomic

/-- `a ⊆ b`: every qualifier of `a` is in `b`. -/
def Quals.subset (a b : Quals) : Bool :=
  (!a.const || b.const) && (!a.volatile || b.volatile) && (!a.restrict || b.restrict) && (!a.atomic || b.atomic)

/-- Index into the translation unit's tag table (`TagTable`). -/
abbrev TagId := Nat

/-- Array length. `vla id` refers to a runtime size computed by the typed AST
    (`TAST.VlaSize` registry of the enclosing function). -/
inductive ArrayLen where
  | known (n : Nat)
  | unknown
  | vla (id : Nat)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

mutual
  /-- Unqualified C type. -/
  inductive CType where
    | void
    | int (k : IntKind)
    | float (k : FloatKind)
    /-- `float _Complex`, `double _Complex`, `long double _Complex` (§6.2.5p11; P3). -/
    | complex (k : FloatKind)
    /-- `_Decimal32` / `_Decimal64` / `_Decimal128` (U3/D1, FIX-P2-MAN99). -/
    | decimal (k : DecKind)
    | nullptrT
    | pointer (to : QType)
    | array (elem : QType) (len : ArrayLen)
    /-- `proto = false` only for `T f()` declarations in pre-C23 style; in C23 `T f()` means `T f(void)`,
        so the parser/sema always produce `proto = true`. Kept for diagnostics. -/
    | func (ret : QType) (params : List QType) (variadic : Bool) (proto : Bool)
    | struct (tag : TagId)
    | union (tag : TagId)
    | enum (tag : TagId)
    deriving Repr, BEq, Inhabited

  /-- Qualified type. -/
  inductive QType where
    | mk (ty : CType) (q : Quals)
    deriving Repr, BEq, Inhabited
end

def QType.ty : QType → CType
  | .mk t _ => t

def QType.quals : QType → Quals
  | .mk _ q => q

def QType.unqual (t : QType) : QType := .mk t.ty {}

def QType.withQuals (t : QType) (q : Quals) : QType := .mk t.ty q

def CType.q (t : CType) : QType := .mk t {}

-- Common types
def CType.intT : CType := .int .int
def CType.uintT : CType := .int .uint
def CType.longT : CType := .int .long
def CType.ulongT : CType := .int .ulong
def CType.charT : CType := .int .char
def CType.boolT : CType := .int .bool
def CType.doubleT : CType := .float .double
def CType.sizeT : CType := .int .ulong
def CType.ptrdiffT : CType := .int .long
def CType.wcharT : CType := .int .int
def CType.char16T : CType := .int .ushort
def CType.char32T : CType := .int .uint
def CType.char8T : CType := .int .uchar
def CType.voidPtr : CType := .pointer (CType.void.q)

def CType.isInteger : CType → Bool
  | .int _ => true
  | .enum _ => true
  | _ => false

def CType.isFloating : CType → Bool
  | .float _ => true
  | _ => false

/-- `float/double/long double _Complex` (§6.2.5p11). `isFloating` stays "real floating". -/
def CType.isComplex : CType → Bool
  | .complex _ => true
  | _ => false

/-- Decimal floating types (§6.2.5p13). Real floating, but not covered by `isFloating`, which means
    "standard (binary) real floating" throughout the compiler. -/
def CType.isDecimal : CType → Bool
  | .decimal _ => true
  | _ => false

/-- Arithmetic types (§6.2.5p18): integer, real floating (standard and decimal) and complex types. -/
def CType.isArithmetic (t : CType) : Bool := t.isInteger || t.isFloating || t.isComplex || t.isDecimal

def CType.isPointer : CType → Bool
  | .pointer _ => true
  | _ => false

def CType.isScalar (t : CType) : Bool := t.isArithmetic || t.isPointer || t == .nullptrT

def CType.isFunction : CType → Bool
  | .func .. => true
  | _ => false

def CType.isArray : CType → Bool
  | .array .. => true
  | _ => false

def CType.isVoid : CType → Bool
  | .void => true
  | _ => false

def CType.isRecord : CType → Bool
  | .struct _ | .union _ => true
  | _ => false

/-! ## Tags (struct / union / enum) -/

inductive TagKind where
  | struct
  | union
  | enum
  deriving Repr, BEq, Inhabited, DecidableEq

/-- Bit-field placement within a record. `storageOffset` is the byte offset of the storage unit
    (of the declared type's size) that contains the field; `bitOffset` is the bit position within it. -/
structure BitField where
  width : Nat
  storageOffset : Nat
  bitOffset : Nat
  deriving Repr, BEq, Inhabited, DecidableEq

/-- A struct/union member. `name = none` for unnamed bit-fields and anonymous struct/union members.
    `offset` and `bitField` are filled in by `Sema.Layout`. -/
structure Member where
  name : Option String
  ty : QType
  bitWidth : Option Nat := none
  offset : Nat := 0
  bitField : Option BitField := none
  deriving Repr, BEq, Inhabited

structure TagInfo where
  kind : TagKind
  name : Option String
  /-- Members for struct/union (in declaration order). Empty and `complete = false` for incomplete types. -/
  members : List Member := []
  complete : Bool := false
  size : Nat := 0
  align : Nat := 1
  /-- Flexible array member present (last member is `T[]`). -/
  hasFlexArray : Bool := false
  /-- Enum: underlying integer type (fixed `enum E : T` or chosen by Sema) and enumerators. -/
  enumUnderlying : Option IntKind := none
  enumFixed : Bool := false
  enumerators : List (String × Int) := []
  loc : SrcLoc := {}
  deriving Repr, BEq, Inhabited

/-- Tag table of a translation unit. Entry 0 is always the builtin `struct __va_list_tag`. -/
abbrev TagTable := Array TagInfo

def vaListTagId : TagId := 0

/-- `struct __va_list_tag { unsigned gp_offset; unsigned fp_offset; void *overflow_arg_area; void *reg_save_area; }` -/
def vaListTag : TagInfo :=
  { kind := .struct, name := some "__va_list_tag", complete := true, size := 24, align := 8,
    members := [
      { name := some "gp_offset", ty := CType.uintT.q, offset := 0 },
      { name := some "fp_offset", ty := CType.uintT.q, offset := 4 },
      { name := some "overflow_arg_area", ty := CType.voidPtr.q, offset := 8 },
      { name := some "reg_save_area", ty := CType.voidPtr.q, offset := 16 } ] }

def TagTable.initial : TagTable := #[vaListTag]

/-- `__builtin_va_list` -/
def CType.vaList : CType := .array (CType.struct vaListTagId).q (.known 1)

/-- Size of a complete object type (bytes), `none` for incomplete/function/VLA types.
    Records/enums read the tag table (records must already be laid out by `Sema.Layout`). -/
partial def CType.sizeOf? (tags : TagTable) : CType → Option Nat
  | .void => none
  | .int k => some k.size
  | .float k => some k.size
  | .complex k => some (2 * k.size)
  | .decimal k => some k.size
  | .nullptrT => some 8
  | .pointer _ => some 8
  | .array e (.known n) => (CType.sizeOf? tags e.ty).map (· * n)
  | .array _ _ => none
  | .func .. => none
  | .struct id | .union id =>
    match tags[id]? with
    | some ti => if ti.complete then some ti.size else none
    | none => none
  | .enum id =>
    match tags[id]? with
    | some ti => (ti.enumUnderlying.map IntKind.size)
    | none => none

/-- Alignment requirement (bytes). -/
partial def CType.alignOf? (tags : TagTable) : CType → Option Nat
  | .void => none
  | .int k => some (min k.size 8)
  | .float k => some k.align
  | .complex k => some k.align
  | .decimal k => some k.align
  | .nullptrT => some 8
  | .pointer _ => some 8
  | .array e _ => CType.alignOf? tags e.ty
  | .func .. => none
  | .struct id | .union id =>
    match tags[id]? with
    | some ti => if ti.complete then some ti.align else none
    | none => none
  | .enum id =>
    match tags[id]? with
    | some ti => (ti.enumUnderlying.map IntKind.size)
    | none => none

/-- Alignment requirement (bytes) of a qualified type, respecting typedef `aligned(N)` overrides. -/
partial def QType.alignOf? (tags : TagTable) (qt : QType) : Option Nat :=
  let base := match qt.ty with
    | .array e _ => QType.alignOf? tags e
    | t => t.alignOf? tags
  base.map fun a => max a (qt.quals.align.getD 0)

/-! ## Arithmetic types as a flat enumeration (for proofs about conversions) -/

/-- Arithmetic types without tags: used by the usual arithmetic conversions and their proofs. -/
inductive ArithType where
  | int (k : IntKind)
  | float (k : FloatKind)
  deriving Repr, BEq, Inhabited, DecidableEq, Hashable

end C23
