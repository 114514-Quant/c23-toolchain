/-
  C23.Asm.Dwarf — DWARF debug sections built by the assembler (phase 2, ELEC-500; docs/PHASE2.md §8).
  Input: the `.file` / `.loc` rows of the program (collected by `Asm.assemble` with the section
  offset of the next instruction) and the function symbols. Output: `.debug_line` (a DWARF 4
  line-number program, one sequence per section that has rows), `.debug_abbrev` / `.debug_info`
  (one compile unit: producer, language, name, comp_dir, low/high_pc, stmt_list; one
  `DW_TAG_subprogram` per function: name, external, decl_file/decl_line, low_pc/high_pc),
  `.debug_str`, `.debug_aranges` — non-allocated sections whose references to code are
  relocations against the section symbols (`.text` …, `R_X86_64_64`), resolved by the linker
  (PH2-LINK-TLS). DWARF version 4 (accepted by gdb, `readelf --debug-dump`, `objdump --dwarf`).

  The line program uses only explicit standard opcodes (`DW_LNS_advance_pc`, `advance_line`,
  `set_file`, `set_column`, `copy`) plus the extended `DW_LNE_set_address` / `end_sequence`,
  which keeps the encoder simple and decodable by every consumer.
-/
import C23.Core.Obj
import C23.Core.X86

namespace C23.Asm
open C23.Obj C23.X86

/-- One row of the line table: the instruction at `offset` of section `sec` (0 = `.text`) starts
    source position `file:line:col` (`file` = number of a `.file` entry). -/
structure LineRow where
  sec : Nat
  offset : Nat
  file : Nat
  line : Nat
  col : Nat
  deriving Repr, BEq, Inhabited

