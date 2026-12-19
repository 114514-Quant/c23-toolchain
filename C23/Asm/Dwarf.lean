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
  deriving Repr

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
  let nums : Array Nat := files.map (·.1)
  let idxOf (n : Nat) : Nat := match nums.findIdx? (· == n) with
    | some i => i + 1
    | none => 1
  (files.map (fun (_, s) => if s == "" then "<unknown>" else s), idxOf)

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
    if fi != 1 then p := p ++ #[0x04] ++ uleb fi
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

/-- Abbreviation declarations: code 1 = `DW_TAG_compile_unit` (has children), code 2 =
    `DW_TAG_subprogram` (leaf). -/
def buildDebugAbbrev : Array UInt8 :=
  uleb 1 ++ uleb 0x11 ++ (#[0x01] : Array UInt8) ++
    uleb 0x25 ++ uleb 0x0e ++                    -- producer     strp
    uleb 0x13 ++ uleb 0x0f ++                    -- language     udata
    uleb 0x03 ++ uleb 0x0e ++                    -- name         strp
    uleb 0x1b ++ uleb 0x0e ++                    -- comp_dir    strp
    uleb 0x11 ++ uleb 0x01 ++                    -- low_pc       addr
    uleb 0x12 ++ uleb 0x0f ++                    -- high_pc      udata
    uleb 0x10 ++ uleb 0x17 ++                    -- stmt_list    sec_offset
    (#[0, 0] : Array UInt8) ++
  uleb 2 ++ uleb 0x2e ++ (#[0x00] : Array UInt8) ++
    uleb 0x03 ++ uleb 0x0e ++                    -- name         strp
    uleb 0x3f ++ uleb 0x0c ++                    -- external     flag
    uleb 0x3a ++ uleb 0x0f ++                    -- decl_file    udata
    uleb 0x3b ++ uleb 0x0f ++                    -- decl_line    udata
    uleb 0x11 ++ uleb 0x01 ++                    -- low_pc       addr
    uleb 0x12 ++ uleb 0x0f ++                    -- high_pc      udata
    (#[0, 0] : Array UInt8) ++
  (#[0, 0] : Array UInt8)

/-- `.debug_info` (one compile unit) and `.debug_str`. `cuName` is the primary source file. -/
def buildDebugInfo (inp : DebugInput) (cuName : String) :
    Obj.Section × Obj.Section × Obj.Section := Id.run do
  let (strData, offs) := buildStrTable (#[dwProducer, cuName, "."] ++ inp.funcs.map (·.1))
  let prodOff := offs.getD 0 0
  let nameOff := offs.getD 1 0
  let dirOff := offs.getD 2 0
  let mut body : Array UInt8 := #[]
  let mut rel : Array Obj.Reloc := #[]
  -- every section offset (DW_FORM_strp / sec_offset / the CU header's abbrev offset) is a
  -- relocation against the target section's symbol: the linker concatenates each object's
  -- contribution, so a link-time value is the only offset that survives a multi-object link
  body := body ++ uleb 1
  rel := rel.push { offset := body.size, type := .abs32, sym := ".debug_str", addend := prodOff }
  body := body ++ w32 prodOff
  body := body ++ uleb dwLang
  rel := rel.push { offset := body.size, type := .abs32, sym := ".debug_str", addend := nameOff }
  body := body ++ w32 nameOff
  rel := rel.push { offset := body.size, type := .abs32, sym := ".debug_str", addend := dirOff }
  body := body ++ w32 dirOff
  body := body ++ w64 0                          -- low_pc, relocated against `.text`
  rel := rel.push { offset := body.size - 8, type := .abs64, sym := ".text", addend := 0 }
  body := body ++ uleb inp.textSize              -- high_pc (offset from low_pc)
  rel := rel.push { offset := body.size, type := .abs32, sym := ".debug_line", addend := 0 }
  body := body ++ w32 0                          -- stmt_list
  for i in [0:inp.funcs.size] do
    let (_, fsec, start, size) := inp.funcs[i]!
    let declOff := offs.getD (3 + i) 0
    let declLine : Nat := match (inp.rows.filter (fun r => r.sec == fsec && r.offset >= start))[0]? with
      | some r => r.line
      | none => 0
    rel := rel.push { offset := body.size + 1, type := .abs32, sym := ".debug_str", addend := declOff }
    body := body ++ uleb 2 ++ w32 declOff
    body := body ++ #[1]                          -- external
    body := body ++ #[1]                          -- decl_file = 1
    body := body ++ uleb declLine
    body := body ++ w64 0                        -- low_pc, relocated
    rel := rel.push { offset := body.size - 8, type := .abs64, sym := secSym fsec, addend := start }
    body := body ++ uleb size                    -- high_pc
  body := body ++ #[0]                            -- end of children
  let pre := w16 dwarfVersion ++ w32 0 ++ #[8]
  let data := w32 (pre.size + body.size) ++ pre ++ body
  -- the CU header's debug_abbrev_offset sits at unit start + version(2): final offset 4 + 2
  let rel2 := rel.map (fun r => { r with offset := r.offset + 4 + pre.size }) ++
    #[{ offset := 6, type := .abs32, sym := ".debug_abbrev", addend := 0 }]
  return (dbgSection ".debug_info" data rel2,
          dbgSection ".debug_abbrev" buildDebugAbbrev,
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
  if inp.rows.isEmpty && inp.cfis.isEmpty then
    return #[]
  else
    let cuName := match inp.files[0]? with
      | some (_, s) => if s == "" then "<unknown>" else s
      | none => "<unknown>"
    let line := buildDebugLine inp
    let (info, ab, strs) := buildDebugInfo inp cuName
    let frame := if inp.cfis.isEmpty then #[] else #[buildDebugFrame inp.cfis]
    return #[line, info, ab, strs, buildDebugAranges inp] ++ frame

end C23.Asm
