/-
  C23.Elf.Dyn — ELF64 shared-object writer (ET_DYN, task PH2-P3-SHARED): serialises the dynamic
  image produced by `C23.Link.Dyn.linkShared` into a shared object the host glibc `ld.so` loads.
  Layout: ELF header + program headers at file offset 0 (covered by a leading read-only PT_LOAD
  at vaddr 0), every segment's file offset equal to its page-aligned vaddr (p_offset ≡ p_vaddr
  ≡ 0 mod p_align 0x1000).  PT_DYNAMIC for the `.dynamic` section, PT_TLS when the image carries
  a TLS template, PT_GNU_STACK read+write (non-executable stack).  Section headers + .symtab/
  .strtab/.shstrtab follow the last file data (not part of any PT_LOAD) so debuggers work.
  The dynamic section itself (`.dynamic`, `.dynsym`, `.dynstr`, `.hash`, `.rela.dyn`,
  `.rela.plt`) is built by the linker (`C23.Link.Dyn`); the writer checks the invariants `ld.so`
  relies on (page-aligned non-overlapping segments, no RWX segment, a `.dynamic` section) and
  serialises.
-/
import C23.Core.Obj
import C23.Elf.Exec

namespace C23.Elf.Dyn
open C23.Obj

/-- `DT_NULL` — terminates the dynamic section. -/
def DT_NULL : Nat := 0
/-- `DT_PLTRELSZ` — size in bytes of the `.rela.plt` table. -/
def DT_PLTRELSZ : Nat := 2
/-- `DT_PLTGOT` — address of `.got.plt`. -/
def DT_PLTGOT : Nat := 3
/-- `DT_HASH` — address of the SysV symbol hash table. -/
def DT_HASH : Nat := 4
/-- `DT_STRTAB` — address of `.dynstr`. -/
def DT_STRTAB : Nat := 5
/-- `DT_SYMTAB` — address of `.dynsym`. -/
def DT_SYMTAB : Nat := 6
/-- `DT_RELA` — address of `.rela.dyn`. -/
def DT_RELA : Nat := 7
/-- `DT_RELASZ` — total size of the RELA relocation table. -/
def DT_RELASZ : Nat := 8
/-- `DT_RELAENT` — size of one RELA entry (24). -/
def DT_RELAENT : Nat := 9
/-- `DT_STRSZ` — size of `.dynstr`. -/
def DT_STRSZ : Nat := 10
/-- `DT_SYMENT` — size of one dynamic symbol table entry (24). -/
def DT_SYMENT : Nat := 11
/-- `DT_SONAME` — offset of the shared-object name in `.dynstr`. -/
def DT_SONAME : Nat := 14
/-- `DT_PLTREL` — relocation type used by the PLT (`DT_RELA` = 7). -/
def DT_PLTREL : Nat := 20
/-- `DT_JMPREL` — address of `.rela.plt`. -/
def DT_JMPREL : Nat := 23
/-- `DT_INIT_ARRAY` — address of `.init_array`. -/
def DT_INIT_ARRAY : Nat := 25
/-- `DT_FINI_ARRAY` — address of `.fini_array`. -/
def DT_FINI_ARRAY : Nat := 26
/-- `DT_INIT_ARRAYSZ` — size of `.init_array`. -/
def DT_INIT_ARRAYSZ : Nat := 27
/-- `DT_FINI_ARRAYSZ` — size of `.fini_array`. -/
def DT_FINI_ARRAYSZ : Nat := 28
/-- `DT_FLAGS` — `DF_BIND_NOW` = 8: no lazy binding. -/
def DT_FLAGS : Nat := 30
/-- `DF_BIND_NOW` — resolve all relocations at load time. -/
def DF_BIND_NOW : Nat := 8
/-- `DT_FLAGS_1` — the newer flag word. -/
def DT_FLAGS_1 : Nat := 0x6ffffffb
/-- `DF_1_NOW` — resolve all relocations at load time. -/
def DF_1_NOW : Nat := 1

/-- One 16-byte dynamic section entry. -/
def dynEntry (tag val : Nat) : List UInt8 := u64 tag ++ u64 val

