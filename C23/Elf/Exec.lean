/-
  C23.Elf.Exec — ELF64 executable writer (ET_EXEC, static, no PT_INTERP, no dynamic section):
  ELF header, one PT_LOAD program header per `Obj.Segment` (flags R/W/X, p_align 0x1000,
  p_offset ≡ p_vaddr mod p_align, p_filesz = data size, p_memsz ≥ p_filesz), PT_TLS when the
  image carries a TLS template, PT_GNU_STACK (RW, non-executable stack), section headers +
  .symtab/.strtab/.shstrtab for debugging (so `readelf`/`objdump`/`gdb` work).
  Layout: ELF header + program headers, segment data at file offset `vaddr - Obj.defaultBase`
  (the linker puts the first segment at `defaultBase + 0x1000`), then any non-alloc section
  data from `img.sections` (.debug_* etc., relocations already applied by the linker), then
  .symtab, .strtab, .shstrtab and the section header table after the last file data (not part
  of any PT_LOAD).  When `img.sections` is empty the phase-1 shape is kept: one section per
  segment plus the metadata sections, symbols NOTYPE ABS.
-/
import C23.Core.Obj

namespace C23.Elf
open C23.Obj

/-- Program header type of the executable-stack header (p_flags R|W, not loaded). -/
def PT_GNU_STACK : Nat := 0x6474e551

/-- Round `n` up to a multiple of `a` (`a ≤ 1` leaves `n` unchanged). -/
def elfAlignUp (n a : Nat) : Nat := if a ≤ 1 then n else (n + a - 1) / a * a

/-- One 56-byte ELF64 program header:
    p_type, p_flags, p_offset, p_vaddr, p_paddr, p_filesz, p_memsz, p_align. -/
def phdrBytes (typ flags off vaddr paddr filesz memsz align : Nat) : List UInt8 :=
  u32 typ ++ u32 flags ++ u64 off ++ u64 vaddr ++ u64 paddr ++ u64 filesz ++ u64 memsz ++ u64 align

/-- One 64-byte ELF64 section header. -/
def shdrBytes (name typ flags addr off size link info align entsize : Nat) : List UInt8 :=
  u32 name ++ u32 typ ++ u64 flags ++ u64 addr ++ u64 off ++ u64 size ++ u32 link ++ u32 info ++
    u64 align ++ u64 entsize

/-- Append `s` plus a NUL terminator to a string table; returns the table and the offset of `s`. -/
def strtabPut (tab : List UInt8) (s : String) : List UInt8 × Nat :=
  (tab ++ s.toList.map (fun c => UInt8.ofNat c.toNat) ++ [0], tab.length)

/-- Build a string table for `names` (starting with the mandatory NUL byte); returns the table
    and the offset of each name, in order. -/
def buildStrtab (names : List String) : List UInt8 × List Nat :=
  names.foldl (fun acc n =>
    let (tab, offs) := acc
    let (tab, off) := strtabPut tab n
    (tab, offs ++ [off])) ([0], [])

/-- One 24-byte ELF64 symbol table entry: global bind (`0x10`), type `typ`, section `shndx`. -/
def symEntry (no typ shndx : Nat) (value : Int) (size : Nat) : List UInt8 :=
  u32 no ++ u8 (0x10 + typ % 16) ++ u8 0 ++ u16 shndx ++ leBytesInt 8 value ++ u64 size

/-- Does the flag bit `f` appear in the flag word `b`? -/
def hasFlag (f b : Nat) : Bool := b / f % 2 == 1

/-- Section name of a phase-1 segment: `.text` / `.data` / `.rodata` by its flags. -/
def segName (s : Segment) : String :=
  if s.exec then ".text" else if s.write then ".data" else ".rodata"

/-- Section names of the phase-1 shape: one per segment (a repeated name gets the segment
    index appended, so two executable segments are `.text` and `.text1`). -/
def segNames (segs : Array Segment) : List String :=
  let step (acc : List String × List String) (s : Segment) : List String × List String :=
    let (used, names) := acc
    let base := segName s
    let nm := if used.contains base then base ++ toString names.length else base
    (nm :: used, nm :: names)
  (segs.toList.foldl step ([], [])).2.reverse

