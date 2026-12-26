/-
  C23.Core.Debug — LOCKED contract (Leader-owned; ELEC-500 MAN110, L3-DBG2): DWARF records for
  variables, formal parameters and their types, carried from code generation (`AsmItem.dbgType` /
  `.dbgVar` / `.dbgFunc`, C23/Core/X86.lean) to the assembler's DWARF writer (C23/Asm/Dwarf.lean).

  * A type is named by a `TypeKey`, a string unique within the translation unit, e.g. `"int"`,
    `"*int"`, `"struct S#3"`. Every record with the same key must be identical; the DWARF writer
    emits one DIE per key and resolves references by key. `none` stands for `void`. Records may
    appear anywhere in the program (also inside a function), before or after their first use.
  * Producers (code generation) emit a record for every key they reference; the writer reports a
    reference to an unknown key as an error instead of dropping it.
  * Variable locations describe the object's address (DWARF 4 location expressions): a frame slot is
    `breg r off` (`DW_OP_breg<r> off`, valid inside the function body after the prologue), static
    storage is `addr sym` (`DW_OP_addr`, relocated), thread-local storage is `tls sym`
    (`DW_OP_const8u <sym@DTPOFF>` + `DW_OP_GNU_push_tls_address`, the form GCC emits for the
    executable TLS model), and `none` means no location (e.g. promoted to a register by -O1 or -O2 —
    consumers then show "optimized out").
-/
import C23.Core.Basic

namespace C23.Debug

/-- Key of a type record (unique per translation unit). -/
abbrev TypeKey := String

/-- A struct/union member. `bitSize = 0`: not a bit-field. For a bit-field, `offset` is the byte
    offset of its storage unit and `bitOffset` the bit offset inside the object counted from bit 0 of
    the containing struct (DWARF 4 `DW_AT_data_bit_offset`, i.e. `8 * offset + bit position`). -/
structure Member where
  name : String
  ty : TypeKey
  offset : Nat
  bitSize : Nat := 0
  bitOffset : Nat := 0
  deriving Repr, BEq, Inhabited

/-- DW_TAG values used by `DType.qualified`. -/
def tagConst : Nat := 0x26
def tagVolatile : Nat := 0x35
def tagRestrict : Nat := 0x37
def tagAtomic : Nat := 0x47

/-- A DWARF type. -/
inductive DType where
  /-- `DW_TAG_base_type`: `encoding` is a `DW_ATE_*` code (2 boolean, 3 complex_float, 4 float,
      5 signed, 6 signed_char, 7 unsigned, 8 unsigned_char, 0x0f decimal_float). -/
  | base (name : String) (size : Nat) (encoding : Nat)
  /-- `DW_TAG_pointer_type` (size 8). -/
  | pointer (to : Option TypeKey)
  /-- `DW_TAG_const_type` / `volatile_type` / `restrict_type` / `atomic_type` (`tag` = one of the
      `tag*` constants above). -/
  | qualified (tag : Nat) (to : Option TypeKey)
  /-- `DW_TAG_typedef`. -/
  | typedef (name : String) (to : Option TypeKey)
  /-- `DW_TAG_structure_type` / `union_type`; an incomplete type has `complete = false`
      (`DW_AT_declaration`) and no members. -/
  | struct (isUnion : Bool) (name : Option String) (size : Nat) (complete : Bool) (members : List Member)
  /-- `DW_TAG_array_type` with one `DW_TAG_subrange_type`; `count = none`: unknown bound
      (`T[]`, flexible array member). Multi-dimensional arrays are arrays of arrays. -/
  | array (elem : TypeKey) (count : Option Nat)
  /-- `DW_TAG_enumeration_type` with its `DW_TAG_enumerator`s. -/
  | enum (name : Option String) (size : Nat) (underlying : Option TypeKey) (values : List (String × Int))
  /-- `DW_TAG_subroutine_type` (for pointers to functions). -/
  | func (ret : Option TypeKey) (params : List TypeKey) (variadic : Bool) (prototyped : Bool)
  deriving Repr, BEq, Inhabited

/-- Location of a variable (see the module comment). `dwarfReg`: DWARF register number
    (rax 0, rdx 1, rcx 2, rbx 3, rsi 4, rdi 5, rbp 6, rsp 7, r8–r15 8–15). -/
inductive Loc where
  | none
  | breg (dwarfReg : Nat) (off : Int)
  | addr (sym : String)
  | tls (sym : String)
  deriving Repr, BEq, Inhabited

/-- A variable (`DW_TAG_variable`) or formal parameter (`DW_TAG_formal_parameter`). `func = some f`:
    child of the subprogram of function symbol `f`; `none`: child of the compile unit. -/
structure Var where
  name : String
  ty : TypeKey
  loc : Loc
  line : Nat := 0
  func : Option String := none
  isParam : Bool := false
  /-- `DW_AT_external` (file-scope object with external linkage) -/
  external : Bool := false
  deriving Repr, BEq, Inhabited

end C23.Debug