/-- Serialise the dynamic section: the tag/value pairs plus the terminating `DT_NULL`. -/
def dynBytes (tags : List (Nat × Nat)) : List UInt8 :=
  (tags.flatMap (fun p => dynEntry p.1 p.2)) ++ dynEntry DT_NULL 0

/-- Size of the ELF header plus program header table of a shared object with `nLoads` PT_LOAD
    segments (including the leading one that covers the header table itself), a PT_TLS when
    `tls` is nonzero, one PT_DYNAMIC and one PT_GNU_STACK. -/
def dynHdrSize (nLoads tls : Nat) : Nat :=
  64 + 56 * (nLoads + (if 0 < tls then 1 else 0) + 3)

/-- Serialise a linked dynamic image as an ELF64 ET_DYN shared object. -/
def writeShared (img : ExecImage) : CResult ByteArray := do
  -- segment checks: page-aligned, no RWX segment, p_memsz ≥ p_filesz
  for s in img.segments do
    if s.vaddr % 0x1000 != 0 then
      fail s!"shared object: segment vaddr {s.vaddr} is not page-aligned"
    if s.write && s.exec then
      fail s!"shared object: segment at {s.vaddr} is both writable and executable (RWX)"
    if s.memSize < s.data.size then
      fail s!"segment at {s.vaddr}: p_memsz < p_filesz"
  if img.segments.isEmpty then
    fail "shared object without any PT_LOAD segment"
  -- the segments must be in increasing vaddr order (the file layout is their order)
  let vs := img.segments.toList.map (·.vaddr)
  if !((vs.zip (vs.drop 1)).all (fun p => p.1 < p.2)) then
    fail "segments not in increasing vaddr order"
  -- PT_DYNAMIC points at the `.dynamic` section
  let some dyn := img.sections.find? (fun s => s.shType == SHT_DYNAMIC) |
    fail "shared object without a .dynamic section"
  if dyn.addr == 0 || dyn.size == 0 then
    fail "shared object: .dynamic section has no address or size"
  let hdrSize := dynHdrSize img.segments.size (if img.tls.isSome then 1 else 0)
  if hdrSize > (img.segments[0]!).vaddr then
    fail s!"shared object: first segment vaddr {img.segments[0]!.vaddr} overlaps the header table ({hdrSize})"
  -- e_phnum must match the phdr list exactly: leading header PT_LOAD + one per segment +
  -- [PT_TLS] + PT_DYNAMIC + PT_GNU_STACK (a short count truncates PT_GNU_STACK off the table)
  let phnum := img.segments.size + (if img.tls.isSome then 1 else 0) + 3
  let phdrs : List (List UInt8) :=
    -- the leading PT_LOAD covers the ELF header and the program header table
    phdrBytes PT_LOAD PF_R 0 0 0 hdrSize hdrSize 0x1000 ::
    (img.segments.toList.map (fun s =>
      phdrBytes PT_LOAD ((if s.read then PF_R else 0) + (if s.write then PF_W else 0) +
          (if s.exec then PF_X else 0))
        s.vaddr s.vaddr s.vaddr s.data.size (max s.memSize s.data.size) 0x1000)) ++
    (match img.tls with
     | some t => [phdrBytes PT_TLS PF_R t.vaddr t.vaddr t.vaddr t.data.size t.memSize (max t.align 1)]
     | none => []) ++
    (phdrBytes PT_DYNAMIC PF_R dyn.addr dyn.addr dyn.addr dyn.size dyn.size 8) ::
    [phdrBytes PT_GNU_STACK (PF_R + PF_W) 0 0 0 0 0 0x10]
  let elfHeader (shoff shnum shstrndx : Nat) : List UInt8 :=
    [0x7F, 0x45, 0x4C, 0x46, 2, 1, 1, 0] ++ List.replicate 8 0 ++
    u16 ET_DYN ++ u16 EM_X86_64 ++ u32 1 ++ u64 0 ++ u64 64 ++ u64 shoff ++
    u32 0 ++ u16 64 ++ u16 56 ++ u16 phnum ++ u16 64 ++ u16 shnum ++ u16 shstrndx
  -- file data: the segments in vaddr order (file offset = vaddr), then non-alloc sections
  let mut mid : ByteArray := ⟨#[]⟩
  for s in img.segments do
    if mid.size > s.vaddr then fail s!"shared object: overlapping segment at {s.vaddr}"
    mid := mid ++ ⟨Array.mkArray (s.vaddr - mid.size) 0⟩ ++ ⟨s.data⟩
  let mut offs : Array Nat := #[]
  let mut cur := mid.size
  for s in img.sections do
    if s.addr != 0 then
      offs := offs.push s.addr          -- allocated sections: file offset = vaddr
    else if s.data.size > 0 then
      let o := elfAlignUp cur (max s.align 1)
      offs := offs.push o
      mid := mid ++ ⟨Array.mkArray (o - cur) 0⟩ ++ ⟨s.data⟩
      cur := o + s.data.size
    else
      offs := offs.push 0
  -- .symtab / .strtab / .shstrtab after the last file data
  let n := img.sections.size
  let shnum := n + 4
  let symtabSize := 24 * (img.symbols.size + 1)
  let symtabOff := elfAlignUp cur 8
  let (strTab, symOffs) := buildStrtab (img.symbols.toList.map (fun sy => sy.1))
  let strOff := symtabOff + symtabSize
  let (shstr, shOffs) :=
    buildStrtab (img.sections.toList.map (fun s => s.name) ++ [".symtab", ".strtab", ".shstrtab"])
  let shstrOff := strOff + strTab.length
  let tlsData : Nat := match img.tls with | some t => t.data.size | none => 0
  let tlsTotal : Nat := match img.tls with | some t => t.memSize | none => 0
  let symBytes : List UInt8 :=
    (List.replicate 24 (0 : UInt8)) ++
    (img.symbols.toList.zip symOffs).flatMap (fun ((_, v, sz), no) =>
      let inSec := img.sections.findIdx? (fun t => t.addr != 0 && t.addr ≤ v && v < t.addr + t.size)
      let isTls := img.tls.isSome && v < tlsTotal
      let inTdata := v < tlsData
      let typ : Nat :=
        if isTls then STT_TLS
        else match inSec with
          | some k => (if hasFlag SHF_EXECINSTR (img.sections[k]!).flags then STT_FUNC else STT_OBJECT)
          | none => STT_NOTYPE
      let shndx : Nat :=
        if isTls then
          match img.sections.findIdx? (fun t => t.name == if inTdata then ".tdata" else ".tbss") with
          | some k => k + 1
          | none => SHN_ABS
        else match inSec with
          | some k => k + 1
          | none => SHN_ABS
      symEntry no typ shndx (if isTls && !inTdata then (v : Int) - tlsData else v) sz)
  let secShdrs : List UInt8 :=
    ((img.sections.toList.zip shOffs).zip offs.toList).flatMap (fun ((s, no), o) =>
      shdrBytes no s.shType s.flags s.addr o s.size s.link s.info (max s.align 1) s.entSize)
  let symtabShdr := shdrBytes (shOffs.getD n 0) SHT_SYMTAB 0 0 symtabOff symtabSize (n + 2) 1 8 24
  let strtabShdr := shdrBytes (shOffs.getD (n + 1) 0) SHT_STRTAB 0 0 strOff strTab.length 0 0 1 0
  let shstrtabShdr := shdrBytes (shOffs.getD (n + 2) 0) SHT_STRTAB 0 0 shstrOff shstr.length 0 0 1 0
  let shoff := elfAlignUp (shstrOff + shstr.length) 8
  let ehdr := elfHeader shoff shnum (shnum - 1)
  let hdr : ByteArray := ⟨(ehdr ++ phdrs.flatten).toArray⟩
  -- `mid` starts at vaddr 0 and its first `hdr.size` bytes are the (zero) header area the
  -- leading PT_LOAD covers: overwrite them with the real header instead of prepending
  return hdr ++ ⟨(mid.data.extract hdr.size mid.size)⟩ ++ ⟨Array.mkArray (symtabOff - cur) 0⟩ ++
    ⟨(symBytes ++ strTab ++ shstr ++ List.replicate (shoff - (shstrOff + shstr.length)) 0 ++
      (List.replicate 64 0 ++ secShdrs ++ symtabShdr ++ strtabShdr ++ shstrtabShdr)).toArray⟩

end C23.Elf.Dyn