/-- Serialise a linked executable image as an ELF64 ET_EXEC file. -/
def writeExec (img : ExecImage) : CResult ByteArray := do
  -- segment checks: load address, p_memsz ≥ p_filesz, p_offset ≡ p_vaddr (mod p_align)
  for s in img.segments do
    if s.vaddr < defaultBase + 0x1000 then
      fail s!"segment vaddr {s.vaddr} below {defaultBase + 0x1000}"
    if s.memSize < s.data.size then
      fail s!"segment vaddr {s.vaddr}: p_memsz < p_filesz"
    let al := max s.align 1
    if s.vaddr % al != 0 || (s.vaddr - defaultBase) % al != 0 then
      fail s!"segment vaddr {s.vaddr}: p_offset/p_vaddr not congruent mod p_align {al}"
  if let some t := img.tls then
    if t.memSize < t.data.size then
      fail "TLS image: p_memsz < p_filesz"
    if (t.vaddr - defaultBase) % (max t.align 1) != 0 then
      fail s!"TLS image vaddr {t.vaddr}: p_offset/p_vaddr not congruent mod p_align {t.align}"
    if img.segments.all (fun s => s.vaddr != t.vaddr) then
      fail "TLS image has no matching segment"
  let tlsPh : Nat := if img.tls.isSome then 1 else 0
  let phnum := img.segments.size + 1 + tlsPh   -- one PT_LOAD per segment + [PT_TLS] + PT_GNU_STACK
  let hdrSize := 64 + phnum * 56
  let phdrs : List UInt8 :=
    img.segments.toList.flatMap (fun s =>
      phdrBytes PT_LOAD ((if s.read then PF_R else 0) + (if s.write then PF_W else 0) +
          (if s.exec then PF_X else 0))
        (s.vaddr - defaultBase) s.vaddr s.vaddr s.data.size s.memSize 0x1000) ++
    (if let some t := img.tls then
      phdrBytes PT_TLS PF_R (t.vaddr - defaultBase) t.vaddr t.vaddr t.data.size t.memSize t.align
    else []) ++
    phdrBytes PT_GNU_STACK (PF_R + PF_W) 0 0 0 0 0 0x10
  let elfHeader (shoff shnum shstrndx : Nat) : List UInt8 :=
    [0x7F, 0x45, 0x4C, 0x46, 2, 1, 1, 0] ++ List.replicate 8 0 ++
    u16 ET_EXEC ++ u16 EM_X86_64 ++ u32 1 ++ u64 img.entry ++ u64 64 ++ u64 shoff ++
    u32 0 ++ u16 64 ++ u16 56 ++ u16 phnum ++ u16 64 ++ u16 shnum ++ u16 shstrndx
  -- file data between the program header table and the section header table
  let mut mid : ByteArray := ⟨Array.mkArray 0 0⟩
  for s in img.segments do
    let off := s.vaddr - defaultBase
    if mid.size + hdrSize > off then fail "overlapping segments in file"
    mid := mid ++ ⟨Array.mkArray (off - mid.size - hdrSize) 0⟩ ++ ⟨s.data⟩
  if img.sections.isEmpty then
    -- phase-1 shape: one section per segment + .symtab/.strtab/.shstrtab
    let shnum := img.segments.size + 4
    let symtabSize := 24 * (img.symbols.size + 1)
    let symtabOff := elfAlignUp (mid.size + hdrSize) 8
    let (strTab, symOffs) := buildStrtab (img.symbols.toList.map (fun sy => sy.1))
    let symtab : List UInt8 := (List.replicate 24 (0 : UInt8)) ++
      (img.symbols.toList.zip symOffs).flatMap
        (fun ((_, a, sz), no) => symEntry no 0 SHN_ABS a sz)
    let (shstr, shOffs) := buildStrtab (segNames img.segments ++ [".symtab", ".strtab", ".shstrtab"])
    let strOff := symtabOff + symtabSize
    let shstrOff := strOff + strTab.length
    let segShdrs : List UInt8 :=
      (img.segments.toList.zip shOffs).flatMap (fun (s, no) =>
        shdrBytes no SHT_PROGBITS
          (SHF_ALLOC + (if s.write then SHF_WRITE else 0) + (if s.exec then SHF_EXECINSTR else 0))
          s.vaddr (s.vaddr - defaultBase) s.data.size 0 0 (max s.align 1) 0)
    let metaShdrs : List UInt8 :=
      shdrBytes (shOffs.getD img.segments.size 0) SHT_SYMTAB 0 0 symtabOff symtabSize
        (img.segments.size + 2) 1 8 24 ++
      shdrBytes (shOffs.getD (img.segments.size + 1) 0) SHT_STRTAB 0 0 strOff strTab.length 0 0 1 0 ++
      shdrBytes (shOffs.getD (img.segments.size + 2) 0) SHT_STRTAB 0 0 shstrOff shstr.length 0 0 1 0
    let shoff := elfAlignUp (shstrOff + shstr.length) 8
    let ehdr := elfHeader shoff shnum (shnum - 1)
    return ⟨(ehdr ++ phdrs).toArray⟩ ++ mid ++
      ⟨Array.mkArray (symtabOff - (mid.size + hdrSize)) 0⟩ ++
      ⟨(symtab ++ strTab ++ shstr ++ List.replicate (shoff - (shstrOff + shstr.length)) 0 ++
        (List.replicate 64 0 ++ segShdrs ++ metaShdrs)).toArray⟩
  else
    -- full shape: sections from `img.sections` (incl. .tdata/.tbss/.debug_*) + metadata
    let secs := img.sections
    let n := secs.size
    let shnum := n + 4
    let symtabSize := 24 * (img.symbols.size + 1)
    let mut offs : Array Nat := #[]
    let mut cur := mid.size + hdrSize
    for s in secs do
      if s.data.size > 0 then
        let o := elfAlignUp cur (max s.align 1)
        offs := offs.push o
        mid := mid ++ ⟨Array.mkArray (o - mid.size - hdrSize) 0⟩ ++ ⟨s.data⟩
        cur := o + s.data.size
      else
        offs := offs.push (if s.addr ≥ defaultBase then s.addr - defaultBase else 0)
    let symtabOff := elfAlignUp cur 8
    let (strTab, symOffs) := buildStrtab (img.symbols.toList.map (fun sy => sy.1))
    let strOff := symtabOff + symtabSize
    let (shstr, shOffs) :=
      buildStrtab (secs.toList.map (fun s => s.name) ++ [".symtab", ".strtab", ".shstrtab"])
    let shstrOff := strOff + strTab.length
    let tlsData : Nat := match img.tls with | some t => t.data.size | none => 0
    let tlsSize : Nat := match img.tls with | some t => t.memSize | none => 0
    let symBytes : List UInt8 :=
      (List.replicate 24 (0 : UInt8)) ++
      (img.symbols.toList.zip symOffs).flatMap (fun ((_, v, sz), no) =>
        let inSec := secs.findIdx? (fun t => t.addr != 0 && t.addr ≤ v && v < t.addr + t.size)
        let isTls := img.tls.isSome && v < tlsSize
        let typ : Nat :=
          if isTls then STT_TLS
          else match inSec with
            | some k => (if hasFlag SHF_EXECINSTR (secs[k]!).flags then STT_FUNC else STT_OBJECT)
            | none => STT_NOTYPE
        -- a TLS symbol lives in .tdata (offset within the initialised part) or, past it, in
        -- .tbss (offset within the uninitialised part); the value is section-relative
        let inTdata := v < tlsData
        let shndx : Nat :=
          if isTls then
            match secs.findIdx? (fun t => t.name == if inTdata then ".tdata" else ".tbss") with
            | some k => k + 1
            | none => SHN_ABS
          else match inSec with
            | some k => k + 1
            | none => SHN_ABS
        symEntry no typ shndx (if isTls && !inTdata then (v : Int) - tlsData else v) sz)
    let secShdrs : List UInt8 :=
      ((secs.toList.zip shOffs).zip offs.toList).flatMap (fun ((s, no), o) =>
        shdrBytes no s.shType s.flags s.addr o s.size 0 0 (max s.align 1) s.entSize)
    let symtabShdr := shdrBytes (shOffs.getD n 0) SHT_SYMTAB 0 0 symtabOff symtabSize (n + 2) 1 8 24
    let strtabShdr := shdrBytes (shOffs.getD (n + 1) 0) SHT_STRTAB 0 0 strOff strTab.length 0 0 1 0
    let shstrtabShdr := shdrBytes (shOffs.getD (n + 2) 0) SHT_STRTAB 0 0 shstrOff shstr.length 0 0 1 0
    let shoff := elfAlignUp (shstrOff + shstr.length) 8
    let ehdr := elfHeader shoff shnum (shnum - 1)
    return ⟨(ehdr ++ phdrs).toArray⟩ ++ mid ++ ⟨Array.mkArray (symtabOff - cur) 0⟩ ++
      ⟨(symBytes ++ strTab ++ shstr ++ List.replicate (shoff - (shstrOff + shstr.length)) 0 ++
        (List.replicate 64 0 ++ secShdrs ++ symtabShdr ++ strtabShdr ++ shstrtabShdr)).toArray⟩

end C23.Elf
