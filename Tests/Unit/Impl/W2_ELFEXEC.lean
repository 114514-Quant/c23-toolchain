/-
  Tests.Unit.Impl.W2_ELFEXEC — implementer-owned unit tests of task W2-ELFEXEC (group "impl-w2-elfexec").
  Focused tests of the ET_EXEC writer beyond the locked objlink vectors: PT_GNU_STACK header,
  section header table (.text/.data/.symtab/.strtab/.shstrtab), .symtab contents and the
  segment alignment checks.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_ELFEXEC
open C23 C23.Test C23.Obj C23.Elf

def bs : List Nat → Array UInt8 := fun l => (l.map UInt8.ofNat).toArray

def onOk {α β : Type} (f : α → β) (r : CResult α) : Option β :=
  match r with | .ok a => some (f a) | .error _ => none

def err? {α : Type} (r : CResult α) : Option String :=
  match r with | .ok _ => none | .error d => some d.msg

def rd8 (b : ByteArray) (i : Nat) : Nat := (b.get! i).toNat
def rd16 (b : ByteArray) (i : Nat) : Nat := rd8 b i + 256 * rd8 b (i + 1)
def rd32 (b : ByteArray) (i : Nat) : Nat := rd16 b i + 65536 * rd16 b (i + 2)
def rd64 (b : ByteArray) (i : Nat) : Nat := rd32 b i + 4294967296 * rd32 b (i + 4)

def bytes? (img : ExecImage) : Option ByteArray := onOk id (Elf.writeExec img)

/-- Image: R+X text at 0x401000 (1 byte, 5 in memory), R+W data at 0x402000 (4 bytes, 20 in
    memory), two symbols. -/
def imgT : ExecImage := {
  entry := 0x401000,
  segments := #[
    { vaddr := 0x401000, data := bs [0xc3], memSize := 5, exec := true },
    { vaddr := 0x402000, data := bs [1, 2, 3, 4], memSize := 20, write := true }
  ],
  symbols := #[("main", 0x401000, 1), ("buf", 0x402000, 4)]
}

/-- Segment whose vaddr is not page-aligned (must be rejected). -/
def imgMis : ExecImage := {
  entry := 0x401008,
  segments := #[{ vaddr := 0x401008, data := bs [0xc3], memSize := 1, exec := true }]
}

/-- Segment aligned to 0x3000, which neither vaddr nor file offset satisfy (must be rejected). -/
def imgOddAlign : ExecImage := {
  entry := 0x401000,
  segments := #[{ vaddr := 0x401000, data := bs [0xc3], memSize := 1, exec := true, align := 0x3000 }]
}

/-- Segment aligned to 0x2000 at a 0x2000-aligned address (must be accepted). -/
def imgBigAlign : ExecImage := {
  entry := 0x402000,
  segments := #[{ vaddr := 0x402000, data := bs [0xc3], memSize := 1, exec := true, align := 0x2000 }]
}

/-- Segment with p_memsz < p_filesz (must be rejected). -/
def imgShort : ExecImage := {
  entry := 0x401000,
  segments := #[{ vaddr := 0x401000, data := bs [1, 2, 3, 4], memSize := 2, write := true }]
}

