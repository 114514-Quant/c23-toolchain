/-
  C23.Elf.Rel — ELF64 relocatable object files (ET_REL, EM_X86_64): serialise `Obj.ObjFile`
  (ELF header, section headers, .symtab with locals first + .strtab, .shstrtab, .rela.<sec>
  sections with r_info = sym<<32 | type) and parse them back (also objects produced by GNU as,
  for interoperability tests). `readRel (writeRel o)` must reproduce `o` up to symbol order.

  OWNER: task W2-ELFREL. SEED STATUS: implemented.
  Proof obligations: `Obl.le_roundtrip`, `Obl.le_length` (proved in C23/Proofs/ElfRel.lean).

  File layout produced by `writeRel` (and accepted by `readRel`, which also accepts GNU as
  output — sections are classified by sh_type, so any section name is preserved):
    shdr 0            : SHT_NULL (all zero)
    shdr 1..n         : the `ObjFile` sections in order (SHT_PROGBITS / SHT_NOBITS)
    shdr n+1          : .symtab  (sh_link = .strtab, sh_info = first global index, entsize 24)
    shdr n+2          : .strtab
    shdr n+3          : .shstrtab (e_shstrndx)
    shdr n+4..        : .rela.<sec> for every section with relocations
                        (sh_link = .symtab, sh_info = target section, entsize 24)
  Section data is placed after the 64-byte ELF header, each at its sh_addralign; the section
  header table follows, 8-byte aligned. NOBITS sections occupy no file space.
-/
import C23.Core.Obj

namespace C23.Elf
open C23.Obj

/-! ## Byte helpers -/

private def strBytes (s : String) : Array UInt8 :=
  (s.toList.map (fun c => UInt8.ofNat c.toNat)).toArray

/-- Safe byte read (out of bounds reads as 0). -/
private def rd8 (b : ByteArray) (i : Nat) : Nat :=
  if i < b.size then (b.get! i).toNat else 0

private def rd16 (b : ByteArray) (i : Nat) : Nat := rd8 b i + 256 * rd8 b (i + 1)
private def rd32 (b : ByteArray) (i : Nat) : Nat := rd16 b i + 65536 * rd16 b (i + 2)
private def rd64 (b : ByteArray) (i : Nat) : Nat := rd32 b i + 4294967296 * rd32 b (i + 4)

/-- Interpret a 64-bit little-endian field as a signed integer. -/
private def i64 (v : Nat) : Int :=
  if v >= 0x8000000000000000 then Int.ofNat v - 0x10000000000000000 else Int.ofNat v

/-- `v` rounded up to a multiple of `a` (a = 0 treated as 1). -/
private def alignUp (v a : Nat) : Nat :=
  if a ≤ 1 then v else (v + a - 1) / a * a

/-- NUL-terminated string starting at `off`, not reading past `limit` (clamped to the file). -/
private def cstr (b : ByteArray) (off limit : Nat) : String :=
  let limit := Nat.min limit b.size
  let rec go (i fuel : Nat) (acc : List Char) : List Char :=
    match fuel with
    | 0 => acc
    | fuel + 1 =>
      if off + i ≥ limit then acc
      else match rd8 b (off + i) with
        | 0 => acc
        | c => go (i + 1) fuel (Char.ofNat c :: acc)
  String.mk (go 0 (limit - off) []).reverse

private def bindNum : SymBind → Nat
  | .local => 0 | .global => 1 | .weak => 2

private def bindOf (n : Nat) : SymBind :=
  match n with | 0 => .local | 2 => .weak | _ => .global

private def kindNum : SymKind → Nat
  | .notype => 0 | .object => 1 | .func => 2 | .section => 3 | .tls => 6

private def kindOf (n : Nat) : SymKind :=
  match n with | 1 => .object | 2 => .func | 3 => .section | 6 => .tls | _ => .notype

/-! ## Writer -/

/-- One output section: everything needed to emit its data bytes and its section header. -/
private structure OutSec where
  name : String
  typ : Nat            -- sh_type
  flags : Nat          -- sh_flags
  data : Array UInt8   -- file image (empty for SHT_NOBITS)
  nobits : Bool
  size : Nat           -- sh_size
  link : Nat           -- sh_link
  info : Nat           -- sh_info
  align : Nat          -- sh_addralign
  entsize : Nat        -- sh_entsize
  deriving Inhabited