/-- One `.cfi_*` directive recorded by the assembler: the section index, the offset of the
    instruction that follows it (i.e. the address the directive's state change takes effect at)
    and the directive itself. -/
structure CfiRow where
  sec : Nat
  offset : Nat
  op : Cfi
  deriving Repr, BEq, Inhabited

structure DebugInput where
  /-- `.file n "name"` entries -/
  files : Array (Nat × String) := #[]
  rows : Array LineRow := #[]
  /-- function symbols: (name, section index, start offset, size) -/
  funcs : Array (String × Nat × Nat × Nat) := #[]
  /-- size of `.text` -/
  textSize : Nat := 0
  /-- phase 2 (DBG1): `.cfi_*` rows collected by the assembler, in program order
      (section index, offset of the following instruction, directive). -/
  cfis : Array CfiRow := #[]
  /-- L3-DBG2 (MAN110): type records (`AsmItem.dbgType`), in program order; one DIE per
      `TypeKey`, first occurrence wins. -/
  dbgTypes : Array (Debug.TypeKey × Debug.DType) := #[]
  /-- variable / formal-parameter records (`AsmItem.dbgVar`) -/
  dbgVars : Array Debug.Var := #[]
  /-- L3-DBG3-LINE: for each `dbgVar` record, the `.file` number in force where it was
      emitted (parallel to `dbgVars`; the DIEs' `DW_AT_decl_file`). -/
  varFiles : Array Nat := #[]
  /-- function-type records (`AsmItem.dbgFunc`): subprogram symbol → its `DType.func` key -/
  dbgFuncs : Array (String × Debug.TypeKey) := #[]
  deriving Repr, BEq

/-! ## Constants -/

/-- DWARF version emitted by this toolchain. -/
def dwarfVersion : Nat := 4

/-- `DW_LANG_C11` (the compile unit's language; the contract input carries no `-std=`). -/
def dwLang : Nat := 0x1d

/-- `DW_AT_producer` string. -/
def dwProducer : String := "c23cc (lean-c23) DWARF 4"

/-- Section symbol name used for relocations (assembler section order: text, data, rodata, bss). -/
def secSym (n : Nat) : String :=
  match n with
  | 1 => ".data"
  | 2 => ".rodata"
  | 3 => ".bss"
  | _ => ".text"

/-! ## Byte encoders -/

/-- Unsigned LEB128 encoding. -/
def uleb (n : Nat) : Array UInt8 := go n #[]
where
  go (v : Nat) (acc : Array UInt8) : Array UInt8 :=
    if v < 0x80 then acc.push (UInt8.ofNat v)
    else go (v / 0x80) (acc.push (UInt8.ofNat (v % 0x80 + 0x80)))

/-- Signed LEB128 encoding (floor division, remainder always in [0, 128)). -/
partial def sleb (v : Int) : Array UInt8 := go v #[]
where
  go (x : Int) (acc : Array UInt8) : Array UInt8 :=
    let q := x / 128
    let r := x - 128 * q
    let b := UInt8.ofNat r.toNat
    if (q == 0 && r < 64) || (q == -1 && r ≥ 64) then acc.push b
    else go q (acc.push (UInt8.ofNat (r.toNat + 128)))

/-- A string as its raw bytes (no terminator). -/
def strBytes (s : String) : Array UInt8 :=
  (s.toList.map (fun c => UInt8.ofNat c.toNat)).toArray

private def w16 (v : Nat) : Array UInt8 := (u16 v).toArray
private def w32 (v : Nat) : Array UInt8 := (u32 v).toArray
private def w64 (v : Nat) : Array UInt8 := (u64 v).toArray

/-- A `.debug_str` table: NUL, then each string NUL-terminated; returns the data and the
    offset of every string (index-aligned with `strings`). -/
def buildStrTable (strings : Array String) : Array UInt8 × Array Nat := Id.run do
  let mut data : Array UInt8 := #[0]
  let mut offs : Array Nat := #[]
  for s in strings do
    offs := offs.push data.size
    data := data ++ strBytes s ++ #[0]
  return (data, offs)

/-- A non-allocated debug section. -/
def dbgSection (name : String) (data : Array UInt8) (relocs : Array Obj.Reloc := #[]) : Obj.Section :=
  { name := name, alloc := false, align := 1, data := data, size := data.size, relocs := relocs }

/-! ## `.debug_line` -/

/-- The file table of the line header: one entry per `.file` directive (or a synthetic
    `<unknown>` entry when there is none); the returned function maps a `.file` number to its
    1-based table index. -/
def fileTable (files : Array (Nat × String)) : Array String × (Nat → Nat) :=
  -- L3-DBG3-DIE: `.file 0` carries the compilation directory (the CU's `DW_AT_comp_dir`),
  -- not a source file — keep it out of the line table's file names.
  let src := files.filter (fun p => p.1 != 0)
  let nums : Array Nat := src.map (·.1)
  let idxOf (n : Nat) : Nat := match nums.findIdx? (· == n) with
    | some i => i + 1
    | none => 1
  (src.map (fun (_, s) => if s == "" then "<unknown>" else s), idxOf)

/-- The compilation directory: the name of the `.file 0` entry (default `"."` when the
    front end did not record one). -/
def compDirOf (files : Array (Nat × String)) : String :=
  match files.find? (fun p => p.1 == 0) with
  | some (_, s) => if s == "" then "." else s
  | none => "."

/-- The line-number program (after the header): one sequence per section that has rows,
    `DW_LNE_set_address` (relocated against the section symbol) at each sequence start and
    `DW_LNE_end_sequence` at the section end. -/
def lineProgram (inp : DebugInput) (idxOf : Nat → Nat) : Array UInt8 × Array Obj.Reloc := Id.run do
  let mut p : Array UInt8 := #[]
  let mut rel : Array Obj.Reloc := #[]
  let mut addr : Nat := 0
  let mut line : Nat := 1
  let mut col : Nat := 0
  let mut sec : Nat := 0
  let mut opened : Bool := false
  let mut last : Option (Nat × Nat × Nat × Nat) := none
  let mut curFi : Nat := 1
  for r in inp.rows do
    let fi := idxOf r.file
    if r.sec != sec || !opened then
      if opened then
        -- end the previous sequence at the end of its section
        let endAddr := if sec == 0 then inp.textSize else addr
        if endAddr > addr then p := p ++ #[0x02] ++ uleb (endAddr - addr)
        p := p ++ #[0x00, 0x01, 0x01]          -- DW_LNE_end_sequence
      -- DW_LNE_set_address: extended opcode, length 9, opcode 2, 8-byte address
      let pos : Nat := p.size + 3
      p := p ++ #[0x00, 0x09, 0x02] ++ w64 r.offset
      rel := rel.push { offset := pos, type := .abs64, sym := secSym r.sec, addend := r.offset }
      addr := r.offset; line := 1; col := 0
      sec := r.sec
      opened := true
      last := none
      curFi := 1                    -- registers reset at each sequence start
    if fi != curFi then p := p ++ #[0x04] ++ uleb fi; curFi := fi
    if r.col != col then p := p ++ #[0x05] ++ uleb r.col; col := r.col
    if r.offset > addr then p := p ++ #[0x02] ++ uleb (r.offset - addr); addr := r.offset
    if r.line != line then p := p ++ #[0x03] ++ sleb (r.line - line); line := r.line
    if last != some (r.offset, r.line, r.col, fi) then
      p := p ++ #[0x01]                         -- DW_LNS_copy
      last := some (r.offset, r.line, r.col, fi)
  if opened then
    let endAddr := if sec == 0 then inp.textSize else addr
    if endAddr > addr then p := p ++ #[0x02] ++ uleb (endAddr - addr)
    p := p ++ #[0x00, 0x01, 0x01]                -- DW_LNE_end_sequence
  return (p, rel)

/-- `.debug_line`: DWARF 4 header + program. -/
def buildDebugLine (inp : DebugInput) : Obj.Section := Id.run do
  let (names, idxOf) := fileTable inp.files
  let mut body : Array UInt8 := #[1, 1, 1, 0xFB, 14, 13] ++
    #[1, 1, 1, 1, 1, 0, 0, 0, 1, 0, 0, 1]        -- standard_opcode_lengths 1..12
  body := body ++ #[0]                           -- include_directories terminator
  for nm in names do
    body := body ++ strBytes nm ++ #[0] ++ uleb 0 ++ uleb 0 ++ uleb 0
  body := body ++ #[0]                           -- file_names terminator
  let (prog, rel) := lineProgram inp idxOf
  let hdrLen := body.size
  let unitLen := 2 + 4 + hdrLen + prog.size
  let data := w32 unitLen ++ w16 dwarfVersion ++ w32 hdrLen ++ body ++ prog
  let rel := rel.map (fun r => { r with offset := r.offset + 10 + hdrLen })
  return dbgSection ".debug_line" data rel

/-! ## `.debug_info` / `.debug_abbrev` / `.debug_str` -/

/-- One attribute value of a DIE; the DWARF form follows from the constructor. -/
inductive DVal where
  /-- `DW_FORM_addr` (8 bytes, relocated against a code/data symbol) -/
  | addr (rel : Array Obj.Reloc)
  /-- `DW_FORM_udata` -/
  | udata (n : Nat)
  /-- `DW_FORM_data1` -/
  | data1 (n : Nat)
  /-- `DW_FORM_sdata` -/
  | sdata (v : Int)
  /-- `DW_FORM_strp` (offset into `.debug_str`, relocated) -/
  | strp (off : Nat)
  /-- `DW_FORM_ref4` (unit-relative DIE offset) -/
  | ref4 (off : Nat)
  /-- `DW_FORM_sec_offset` -/
  | secOffset (n : Nat)
  /-- `DW_FORM_exprloc` (a location expression; relocations are relative to the block start) -/
  | exprloc (b : Array UInt8) (rel : Array Obj.Reloc)
  /-- `DW_FORM_flag` -/
  | flag (b : Bool)
  deriving Repr, BEq, Inhabited

/-- The DWARF form code of a `DVal`. -/
def formOf : DVal → Nat
  | .addr _ => 0x01
  | .udata _ => 0x0f
  | .data1 _ => 0x0b
  | .sdata _ => 0x0d
  | .strp _ => 0x0e
  | .ref4 _ => 0x13
  | .secOffset _ => 0x17
  | .exprloc _ _ => 0x18
  | .flag _ => 0x0c

/-- One debugging-information entry: tag, attributes (attr code + value) and children. -/
structure Die where
  /-- DW_TAG code -/
  tag : Nat
  /-- does the DIE have children (a 0 terminator is emitted)? -/
  hasChildren : Bool := false
  /-- attributes, in emission order -/
  attrs : List (Nat × DVal) := []
  /-- child DIEs -/
  children : List Die := []
  deriving Repr, BEq, Inhabited

/-- The abbreviation signature a DIE is emitted with: (tag, has-children, (attr, form) pairs). -/
def dieSig (d : Die) : Nat × Bool × List (Nat × Nat) :=
  (d.tag, d.hasChildren, d.attrs.map (fun p => (p.1, formOf p.2)))

def sigEq (a b : Nat × Bool × List (Nat × Nat)) : Bool :=
  a.1 == b.1 && a.2.1 == b.2.1 && a.2.2 == b.2.2

/-- Abbrev code 1: the compile unit. -/
def cuAbbrevSig : Nat × Bool × List (Nat × Nat) :=
  (0x11, true, [(0x25, 0x0e), (0x13, 0x0f), (0x03, 0x0e), (0x1b, 0x0e),
                (0x11, 0x01), (0x12, 0x0f), (0x10, 0x17)])

/-- Abbrev code 2: the legacy leaf subprogram declaration. -/
def subAbbrevSig : Nat × Bool × List (Nat × Nat) :=
  (0x2e, false, [(0x03, 0x0e), (0x3f, 0x0c), (0x3a, 0x0f), (0x3b, 0x0f),
                 (0x11, 0x01), (0x12, 0x0f)])

/-- The abbreviation codes in use: fixed codes 1 (compile unit) and 2 (the legacy subprogram
    declaration), then dynamic codes from 3 in first-encounter order. -/
structure Abbrevs where
  sigs : List (Nat × Bool × List (Nat × Nat)) := []

/-- The abbrev code of a DIE, registering a new signature when needed. -/
def Abbrevs.codeOf (a : Abbrevs) (d : Die) : Abbrevs × Nat :=
  let s := dieSig d
  if sigEq s cuAbbrevSig then (a, 1)
  else if sigEq s subAbbrevSig then (a, 2)
  else match a.sigs.findIdx? (sigEq s) with
    | some i => (a, i + 3)
    | none => ({ a with sigs := a.sigs ++ [s] }, a.sigs.length + 3)

/-- The abbreviation declaration bytes of one signature. -/
def abbrevDecl (code : Nat) (s : Nat × Bool × List (Nat × Nat)) : Array UInt8 :=
  uleb code ++ uleb s.1 ++ (#[if s.2.1 then 1 else 0] : Array UInt8) ++
    (s.2.2.foldl (fun acc p => acc ++ uleb p.1 ++ uleb p.2) (#[] : Array UInt8)) ++
    (#[0, 0] : Array UInt8)

/-- Encoded size of one attribute value. -/
def dvalSize : DVal → Nat
  | .addr _ => 8
  | .udata n => (uleb n).size
  | .data1 _ => 1
  | .sdata v => (sleb v).size
  | .strp _ => 4
  | .ref4 _ => 4
  | .secOffset _ => 4
  | .exprloc b _ => b.size + (uleb b.size).size
  | .flag _ => 1

/-- Encoded size of one DIE including all its descendants: the space it occupies among
    its siblings (own bytes + children bytes + the children terminator). All
    descendants must already be registered in the abbrev table (see `assignAll`) so
    their codes — and hence their sizes — are known. -/
partial def dieTreeSize (a : Abbrevs) (d : Die) : Nat :=
  let (_, code) := a.codeOf d
  (uleb code).size + d.attrs.foldl (fun acc p => acc + dvalSize p.2) 0 +
    (if d.hasChildren then d.children.foldl (fun acc c => acc + dieTreeSize a c) 1 else 0)

/-- Bytes and relocations of one attribute value at absolute offset `pos`. -/
def emitVal (v : DVal) (pos : Nat) : Array UInt8 × Array Obj.Reloc :=
  match v with
  | .addr rel => (#[0, 0, 0, 0, 0, 0, 0, 0], rel.map (fun r => { r with offset := r.offset + pos }))
  | .flag b => ((#[if b then 1 else 0] : Array UInt8), #[])
  | .data1 n => (#[UInt8.ofNat n], #[])
  | .sdata x => (sleb x, #[])
  | .strp off => (w32 off, #[{ offset := pos, type := .abs32, sym := ".debug_str", addend := off }])
  | .ref4 off => (w32 off, #[])
  | .secOffset n => (w32 n, #[{ offset := pos, type := .abs32, sym := ".debug_line", addend := 0 }])
  | .exprloc b rel =>
      (uleb b.size ++ b, rel.map (fun r => { r with offset := r.offset + pos + (uleb b.size).size }))
  | .udata n => (uleb n, #[])

/-- Worklist entry for the pre-order DIE walk: a DIE to serialize, or the child
    terminator of the DIE that pushed it. -/
inductive WEntry where
  | die (d : Die)
  | term

instance : Inhabited WEntry := ⟨WEntry.term⟩

/-- Serialize one DIE tree (pre-order): abbrev code, attribute values, children. `pos` is the
    absolute section offset of the DIE; the abbrev table is threaded through. Implemented as
    an explicit worklist loop (no recursion). -/
def emitDie (root : Die) (a0 : Abbrevs) (pos : Nat) :
    Array UInt8 × Array Obj.Reloc × Abbrevs := Id.run do
  let mut a := a0
  let mut bytes : Array UInt8 := #[]
  let mut rel : Array Obj.Reloc := #[]
  let mut cur := pos
  let mut stack : List WEntry := [WEntry.die root]
  while !stack.isEmpty do
    let e := stack.head!
    stack := stack.tail
    match e with
    | WEntry.term =>
      bytes := bytes ++ #[0]
      cur := cur + 1
    | WEntry.die d =>
      let (a1, code) := a.codeOf d
      let sig := uleb code
      bytes := bytes ++ sig
      cur := cur + sig.size
      for p in d.attrs do
        let (b, r) := emitVal p.2 cur
        bytes := bytes ++ b
        rel := rel ++ r
        cur := cur + b.size
      a := a1
      if d.hasChildren then
        stack := d.children.map WEntry.die ++ (WEntry.term :: stack)
  return (bytes, rel, a)

/-- Register a DIE and all its descendants in the abbrev table (so their codes — and hence
    their sizes — are known before layout). -/
partial def assignAll (a : Abbrevs) (d : Die) : Abbrevs :=
  d.children.foldl assignAll (a.codeOf d).1

/-- Replace every `ref4 i` placeholder (the i-th type DIE) with the DIE's unit offset. -/
partial def patchRefs (d : Die) (off : Nat → Nat) : Die :=
  { d with
    attrs := d.attrs.map (fun p =>
      match p.2 with
      | .ref4 i => (p.1, .ref4 (off i))
      | v => (p.1, v)),
    children := d.children.map (fun c => patchRefs c off) }

/-- The type keys a type record references. -/
def refsOf (t : Debug.DType) : List Debug.TypeKey :=
  match t with
  | .base _ _ _ => []
  | .pointer k => k.toList
  | .qualified _ k => k.toList
  | .typedef _ k => k.toList
  | .struct _ _ _ _ ms => ms.map (·.ty)
  | .array e _ => [e]
  | .enum _ _ u _ => u.toList
  | .func r ps _ _ => r.toList ++ ps

/-- The names a type record contributes to `.debug_str`. -/
def strsOf (t : Debug.DType) : List String :=
  match t with
  | .base n _ _ => [n]
  | .typedef n _ => [n]
  | .struct _ n _ _ ms => (n.toList ++ ms.map (·.name)).filter (· != "")
  | .enum n _ _ vs => n.toList ++ vs.map (·.1)
  | _ => []

/-- The DIE of one type record. Type references are `ref4 i` placeholders (the i-th type DIE),
    patched once the type DIE offsets are known. `self` is the record's own key (a VLA array
    record looks up its artificial length variable through it); `cntOf` yields the location
    expression of a VLA's runtime element count. -/
def typeDie (self : Debug.TypeKey) (t : Debug.DType) (idxOf : Debug.TypeKey → Nat)
    (strOf : String → Nat)
    (cntOf : Debug.TypeKey → Option (Array UInt8 × Array Obj.Reloc) := fun _ => none) : Die :=
  match t with
  | .base name size enc =>
    { tag := 0x24, attrs := [(0x03, .strp (strOf name)), (0x0b, .udata size), (0x3e, .udata enc)] }
  | .pointer to =>
    { tag := 0x0f, attrs := (0x0b, .udata 8) :: (match to with
        | some k => [(0x49, .ref4 (idxOf k))]
        | none => []) }
  | .qualified q to =>
    { tag := q, attrs := match to with
        | some k => [(0x49, .ref4 (idxOf k))]
        | none => [] }
  | .typedef name to =>
    { tag := 0x16, attrs := [(0x03, .strp (strOf name))] ++ (match to with
        | some k => [(0x49, .ref4 (idxOf k))]
        | none => []) }
  | .struct isUnion name size complete members =>
    if complete then
      { tag := if isUnion then 0x17 else 0x13, hasChildren := true,
        attrs := [(0x0b, .udata size)] ++ (match name with
          | some n => [(0x03, .strp (strOf n))]
          | none => []),
        children := members.map (fun m =>
          { tag := 0x0d,
            attrs := (if m.name.isEmpty then [] else [(0x03, .strp (strOf m.name))]) ++
              (0x49, .ref4 (idxOf m.ty)) ::
              (if m.bitSize > 0 then
                -- DWARF 4 `DW_AT_data_bit_offset` (0x6b): bits from bit 0 of the struct,
                -- exactly the `Member.bitOffset` contract (Core/Debug.lean)
                [(0x6b, .udata m.bitOffset), (0x0d, .udata m.bitSize)]
              else [(0x38, .exprloc (#[0x23] ++ uleb m.offset) #[])]) }) }
    else
      { tag := if isUnion then 0x17 else 0x13,
        attrs := [(0x3c, .flag true)] ++ (match name with
          | some n => [(0x03, .strp (strOf n))]
          | none => []) }
  | .array elem count =>
    { tag := 0x01, hasChildren := true,
      attrs := [(0x49, .ref4 (idxOf elem))],
      children := [{ tag := 0x21, attrs :=
        (match count with
          | some n => [(0x2f, .udata (n - 1))]
          | none =>
            -- L3-DBG: a VLA's runtime length — `DW_AT_count` as a DWARF expression
            -- that loads the artificial length variable's frame slot (gcc's scheme:
            -- the variable is spilled at the declaration).
            (match cntOf self with
              | some (b, rel) => [(0x37, .exprloc (b ++ #[0x06]) rel)]
              | none => [])) }] }
  | .enum name size underlying values =>
    { tag := 0x04, hasChildren := true,
      attrs := (match name with
        | some n => [(0x03, .strp (strOf n))]
        | none => []) ++ [(0x0b, .udata size)] ++
        (match underlying with
          | some k => [(0x49, .ref4 (idxOf k))]
          | none => []),
      children := values.map (fun p =>
        { tag := 0x28, attrs := [(0x03, .strp (strOf p.1)), (0x1c, .sdata p.2)] }) }
  | .func ret params variadic prototyped =>
    { tag := 0x15, hasChildren := true,
      attrs := (match ret with
        | some k => [(0x49, .ref4 (idxOf k)), (0x27, .flag prototyped)]
        | none => [(0x27, .flag prototyped)]),
      children := (params.map (fun p =>
        { tag := 0x05, attrs := [(0x49, .ref4 (idxOf p))]})) ++
        (if variadic then [{ tag := 0x18 }] else []) }

/-- The location expression of a variable location: bytes + relocations (offsets relative to
    the expression start). -/
def locExpr (l : Debug.Loc) : Array UInt8 × Array Obj.Reloc :=
  match l with
  | .none => (#[], #[])
  | .addr sym =>
    (#[0x03] ++ w64 0,
     #[{ offset := 1, type := .abs64, sym := sym, addend := 0 }])
  | .tls sym =>
    (#[0x0e] ++ w64 0 ++ #[0xe0],
     #[{ offset := 1, type := .dtpoff64, sym := sym, addend := 0 }])
  | .breg r off => (#[UInt8.ofNat (0x70 + r)] ++ sleb off, #[])

/-- The DIE of a variable (`AsmItem.dbgVar`). `isParam` selects `DW_TAG_formal_parameter`.
    `declFile` is the variable's `DW_AT_decl_file` (1-based `.file` table index). `derefArr`:
    the variable's type is an array record with an unknown bound whose frame slot holds the
    array's *address* (a VLA) — the location expression loads the pointer, so one
    `DW_OP_deref` is appended. -/
def varDie (v : Debug.Var) (idxOf : Debug.TypeKey → Nat) (strOf : String → Nat)
    (declFile : Nat := 1) (derefArr : Bool := false) : Die :=
  let (b, rel) := locExpr v.loc
  let b := match v.loc with
    | .breg _ _ => if derefArr then b ++ #[0x06] else b   -- ++ DW_OP_deref
    | _ => b
  { tag := if v.isParam then 0x05 else 0x34,
    attrs := [(0x03, .strp (strOf v.name)), (0x3a, .udata declFile), (0x3b, .udata v.line),
      (0x49, .ref4 (idxOf v.ty))] ++
      (match v.loc with
        | .none => []
        | _ => [(0x02, .exprloc b rel)]) ++
      (if v.name.startsWith "__vla_count" then [(0x34, .flag true)] else []) ++
      (if v.external then [(0x3f, .flag true)] else []) }

/-- The first type key referenced anywhere in the input that has no type record, or a
    `dbgFunc` key that is not a `func` record (`none` = all references resolve). -/
def unknownKey (tt : Array (Debug.TypeKey × Debug.DType)) (inp : DebugInput) :
    Option Debug.TypeKey :=
  let known (k : Debug.TypeKey) : Bool := tt.any (fun q => q.1 == k)
  if let some (_, t) := inp.dbgTypes.find? (fun p => !(refsOf p.2).all known) then
    (refsOf t).find? (fun k => !known k)
  else if let some v := inp.dbgVars.find? (fun v => !known v.ty) then
    some v.ty
  else if let some (_, k) := inp.dbgFuncs.find? (fun p => !known p.2) then
    some k
  else none

/-- `.debug_info` (one compile unit), `.debug_abbrev` and `.debug_str`. The CU's children are,
    in order: one type DIE per type record (the type table), one subprogram DIE per function
    symbol (with the function's parameters/locals nested), then the CU-level variables — so a
    type's unit offset depends only on the type table. Type references are `DW_FORM_ref4`
    unit offsets. -/
def buildDebugInfo (inp : DebugInput) (cuName : String) :
    CResult (Obj.Section × Obj.Section × Obj.Section) := do
  -- L3-DBG3-DIE: the compilation directory (`.file 0`) and the `.file`-number → 1-based
  -- table-index map (shared with the line table)
  let compDir := compDirOf inp.files
  let (_, fileIdx) := fileTable inp.files
  -- the type table: one record per key, first occurrence wins
  let tt : Array (Debug.TypeKey × Debug.DType) :=
    inp.dbgTypes.foldl (fun acc p =>
      if acc.any (fun q => q.1 == p.1) then acc else acc.push p) #[]
  if let some k := unknownKey tt inp then
    fail s!"unknown debug type key: {k}"
  let idxOf (k : Debug.TypeKey) : Nat := (tt.findIdx? (fun q => q.1 == k)).getD 0
  -- the string table: the fixed strings first (so existing offsets stay stable), then the
  -- record strings, deduplicated
  let strs : Array String :=
    (inp.dbgTypes.toList.flatMap (fun p => strsOf p.2) ++
      inp.dbgVars.toList.map (·.name)).foldl
      (fun acc s => if acc.contains s then acc else acc.push s)
      (#[dwProducer, cuName, compDir] ++ inp.funcs.map (·.1))
  let (strData, strOffs) := buildStrTable strs
  let strOf (s : String) : Nat := strOffs.getD (strs.findIdx? (· == s) |>.getD 0) 0
  -- L3-DBG3-DIE: a VLA array record's runtime element count — the location expression of
  -- the artificial `__vla_count` variable spilled at the declaration (its type IS the
  -- array's key), with one `DW_AT_count` byte appended (the expression loads the count).
  let vlaCnt (k : Debug.TypeKey) : Option (Array UInt8 × Array Obj.Reloc) :=
    match inp.dbgVars.find? (fun v => v.name.startsWith "__vla_count" && v.ty == k) with
    | some v =>
      let (b, rel) := locExpr v.loc
      if b.isEmpty then none else some (b, rel)
    | none => none
  -- a variable/parameter whose type is a VLA array record: its frame slot holds the
  -- array's address, so its location expression needs the indirection
  let vlaKeys : List Debug.TypeKey :=
    tt.toList.filter (fun q => match q.2 with | .array _ c => c.isNone | _ => false)
      |>.map (fun q => q.1)
  let isVlaArr (k : Debug.TypeKey) : Bool := vlaKeys.contains k
  -- the type DIEs, in table order
  let tDies : Array Die := tt.map (fun p => typeDie p.1 p.2 idxOf strOf vlaCnt)
  let aTypes : Abbrevs := tDies.toList.foldl assignAll {}
  -- the CU DIE (children attached below, once the type offsets are known)
  let cu0 : Die :=
    { tag := 0x11, hasChildren := true,
      attrs := [(0x25, .strp (strOf dwProducer)), (0x13, .udata dwLang),
        (0x03, .strp (strOf cuName)), (0x1b, .strp (strOf compDir)),
        (0x11, .addr #[{ offset := 0, type := .abs64, sym := ".text", addend := 0 }]),
        (0x12, .udata inp.textSize), (0x10, .secOffset 0)] }
  let offs : Array Nat := Id.run do
    let mut os : Array Nat := #[]
    -- CU header (4+2+4+1) plus the CU DIE's own header+attributes; the CU's children
    -- terminator comes after the children, so it does not precede the first type DIE
    let cuHdr := (uleb 1).size + cu0.attrs.foldl (fun acc p => acc + dvalSize p.2) 0
    let mut cur := 11 + cuHdr
    for i in [0:tDies.size] do
      os := os.push cur
      cur := cur + dieTreeSize aTypes tDies[i]!
    return os
  -- subprogram DIEs: one per function symbol, with the function's variables nested.
  -- L3-DBG3-LINE: `DW_AT_decl_file` comes from the function's entry row (the first line row
  -- at or after its start — the `.dbgLoc entryFile entryLine` the frame emits); a variable's
  -- is its owning function's file (locals carry no file of their own), or the file in force
  -- where a CU-level record was emitted.
  let entryRowOf (fsec start : Nat) : Option LineRow :=
    inp.rows.find? (fun r => r.sec == fsec && r.offset >= start)
  let declFileOf (name : String) : Nat :=
    match inp.funcs.find? (fun g => g.1 == name) with
    | some (_, fsec, start, _) =>
      match entryRowOf fsec start with
      | some r => fileIdx r.file
      | none => 1
    | none => 1
  let varDies : Array (Debug.Var × Die) :=
    (inp.dbgVars.toList.zip (List.range inp.dbgVars.size)).map
      (fun (p : Debug.Var × Nat) =>
        (p.1, varDie p.1 idxOf strOf
          (match p.1.func with
            | some f => declFileOf f
            | none => fileIdx (inp.varFiles.getD p.2 1))
          -- a VLA variable's frame slot holds the array's address, not the array itself
          (isVlaArr p.1.ty && !p.1.name.startsWith "__vla_count"))) |>.toArray
  let varsOf (name : String) : List Die :=
    (varDies.toList.filter (fun p => p.1.func == some name)).map (·.2)
  let subOf (fu : String × Nat × Nat × Nat) : Die :=
    let (name, fsec, start, size) := fu
    let declPos : Nat × Nat :=
      match entryRowOf fsec start with
      | some r => (fileIdx r.file, r.line)
      | none => (1, 0)
    let extra : List (Nat × DVal) :=
      match inp.dbgFuncs.find? (fun p => p.1 == name) with
      | some (_, k) =>
        match tt.find? (fun q => q.1 == k) with
        | some (_, .func ret _ _ prototyped) =>
          (0x27, .flag prototyped) :: (match ret with
            | some r => [(0x49, .ref4 (idxOf r))]
            | none => [])
        | _ => []
      | none => []
    -- L3-DBG3-DIE (O1): internal-linkage (static) functions are not `DW_AT_external` —
    -- the front end marks them with a `.static:`-prefixed `dbgFunc` symbol name.
    let staticFns : List String :=
      (inp.dbgFuncs.toList.filter (fun p => p.1.startsWith ".static:")).map (fun p => p.1.drop 8)
    { tag := 0x2e, attrs := [(0x03, .strp (strOf name))] ++
        (if staticFns.contains name then [] else [(0x3f, .flag true)]) ++
        [(0x3a, .udata declPos.1),
        (0x3b, .udata declPos.2),
        (0x11, .addr #[{ offset := 0, type := .abs64, sym := secSym fsec, addend := start }]),
        (0x12, .udata size)] ++ extra,
      hasChildren := !(varsOf name).isEmpty, children := varsOf name }
  -- CU-level variables: no owning function, or an owner that is not a known function symbol
  let cuVars : Array Die := (varDies.toList.filter (fun p =>
    match p.1.func with
    | none => true
    | some f => !(inp.funcs.any (fun g => g.1 == f)))).map (·.2) |>.toArray
  let cu : Die := { cu0 with
    children := tDies.toList ++ inp.funcs.toList.map subOf ++ cuVars.toList }
  let cu := patchRefs cu (fun i => offs.getD i 0)
  let (body, rel, aFinal) := emitDie cu {} 0
  let mut ab : Array UInt8 := abbrevDecl 1 cuAbbrevSig ++ abbrevDecl 2 subAbbrevSig
  let mut i : Nat := 0
  for s in aFinal.sigs do
    ab := ab ++ abbrevDecl (i + 3) s
    i := i + 1
  ab := ab ++ (#[0] : Array UInt8)
  let pre : Array UInt8 := w16 dwarfVersion ++ w32 0 ++ #[8]
  let data := w32 (pre.size + body.size) ++ pre ++ body
  return (dbgSection ".debug_info" data
            (rel.map (fun r => { r with offset := r.offset + 4 + pre.size }) ++
              #[{ offset := 6, type := .abs32, sym := ".debug_abbrev", addend := 0 }]),
          dbgSection ".debug_abbrev" ab,
          dbgSection ".debug_str" strData)

/-! ## `.debug_aranges` -/

/-- `.debug_aranges`: one tuple covering `.text`. -/
def buildDebugAranges (inp : DebugInput) : Obj.Section :=
  -- header padded so the first tuple starts at an 8-byte boundary (DWARF 4 §6.1.2)
  let hdr : Array UInt8 := w16 2 ++ w32 0 ++ #[8, 0] ++ #[0, 0, 0, 0]
  let tuples : Array UInt8 :=
    (if inp.textSize > 0 then w64 0 ++ w64 inp.textSize else #[]) ++
    w64 0 ++ w64 0
  let body := hdr ++ tuples
  -- debug_info_offset points at this object's CU: a relocation against `.debug_info`
  -- (each object's contribution starts at offset 0, so the addend is 0)
  { alloc := false, align := 1, data := w32 body.size ++ body, size := 4 + body.size,
    name := ".debug_aranges",
    relocs := #[{ offset := 6, type := .abs32, sym := ".debug_info", addend := 0 }] }

/-! ## `.debug_frame` -/

/-- DWARF register number of a physical register (x86_64 DWARF numbering: rax 0, rdx 1, rcx 2,
    rbx 3, rsi 4, rdi 5, rbp 6, rsp 7, r8–r15 = 8–15; the return address is register 16). -/
def dwarfRegNum : Reg → Nat
  | .rax => 0 | .rdx => 1 | .rcx => 2 | .rbx => 3
  | .rsi => 4 | .rdi => 5 | .rbp => 6 | .rsp => 7
  | r => r.num

/-- The CIE of `.debug_frame`: DWARF 4 32-bit format, augmentation `""`, code alignment 1,
    data alignment −8 (stack slots), return-address register 16, initial instructions
    `DW_CFA_def_cfa %rsp, 8` + `DW_CFA_offset %rip, -8` (an incoming return address sits at
    CFA−8). -/
def frameCieBody : Array UInt8 :=
  w32 0xFFFFFFFF ++ #[1] ++ #[0] ++ uleb 1 ++ sleb (-8) ++ uleb 16 ++
  #[0x0c, 0x07, 0x08, 0x90, 0x01]

/-- The CFA instruction stream of one FDE: an `advance_loc` before every row whose offset
    moved on, then the directive's DWARF encoding (`startproc`/`endproc` have none). -/
def frameOps (rows : Array CfiRow) (start : Nat) : Array UInt8 := Id.run do
  let mut p : Array UInt8 := #[]
  let mut cur : Nat := start
  for r in rows do
    if r.offset > cur then
      let d := r.offset - cur
      p := p ++ (if d < 64 then #[0x40 + UInt8.ofNat d]
        else if d < 256 then #[0x02, UInt8.ofNat d]
        else if d < 65536 then #[0x03] ++ w16 d
        else #[0x04] ++ w32 d)
      cur := r.offset
    p := p ++ match r.op with
      | .defCfa r n => #[0x0c] ++ uleb (dwarfRegNum r) ++ uleb n.toNat
      | .defCfaOffset n => #[0x0e] ++ uleb n.toNat
      | .defCfaRegister r => #[0x0d] ++ uleb (dwarfRegNum r)
      | .offset r n => #[0x80 + UInt8.ofNat (dwarfRegNum r)] ++ uleb ((n / -8).toNat)
      | .restore r => #[0xC0 + UInt8.ofNat (dwarfRegNum r)]
      | .rememberState => #[0x0a]
      | .restoreState => #[0x0b]
      | .startproc | .endproc => #[]
  return p

/-- `.debug_frame`: one CIE, then one FDE per `.cfi_startproc`/`.cfi_endproc` pair (unterminated
    procedures are dropped). The CIE pointer and the FDE's `initial_location` are relocations
    (against `.debug_frame` itself and the code section symbol), resolved by the linker. -/
def buildDebugFrame (rows : Array CfiRow) : Obj.Section := Id.run do
  let mut data : Array UInt8 := w32 frameCieBody.size ++ frameCieBody
  let mut rel : Array Obj.Reloc := #[]
  let mut proc : Option (Nat × Nat) := none
  let mut pend : Array CfiRow := #[]
  for r in rows do
    match r.op with
    | .startproc =>
      proc := some (r.sec, r.offset)      -- an unterminated proc is dropped
      pend := #[]
    | .endproc =>
      if let some (sec, start) := proc then
        let fdeStart := data.size
        let body : Array UInt8 := w32 0 ++ w64 0 ++ w64 (r.offset - start) ++ frameOps pend start
        data := data ++ w32 body.size ++ body
        rel := rel.push { offset := fdeStart + 4, type := .abs32, sym := ".debug_frame", addend := 0 }
        rel := rel.push { offset := fdeStart + 8, type := .abs64, sym := secSym sec, addend := start }
      proc := none
      pend := #[]
    | _ =>
      if proc.isSome then pend := pend.push r
  return dbgSection ".debug_frame" data rel

/-! ## Entry point -/

/-- Debug sections to append to the object (empty when there is no `.file`/`.loc`/`.cfi_*`
    input). `.debug_frame` is emitted only when the program carries `.cfi_*` directives. -/
def buildDebugSections (inp : DebugInput) : CResult (Array Obj.Section) := do
  if inp.rows.isEmpty && inp.cfis.isEmpty && inp.dbgTypes.isEmpty &&
      inp.dbgVars.isEmpty && inp.dbgFuncs.isEmpty then
    return #[]
  else
    -- L3-DBG3-DIE: `.file 0` is the compilation directory, not a source file — the CU's
    -- `DW_AT_name` is the first real source file.
    let cuName := match (inp.files.filter (fun p => p.1 != 0))[0]? with
      | some (_, s) => if s == "" then "<unknown>" else s
      | none => "<unknown>"
    let line := buildDebugLine inp
    let (info, ab, strs) ← buildDebugInfo inp cuName
    let frame := if inp.cfis.isEmpty then #[] else #[buildDebugFrame inp.cfis]
    return #[line, info, ab, strs, buildDebugAranges inp] ++ frame

end C23.Asm