/-- No segments, no symbols: only PT_GNU_STACK and the metadata sections. -/
def imgEmpty : ExecImage := { entry := 0x401000, segments := #[] }

structure Ph where
  typ : Nat
  flags : Nat
  off : Nat
  vaddr : Nat
  paddr : Nat
  filesz : Nat
  memsz : Nat
  align : Nat
  deriving BEq, Repr, Inhabited

def allPhdrs (b : ByteArray) : Array Ph :=
  ((List.range (rd16 b 56)).map (fun i =>
    let base := 64 + i * 56
    { typ := rd32 b base, flags := rd32 b (base + 4), off := rd64 b (base + 8),
      vaddr := rd64 b (base + 16), paddr := rd64 b (base + 24), filesz := rd64 b (base + 32),
      memsz := rd64 b (base + 40), align := rd64 b (base + 48) })).toArray

structure Sh where
  name : Nat
  typ : Nat
  flags : Nat
  addr : Nat
  off : Nat
  size : Nat
  link : Nat
  info : Nat
  align : Nat
  entsize : Nat
  deriving BEq, Repr, Inhabited

def shdrs (b : ByteArray) : Array Sh :=
  ((List.range (rd16 b 60)).map (fun i =>
    let base := rd64 b 40 + i * 64
    { name := rd32 b base, typ := rd32 b (base + 4), flags := rd64 b (base + 8),
      addr := rd64 b (base + 16), off := rd64 b (base + 24), size := rd64 b (base + 32),
      link := rd32 b (base + 40), info := rd32 b (base + 44), align := rd64 b (base + 48),
      entsize := rd64 b (base + 56) })).toArray

/-- NUL-terminated string at byte offset `off`. -/
def cstr (b : ByteArray) (off : Nat) : String :=
  String.mk ((List.range (b.size - off)).takeWhile (fun i => rd8 b (off + i) != 0)
    |>.map (fun i => Char.ofNat (rd8 b (off + i))))

def shName (b : ByteArray) (s : Sh) : String :=
  match (shdrs b)[rd16 b 62]? with
  | some t => cstr b (t.off + s.name)
  | none => ""

def shByName (b : ByteArray) (n : String) : Option Sh := (shdrs b).find? (fun s => shName b s == n)

def secOff (b : ByteArray) (n : String) : Nat := match shByName b n with
  | some s => s.off
  | none => 0

structure SymE where
  name : String
  info : Nat
  shndx : Nat
  value : Nat
  size : Nat
  deriving BEq, Repr, Inhabited

def symAt (b : ByteArray) (i : Nat) : SymE :=
  let base := secOff b ".symtab" + i * 24
  { name := cstr b (secOff b ".strtab" + rd32 b base), info := rd8 b (base + 4),
    shndx := rd16 b (base + 6), value := rd64 b (base + 8), size := rd64 b (base + 16) }

def group : Group := { name := "impl-w2-elfexec", cases := cases }
where
  cases : List Case := [
    eq "gstack: last phdr is PT_GNU_STACK RW" (fun _ =>
      (bytes? imgT).map (fun b => let ps := allPhdrs b; ps[ps.size - 1]?))
      (some (some { typ := 0x6474e551, flags := 6, off := 0, vaddr := 0, paddr := 0,
                    filesz := 0, memsz := 0, align := 16 })),
    eq "gstack: e_phnum counts the stack header" (fun _ => (bytes? imgT).map (fun b => rd16 b 56))
      (some 3),
    eq "shdr: e_shentsize e_shnum e_shstrndx" (fun _ =>
      (bytes? imgT).map (fun b => (rd16 b 58, rd16 b 60, rd16 b 62)))
      (some (64, 6, 5)),
    check "shdr: e_shoff 8-aligned past segment data" (fun _ =>
      (bytes? imgT).map (fun b => rd64 b 40 % 8 == 0 && rd64 b 40 >= 0x2004) == some true),
    eq "shdr: null section first" (fun _ => (bytes? imgT).map (fun b => (shdrs b)[0]!))
      (some { name := 0, typ := 0, flags := 0, addr := 0, off := 0, size := 0,
              link := 0, info := 0, align := 0, entsize := 0 }),
    eq "shdr: section names" (fun _ =>
      (bytes? imgT).map (fun b => (shdrs b).toList.map (shName b)))
      (some ["", ".text", ".data", ".symtab", ".strtab", ".shstrtab"]),
    eq "shdr: text section" (fun _ =>
      (bytes? imgT).map (fun b => (shByName b ".text").map
        (fun s => (s.typ, s.flags, s.addr, s.off, s.size, s.align))))
      (some (some (1, 6, 0x401000, 0x1000, 1, 4096))),
    eq "shdr: data section" (fun _ =>
      (bytes? imgT).map (fun b => (shByName b ".data").map
        (fun s => (s.typ, s.flags, s.addr, s.off, s.size, s.align))))
      (some (some (1, 3, 0x402000, 0x2000, 4, 4096))),
    eq "symtab: section fields" (fun _ =>
      (bytes? imgT).map (fun b => (shByName b ".symtab").map
        (fun s => (s.typ, s.size, s.link, s.info, s.align, s.entsize))))
      (some (some (2, 72, 4, 1, 8, 24))),
    eq "strtab: section and size" (fun _ =>
      (bytes? imgT).map (fun b => (shByName b ".strtab").map (fun s => (s.typ, s.size))))
      (some (some (3, 10))),
    eq "symtab: null entry then symbols" (fun _ =>
      (bytes? imgT).map (fun b => (symAt b 0, symAt b 1, symAt b 2)))
      (some ({ name := "", info := 0, shndx := 0, value := 0, size := 0 },
             { name := "main", info := 0x10, shndx := 0xfff1, value := 0x401000, size := 1 },
             { name := "buf", info := 0x10, shndx := 0xfff1, value := 0x402000, size := 4 })),
    check "layout: file ends with the section header table" (fun _ =>
      (bytes? imgT).map (fun b => b.size == rd64 b 40 + rd16 b 60 * 64) == some true),
    check "rejects: vaddr not page-aligned" (fun _ => (err? (Elf.writeExec imgMis)).isSome),
    check "rejects: p_align not satisfied by vaddr/offset" (fun _ =>
      (err? (Elf.writeExec imgOddAlign)).isSome),
    check "accepts: 0x2000-aligned segment" (fun _ => (bytes? imgBigAlign).isSome),
    check "rejects: p_memsz < p_filesz" (fun _ => (err? (Elf.writeExec imgShort)).isSome),
    eq "empty: only gnu stack and metadata sections" (fun _ =>
      (bytes? imgEmpty).map (fun b =>
        (rd16 b 56, rd16 b 60, rd16 b 62, (shdrs b).size, (shByName b ".symtab").map (·.size))))
      (some (1, 4, 3, 4, some 24)),
  ]

end Tests.Unit.Impl.W2_ELFEXEC