/-- Elf64_Shdr (64 bytes). -/
private def shdrBytes (nameOff typ flags addr offset size link info align entsize : Nat) : Array UInt8 :=
  (u32 nameOff).toArray ++ (u32 typ).toArray ++ (u64 flags).toArray ++ (u64 addr).toArray ++
  (u64 offset).toArray ++ (u64 size).toArray ++ (u32 link).toArray ++ (u32 info).toArray ++
  (u64 align).toArray ++ (u64 entsize).toArray

/-- Elf64_Sym (24 bytes). -/
private def symBytes (nameOff info other shndx value size : Nat) : Array UInt8 :=
  (u32 nameOff).toArray ++ #[UInt8.ofNat info, UInt8.ofNat other] ++ (u16 shndx).toArray ++
  (u64 value).toArray ++ (u64 size).toArray

/-- Elf64_Rela (24 bytes): r_offset, r_info = sym<<32 | type, r_addend. -/
private def relaBytes (offset symIdx typeNum : Nat) (addend : Int) : Array UInt8 :=
  (u64 offset).toArray ++ (u64 (symIdx * 4294967296 + typeNum)).toArray ++
  (Obj.leBytesInt 8 addend).toArray

def writeRel (o : Obj.ObjFile) : CResult ByteArray := do
  let n := o.sections.size
  let symtabIdx := n + 1
  let strtabIdx := n + 2
  let shstrIdx := n + 3
  -- sections carrying relocations, in order
  let relaTargets : Array Nat :=
    ((List.range n).filter (fun i => !(o.sections[i]!.relocs).isEmpty)).toArray
  -- symbol table order: locals first (stable), then globals and weaks (stable)
  let ordered : Array Symbol :=
    (o.symbols.filter (fun s => s.bind == .local)) ++ (o.symbols.filter (fun s => s.bind != .local))
  let symIdxOf (nm : String) : Option Nat :=
    match ordered.findIdx? (fun s => s.name == nm) with
    | some i => some (i + 1)   -- entry 0 is the null symbol
    | none => none
  -- .strtab and .symtab
  let mut strtab : Array UInt8 := #[0]
  let mut symtab : Array UInt8 := Array.mkArray 24 0
  for s in ordered do
    let nameOff := strtab.size
    strtab := strtab ++ strBytes s.name ++ #[0]
    symtab := symtab ++ symBytes nameOff (bindNum s.bind * 16 + kindNum s.kind) s.visibility
      (match s.sec with | none => SHN_UNDEF | some i => i + 1) s.value s.size
  -- .rela.<sec> data
  let mut relas : Array (Nat × Array UInt8) := #[]   -- (target section index, bytes)
  for t in relaTargets do
    let sec := o.sections[t]!
    let mut es : Array UInt8 := #[]
    for r in sec.relocs do
      let some si := symIdxOf r.sym
        | fail s!"elfrel: relocation against unknown symbol '{r.sym}'"
      es := es ++ relaBytes r.offset si r.type.elfNum r.addend
    relas := relas.push (t, es)
  -- section names in section-header order (for .shstrtab); GNU spells `.rela` + name
  let relaName (t : Nat) : String := s!".rela{o.sections[t]!.name}"
  let names : Array String :=
    o.sections.map (·.name) ++ #[".symtab", ".strtab", ".shstrtab"] ++
      relas.map (fun (t, _) => relaName t)
  let mut shstrtab : Array UInt8 := #[0]
  let mut nameOffs : Array Nat := #[]
  for nm in names do
    nameOffs := nameOffs.push shstrtab.size
    shstrtab := shstrtab ++ strBytes nm ++ #[0]
  -- the output sections, in section-header order
  let mut outSecs : Array OutSec := #[]
  for s in o.sections do
    outSecs := outSecs.push {
      name := s.name,
      typ := if s.shType != 0 then s.shType else (if s.nobits then SHT_NOBITS else SHT_PROGBITS),
      flags := (if s.alloc then SHF_ALLOC else 0) + (if s.write then SHF_WRITE else 0)
        + (if s.exec then SHF_EXECINSTR else 0)
        + (if s.tls then SHF_TLS else 0) + (if s.merge then SHF_MERGE else 0)
        + (if s.strings then SHF_STRINGS else 0),
      data := if s.nobits then #[] else s.data,
      nobits := s.nobits,
      size := if s.nobits then s.size else s.data.size,
      link := 0, info := 0,
      align := if s.align ≤ 1 then 1 else s.align,
      entsize := s.entSize }
  outSecs := outSecs.push {
    name := ".symtab", typ := SHT_SYMTAB, flags := 0, data := symtab, nobits := false,
    size := symtab.size, link := strtabIdx, info := 1 + (o.symbols.filter (fun s => s.bind == .local)).size,
    align := 8, entsize := 24 }
  outSecs := outSecs.push {
    name := ".strtab", typ := SHT_STRTAB, flags := 0, data := strtab, nobits := false,
    size := strtab.size, link := 0, info := 0, align := 1, entsize := 0 }
  outSecs := outSecs.push {
    name := ".shstrtab", typ := SHT_STRTAB, flags := 0, data := shstrtab, nobits := false,
    size := shstrtab.size, link := 0, info := 0, align := 1, entsize := 0 }
  for (t, es) in relas do
    outSecs := outSecs.push {
      name := relaName t, typ := SHT_RELA, flags := 0, data := es,
      nobits := false, size := es.size, link := symtabIdx, info := t + 1, align := 8, entsize := 24 }
  let mut off : Nat := 64
  let mut offs : Array Nat := #[]
  for s in outSecs do
    off := alignUp off s.align
    offs := offs.push off
    if !s.nobits then off := off + s.data.size
  let shoff := alignUp off 8
  let shnum := outSecs.size + 1
  -- ELF header
  let ident : List UInt8 := [0x7F, 0x45, 0x4C, 0x46, 2, 1, 1, 0] ++ List.replicate 8 0
  let ehdr : Array UInt8 := (ident.toArray) ++ (u16 ET_REL).toArray ++ (u16 EM_X86_64).toArray ++
    (u32 1).toArray ++ (u64 0).toArray ++ (u64 0).toArray ++ (u64 shoff).toArray ++ (u32 0).toArray ++
    (u16 64).toArray ++ (u16 0).toArray ++ (u16 0).toArray ++ (u16 64).toArray ++
    (u16 shnum).toArray ++ (u16 shstrIdx).toArray
  -- emit: header, section data (zero padded to each offset), section headers
  let mut out : Array UInt8 := ehdr
  for i in List.range outSecs.size do
    let s := outSecs[i]!
    out := out ++ Array.mkArray (offs[i]! - out.size) 0 ++ s.data
  out := out ++ Array.mkArray (shoff - out.size) 0
  out := out ++ Array.mkArray 64 0   -- shdr 0: SHT_NULL
  for i in List.range outSecs.size do
    let s := outSecs[i]!
    out := out ++ shdrBytes nameOffs[i]! s.typ s.flags 0 offs[i]! s.size s.link s.info s.align s.entsize
  return ⟨out⟩

/-! ## Reader -/

/-- Parsed Elf64_Shdr. -/
private structure Shdr where
  nameOff : Nat
  typ : Nat
  flags : Nat
  offset : Nat
  size : Nat
  link : Nat
  info : Nat
  align : Nat
  entsize : Nat
  deriving Repr, Inhabited

private def shdrAt (b : ByteArray) (shoff : Nat) (i : Nat) : Shdr :=
  let base := shoff + i * 64
  { nameOff := rd32 b base, typ := rd32 b (base + 4), flags := rd64 b (base + 8),
    offset := rd64 b (base + 24), size := rd64 b (base + 32),
    link := rd32 b (base + 40), info := rd32 b (base + 44), align := rd64 b (base + 48),
    entsize := rd64 b (base + 56) }

/-- Sections the object model keeps: everything except the NULL / symtab / strtab / rela
    sections (classification is by sh_type, so any user section name survives). -/
private def isMetaType (t : Nat) : Bool :=
  t == SHT_NULL || t == SHT_SYMTAB || t == SHT_STRTAB || t == SHT_RELA

def readRel (name : String) (b : ByteArray) : CResult Obj.ObjFile := do
  if b.size < 64 then fail s!"{name}: truncated ELF header ({b.size} bytes)"
  if rd8 b 0 != 0x7f || rd8 b 1 != 0x45 || rd8 b 2 != 0x4c || rd8 b 3 != 0x46 then
    fail s!"{name}: not an ELF file"
  if rd8 b 4 != 2 then fail s!"{name}: not an ELF64 file"
  if rd8 b 5 != 1 then fail s!"{name}: not little-endian"
  if rd16 b 16 != ET_REL then fail s!"{name}: not a relocatable object (e_type = {rd16 b 16})"
  if rd16 b 18 != EM_X86_64 then fail s!"{name}: unsupported machine {rd16 b 18}"
  let shoff := rd64 b 40
  let shnum := rd16 b 60
  let shstrndx := rd16 b 62
  if shnum == 0 then return { name := name, sections := #[], symbols := #[] }
  if rd16 b 58 != 64 then fail s!"{name}: unexpected e_shentsize {rd16 b 58}"
  if shoff + shnum * 64 > b.size then fail s!"{name}: section header table out of bounds"
  if shstrndx ≥ shnum then fail s!"{name}: bad e_shstrndx {shstrndx}"
  let shdr (i : Nat) : Shdr := shdrAt b shoff i
  let shstr := shdr shstrndx
  let secName (s : Shdr) : String := cstr b (shstr.offset + s.nameOff) (shstr.offset + shstr.size)
  -- classify sections; build the user sections and the shdr-index → user-index map
  let mut idxMap : Array (Option Nat) := #[]
  let mut secs : Array Section := #[]
  for i in List.range shnum do
    if i == 0 || isMetaType (shdr i).typ then
      idxMap := idxMap.push none
    else
      let s := shdr i
      idxMap := idxMap.push (some secs.size)
      let data :=
        if s.typ == SHT_NOBITS then #[]
        else (b.extract s.offset (s.offset + s.size)).data
      secs := secs.push {
        name := secName s,
        nobits := s.typ == SHT_NOBITS,
        alloc := s.flags / 2 % 2 == 1,
        write := s.flags % 2 == 1,
        exec := s.flags / 4 % 2 == 1,
        tls := s.flags / SHF_TLS % 2 == 1,
        merge := s.flags / SHF_MERGE % 2 == 1,
        strings := s.flags / SHF_STRINGS % 2 == 1,
        align := if s.align == 0 then 1 else s.align,
        data := data,
        size := s.size,
        relocs := #[],
        entSize := s.entsize,
        shType := if s.typ == SHT_PROGBITS || s.typ == SHT_NOBITS then 0 else s.typ }
  -- symbol table (entry 0 is the null symbol; kept in symNames for relocation lookup)
  let mut symbols : Array Symbol := #[]
  let mut symNames : Array String := #[""]
  let mut symTabIdx : Option Nat := none
  for i in List.range shnum do
    if (shdr i).typ == SHT_SYMTAB then symTabIdx := some i
  if let some si := symTabIdx then
    let st := shdr si
    if st.link ≥ shnum then fail s!"{name}: .symtab sh_link out of range"
    let strt := shdr st.link
    let symName (nameOff : Nat) : String := cstr b (strt.offset + nameOff) (strt.offset + strt.size)
    for j in List.range (st.size / 24) do
      let base := st.offset + j * 24
      let nm := symName (rd32 b base)
      let info := rd8 b (base + 4)
      let shndx := rd16 b (base + 6)
      let sec := if shndx == 0 then none
        else if shndx < shnum then idxMap[shndx]!
        else none
      -- GNU emits section symbols with an empty name; name them after their section
      let nm :=
        if info % 16 == STT_SECTION && nm == "" then
          (match sec with | some k => secs[k]!.name | none => nm)
        else nm
      if j > 0 then
        -- entry 0 is the null symbol and is already in `symNames`
        symNames := symNames.push nm
        symbols := symbols.push {
          name := nm, sec := sec, value := rd64 b (base + 8), size := rd64 b (base + 16),
          bind := bindOf (info / 16), kind := kindOf (info % 16),
          visibility := rd8 b (base + 5) }
  -- relocation sections
  for i in List.range shnum do
    let s := shdr i
    if s.typ != SHT_RELA then continue
    if s.info ≥ shnum then fail s!"{name}: .rela sh_info out of range"
    let some tgt := idxMap[s.info]!
      | fail s!"{name}: .rela targets a non-code section"
    let mut es : Array Reloc := #[]
    for j in List.range (s.size / 24) do
      let base := s.offset + j * 24
      let rInfo := rd64 b (base + 8)
      let symIdx := rInfo / 4294967296
      if symIdx ≥ symNames.size then fail s!"{name}: relocation symbol index out of range"
      let some rt := RelocType.ofElfNum? (rInfo % 4294967296)
        | fail s!"{name}: unsupported relocation type {rInfo % 4294967296}"
      es := es.push {
        offset := rd64 b base, type := rt, sym := symNames[symIdx]!,
        addend := i64 (rd64 b (base + 16)) }
    secs := secs.set! tgt { secs[tgt]! with relocs := es }
  return { name := name, sections := secs, symbols := symbols }

end C23.Elf
