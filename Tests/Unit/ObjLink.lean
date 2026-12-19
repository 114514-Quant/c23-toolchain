/-
  Tests.Unit.ObjLink — unit test group "objlink".
  Vectors for: assembling to a relocatable object (asm:), ELF64 ET_REL read/write (elfrel:),
  ELF64 ET_EXEC writer (elfexec:), ar archives (ar:), archive member extraction (resolve:)
  and link layout/relocation (link:).
  OWNER: see tasks_manifest.json (Wave 1 writes the vectors; Wave 2 implementations must pass them).
-/
import C23.Test.Unit
import C23.Elf.Rel
import C23.Elf.Exec
import C23.Link.Main
import C23.Link.Ar
import C23.Asm.Assemble

namespace Tests.Unit.ObjLink
open C23 C23.Test C23.X86

def bs : List Nat → Array UInt8 := fun l => (l.map UInt8.ofNat).toArray

/-- `some v` when the stage succeeded, `none` on error (error text checked separately). -/
def onOk {α β : Type} (f : α → β) (r : CResult α) : Option β :=
  match r with | .ok a => some (f a) | .error _ => none

/-- The diagnostic message of a failed stage, `none` on success. -/
def err? {α : Type} (r : CResult α) : Option String :=
  match r with | .ok _ => none | .error d => some d.msg

def asm (items : Array AsmItem) : CResult Obj.ObjFile := Asm.assemble "t.o" items

def r (x : Reg) : Opnd := .reg (.phys x)

def secsOf (o : Obj.ObjFile) : Array (String × Bool × Bool × Bool) :=
  o.sections.map (fun s => (s.name, s.nobits, s.write, s.exec))

def sdata (o : Obj.ObjFile) (i : Nat) : Array UInt8 := o.sections[i]!.data
def ssize (o : Obj.ObjFile) (i : Nat) : Nat := o.sections[i]!.size
def salign (o : Obj.ObjFile) (i : Nat) : Nat := o.sections[i]!.align

def srel (o : Obj.ObjFile) (i : Nat) : Array (Nat × Obj.RelocType × String × Int) :=
  o.sections[i]!.relocs.map (fun r => (r.offset, r.type, r.sym, r.addend))

def sym? (o : Obj.ObjFile) (n : String) : Option (Option Nat × Nat × Nat × Obj.SymBind × Obj.SymKind) :=
  o.symbols.find? (·.name == n) |>.map (fun s => (s.sec, s.value, s.size, s.bind, s.kind))

/-- Expected value builder for `sym?` comparisons. -/
def symE (sec : Option Nat) (v sz : Nat) (b : Obj.SymBind) (k : Obj.SymKind) :
    Option (Option Nat × Nat × Nat × Obj.SymBind × Obj.SymKind) := some (sec, v, sz, b, k)

/-! ### asm: assembling to a relocatable object -/

def asmCases : List Case := [
  eq "asm: default sections" (fun _ => onOk secsOf (asm #[]))
    (some #[( ".text", false, false, true), (".data", false, true, false),
            (".rodata", false, false, false), (".bss", true, true, false)]),
  eq "asm: empty text" (fun _ => onOk (sdata · 0) (asm #[])) (some (bs [])),
  eq "asm: text bytes" (fun _ => onOk (sdata · 0)
    (asm #[.instr (.alu .add .w64 (r .rax) (.imm 1)), .instr .ret]))
    (some (bs [0x48, 0x83, 0xc0, 0x01, 0xc3])),
  eq "asm: data bytes" (fun _ => onOk (sdata · 1)
    (asm #[.section .data, .data (.bytes (bs [1, 2, 3]))]))
    (some (bs [1, 2, 3])),
  eq "asm: rodata not writable" (fun _ => onOk (secsOf · |>.get? 2)
    (asm #[.section .rodata, .data (.bytes (bs [9]))]))
    (some (".rodata", false, false, false)),
  eq "asm: bss size" (fun _ => onOk (fun o => (ssize o 3, sdata o 3))
    (asm #[.section .bss, .data (.zero 16)]))
    (some (16, bs [])),
  eq "asm: bss label value" (fun _ => onOk (fun o => sym? o "end")
    (asm #[.section .bss, .data (.zero 4), .label "end"]))
    (symE (some 3) 4 0 Obj.SymBind.local Obj.SymKind.notype),
  eq "asm: globl symbol" (fun _ => onOk (fun o => sym? o "main")
    (asm #[.label "main", .instr .ret, .globl "main", .symType "main" .func, .symSize "main" 1]))
    (symE (some 0) 0 1 Obj.SymBind.global Obj.SymKind.func),
  eq "asm: local label not emitted" (fun _ => onOk (fun o => (sym? o ".L1").isNone)
    (asm #[.label ".L1", .instr .ret]))
    (some true),
  eq "asm: weak symbol" (fun _ => onOk (fun o => sym? o "w")
    (asm #[.weak "w", .label "w", .instr .ret]))
    (symE (some 0) 0 0 Obj.SymBind.weak Obj.SymKind.notype),
  eq "asm: local call resolved inline" (fun _ => onOk (fun o => (sdata o 0, srel o 0))
    (asm #[.label "f", .instr .ret, .label "main", .instr (.call (.sym "f")), .globl "main"]))
    (some (bs [0xc3, 0xe8, 0xfa, 0xff, 0xff, 0xff], #[])),
  eq "asm: external call relocation" (fun _ => onOk (fun o => (sdata o 0, srel o 0))
    (asm #[.instr (.call (.sym "ext"))]))
    (some (bs [0xe8, 0, 0, 0, 0], #[(1, Obj.RelocType.plt32, "ext", -4)])),
  eq "asm: external call undefined symbol" (fun _ => onOk (fun o => sym? o "ext")
    (asm #[.instr (.call (.sym "ext"))]))
    (symE none 0 0 Obj.SymBind.global Obj.SymKind.notype),
  eq "asm: undefined symbol emitted once" (fun _ => onOk
    (fun o => (o.symbols.filter (fun s => s.name == "ext")).size)
    (asm #[.instr (.call (.sym "ext")), .instr (.call (.sym "ext"))]))
    (some 1),
  eq "asm: quad relocation" (fun _ => onOk (fun o => (sdata o 1, srel o 1))
    (asm #[.section .data, .data (.addr "ext" 0 8)]))
    (some (bs [0, 0, 0, 0, 0, 0, 0, 0], #[(0, Obj.RelocType.abs64, "ext", 0)])),
  eq "asm: quad addend and long size" (fun _ => onOk (fun o => (ssize o 1, srel o 1))
    (asm #[.section .data, .data (.addr "ext" 16 8), .data (.addr "ext" 0 4)]))
    (some (12, #[(0, Obj.RelocType.abs64, "ext", 16), (8, Obj.RelocType.abs32, "ext", 0)])),
  eq "asm: rip-relative lea relocation" (fun _ => onOk (fun o => (sdata o 0, srel o 0))
    (asm #[.instr (.lea .w64 (.phys .rax) { base := .rip, sym := some "msg" })]))
    (some (bs [0x48, 0x8d, 0x05, 0, 0, 0, 0], #[(3, Obj.RelocType.pc32, "msg", -4)])),
  eq "asm: absolute mov relocation" (fun _ => onOk (fun o => (sdata o 0, srel o 0))
    (asm #[.instr (.mov .w32 (r .rax) (.mem { sym := some "ext" }))]))
    (some (bs [0x8b, 0x04, 0x25, 0, 0, 0, 0], #[(3, Obj.RelocType.abs32s, "ext", 0)])),
  eq "asm: cross-section local label" (fun _ => onOk (fun o => srel o 0)
    (asm #[.section .rodata, .label "msg", .data (.bytes (bs [7])),
          .section .text, .instr (.lea .w64 (.phys .rax) { base := .rip, sym := some "msg" })]))
    (some #[(3, Obj.RelocType.pc32, ".rodata", -4)]),
  eq "asm: jmp local resolved" (fun _ => onOk (fun o => sdata o 0)
    (asm #[.label "main", .instr (.jmp (.sym "f")), .instr .ret, .label "f", .instr .ret,
          .globl "main"]))
    (some (bs [0xeb, 0x01, 0xc3, 0xc3])),
  eq "asm: jcc local resolved" (fun _ => onOk (fun o => sdata o 0)
    (asm #[.label "main", .instr (.jcc .e "f"), .instr .ret, .label "f", .instr .ret,
          .globl "main"]))
    (some (bs [0x74, 0x01, 0xc3, 0xc3])),
  eq "asm: align text pads with nop" (fun _ => onOk (fun o => ((sdata o 0).size, (sdata o 0)[0]!, salign o 0))
    (asm #[.instr .ret, .align 8]))
    (some (8, 0xc3, 8)),
  eq "asm: align data pads with zero" (fun _ => onOk (fun o => (sdata o 1, salign o 1))
    (asm #[.section .data, .data (.bytes (bs [1, 2, 3])), .align 8]))
    (some (bs [1, 2, 3, 0, 0, 0, 0, 0], 8)),
]

/-! ## ELF64 byte-array helpers (little-endian readers, section/symbol/rela table parsers) -/

def rd8 (b : ByteArray) (i : Nat) : Nat := (b.get! i).toNat
def rd16 (b : ByteArray) (i : Nat) : Nat := rd8 b i + 256 * rd8 b (i + 1)
def rd32 (b : ByteArray) (i : Nat) : Nat := rd16 b i + 65536 * rd16 b (i + 2)
def rd64 (b : ByteArray) (i : Nat) : Nat := rd32 b i + 4294967296 * rd32 b (i + 4)

/-- Interpret a 64-bit little-endian field as a signed integer. -/
def i64 (v : Nat) : Int :=
  if v >= 0x8000000000000000 then Int.ofNat v - 0x10000000000000000 else Int.ofNat v

structure Shdr where
  nameOff : Nat
  typ : Nat
  flags : Nat
  addr : Nat
  offset : Nat
  size : Nat
  link : Nat
  info : Nat
  deriving Repr, BEq, Inhabited

def shdrAt (b : ByteArray) (i : Nat) : Shdr :=
  let base := rd64 b 40 + i * 64
  { nameOff := rd32 b base, typ := rd32 b (base + 4), flags := rd64 b (base + 8),
    addr := rd64 b (base + 16), offset := rd64 b (base + 24), size := rd64 b (base + 32),
    link := rd32 b (base + 40), info := rd32 b (base + 44) }

def shdrCount (b : ByteArray) : Nat := rd16 b 60

def cstr (b : ByteArray) (off : Nat) : String :=
  let bytes := (List.range (b.size - off)).map (fun i => rd8 b (off + i))
  String.mk ((bytes.takeWhile (· != 0)).map Char.ofNat)

def shName (b : ByteArray) (s : Shdr) : String :=
  cstr b ((shdrAt b (rd16 b 62)).offset + s.nameOff)

def shdrList (b : ByteArray) : Array Shdr := ((List.range (shdrCount b)).map (shdrAt b)).toArray

def shByName (b : ByteArray) (n : String) : Option Shdr :=
  (shdrList b).find? (fun s => shName b s == n)

structure SymE where
  name : String
  info : Nat
  shndx : Nat
  value : Nat
  size : Nat
  deriving Repr, BEq

def symEs (b : ByteArray) : Array SymE :=
  match shByName b ".symtab" with
  | none => #[]
  | some st =>
    let strtab := shdrAt b st.link
    ((List.range (st.size / 24)).map (fun i =>
      let off := st.offset + i * 24
      { name := cstr b (strtab.offset + rd32 b off), info := rd8 b (off + 4),
        shndx := rd16 b (off + 6), value := rd64 b (off + 8), size := rd64 b (off + 16) : SymE })).toArray

def elfSym? (b : ByteArray) (n : String) : Option SymE := (symEs b).find? (·.name == n)

def symIdx? (b : ByteArray) (n : String) : Option Nat :=
  (symEs b).findIdx? (fun s => s.name == n)

structure RelaE where
  offset : Nat
  info : Nat
  addend : Int
  deriving Repr, BEq

def relaEs (b : ByteArray) (sec : String) : Array RelaE :=
  match shByName b sec with
  | none => #[]
  | some st =>
    ((List.range (st.size / 24)).map (fun i =>
      let off := st.offset + i * 24
      { offset := rd64 b off, info := rd64 b (off + 8),
        addend := i64 (rd64 b (off + 16)) : RelaE })).toArray

/-! ### elfrel: ELF64 ET_REL writer and reader -/

/-- Canonical test object: .text (5 bytes, one plt32 reloc at 1) + .data (4 bytes), four symbols. -/
def o1 : Obj.ObjFile := {
  name := "t.o",
  sections := #[
    { name := ".text", exec := true, data := bs [0xc3, 0, 0, 0, 0], size := 5,
      relocs := #[{ offset := 1, type := .plt32, sym := "ext", addend := -4 }] },
    { name := ".data", write := true, data := bs [1, 2, 3, 4], size := 4 }
  ],
  symbols := #[
    { name := ".text", sec := some 0, bind := .local, kind := .section },
    { name := ".data", sec := some 1, bind := .local, kind := .section },
    { name := "main", sec := some 0, size := 1, bind := .global, kind := .func },
    { name := "ext", sec := none, bind := .global, kind := .notype }
  ]
}

/-- Normalised comparison of an object: sections in order, symbols sorted by name. -/
def normSecs (o : Obj.ObjFile) :
    Array (String × Bool × Bool × Bool × Nat × Array UInt8 × Nat × Array (Nat × Obj.RelocType × String × Int)) :=
  o.sections.map (fun s => (s.name, s.nobits, s.write, s.exec, s.align, s.data, s.size,
    s.relocs.map (fun r => (r.offset, r.type, r.sym, r.addend))))

def normSyms (o : Obj.ObjFile) :
    Array (String × Option Nat × Nat × Nat × Obj.SymBind × Obj.SymKind) :=
  (o.symbols.map (fun s => (s.name, s.sec, s.value, s.size, s.bind, s.kind))).qsort
    (fun a b => decide (a.1 ≤ b.1))

def rt (o : Obj.ObjFile) : CResult Obj.ObjFile := do
  let b ← Elf.writeRel o
  Elf.readRel o.name b

def elfrelCases : List Case := [
  eq "elfrel: magic" (fun _ => onOk (fun b => (rd8 b 0, rd8 b 1, rd8 b 2, rd8 b 3)) (Elf.writeRel o1))
    (some (0x7f, 0x45, 0x4c, 0x46)),
  eq "elfrel: ei class data version" (fun _ => onOk (fun b => (rd8 b 4, rd8 b 5, rd8 b 6)) (Elf.writeRel o1))
    (some (2, 1, 1)),
  eq "elfrel: e_type ET_REL" (fun _ => onOk (fun b => rd16 b 16) (Elf.writeRel o1)) (some 1),
  eq "elfrel: e_machine EM_X86_64" (fun _ => onOk (fun b => rd16 b 18) (Elf.writeRel o1)) (some 62),
  eq "elfrel: e_version and entry" (fun _ => onOk (fun b => (rd32 b 20, rd64 b 24)) (Elf.writeRel o1))
    (some (1, 0)),
  eq "elfrel: no program headers" (fun _ => onOk (fun b => (rd64 b 32, rd16 b 56)) (Elf.writeRel o1))
    (some (0, 0)),
  eq "elfrel: ehdr and shdr sizes" (fun _ => onOk (fun b => (rd16 b 52, rd16 b 58)) (Elf.writeRel o1))
    (some (64, 64)),
  eq "elfrel: null section header" (fun _ => onOk (fun b => (shdrAt b 0).typ) (Elf.writeRel o1)) (some 0),
  eq "elfrel: shstrndx names shstrtab" (fun _ => onOk
    (fun b => shName b (shdrAt b (rd16 b 62))) (Elf.writeRel o1)) (some ".shstrtab"),
  eq "elfrel: text section header" (fun _ => onOk
    (fun b => (shByName b ".text").map (fun s => (s.typ, s.flags, s.addr, s.size))) (Elf.writeRel o1))
    (some (some (1, 6, 0, 5))),
  eq "elfrel: text data byte" (fun _ => onOk
    (fun b => (shByName b ".text").map (fun s => (b.get! s.offset).toNat)) (Elf.writeRel o1))
    (some (some 0xc3)),
  eq "elfrel: data section header" (fun _ => onOk
    (fun b => (shByName b ".data").map (fun s => (s.typ, s.flags, s.size))) (Elf.writeRel o1))
    (some (some (1, 3, 4))),
  eq "elfrel: symtab section" (fun _ => onOk
    (fun b => (shByName b ".symtab").map (fun s => (s.typ, shName b (shdrAt b s.link)))) (Elf.writeRel o1))
    (some (some (2, ".strtab"))),
  eq "elfrel: symtab locals first" (fun _ => onOk
    (fun b => match (symEs b)[1]? with | some e => e.info < 16 | none => false) (Elf.writeRel o1))
    (some true),
  eq "elfrel: symtab main entry" (fun _ => onOk
    (fun b => (elfSym? b "main").map (fun e => (e.info, shName b (shdrAt b e.shndx), e.value, e.size)))
    (Elf.writeRel o1))
    (some (some (0x12, ".text", 0, 1))),
  eq "elfrel: symtab ext entry" (fun _ => onOk
    (fun b => (elfSym? b "ext").map (fun e => (e.info, e.shndx, e.value, e.size))) (Elf.writeRel o1))
    (some (some (0x10, 0, 0, 0))),
  eq "elfrel: rela.text section" (fun _ => onOk
    (fun b => (shByName b ".rela.text").map
      (fun s => (s.typ, shName b (shdrAt b s.link), shName b (shdrAt b s.info)))) (Elf.writeRel o1))
    (some (some (4, ".symtab", ".text"))),
  eq "elfrel: rela entry" (fun _ => onOk
    (fun b => match (relaEs b ".rela.text")[0]?, symIdx? b "ext" with
      | some r, some i => some (r.offset, r.info == (i * 4294967296 + 4), r.addend)
      | _, _ => none) (Elf.writeRel o1))
    (some (some (1, true, -4))),
  eq "elfrel: no rela section" (fun _ => onOk (fun b => ((shByName b ".rela.data").map (·.size)).getD 0 == 0) (Elf.writeRel o1)) (some true),
  eq "elfrel: roundtrip text+data" (fun _ => onOk (fun o => (normSecs o, normSyms o)) (rt o1))
    (some (normSecs o1, normSyms o1)),
]

/-! ### elfexec: ELF64 ET_EXEC writer -/

structure Phdr where
  typ : Nat
  flags : Nat
  offset : Nat
  vaddr : Nat
  paddr : Nat
  filesz : Nat
  memsz : Nat
  align : Nat
  deriving Repr, BEq, Inhabited

def phdrAt (b : ByteArray) (i : Nat) : Phdr :=
  let base := 64 + i * 56
  { typ := rd32 b base, flags := rd32 b (base + 4), offset := rd64 b (base + 8),
    vaddr := rd64 b (base + 16), paddr := rd64 b (base + 24), memsz := rd64 b (base + 40),
    filesz := rd64 b (base + 32), align := rd64 b (base + 48) }





def loadPhdrs (b : ByteArray) : Array Phdr :=
  ((List.range (rd16 b 56)).map (phdrAt b)).toArray.filter (fun p => p.typ == 1)

def phdrTuple (p : Phdr) : Nat × Nat × Nat × Nat × Nat × Nat :=
  (p.typ, p.flags, p.offset, p.vaddr, p.memsz, p.filesz)

def byteAt (b : ByteArray) (i : Nat) : Nat := rd8 b i

/-- Image with a segment below the minimum load address (must be rejected). -/
def imgLow : Obj.ExecImage := {
  entry := 0x400000,
  segments := #[{ vaddr := 0x400000, data := bs [0xc3], memSize := 1, exec := true }]
}

/-- Two-segment image: R+X text at 0x401000 (5 bytes), R+W data at 0x402000 (4 bytes, 20 bss). -/
def img1 : Obj.ExecImage := {
  entry := 0x401000,
  segments := #[
    { vaddr := 0x401000, data := bs [0xc3, 0x90, 0x90, 0x90, 0x90], memSize := 5, exec := true },
    { vaddr := 0x402000, data := bs [1, 2, 3, 4], memSize := 20, write := true }
  ]
}

def elfexecCases : List Case := [
  eq "elfexec: magic" (fun _ => onOk (fun b => (rd8 b 0, rd8 b 1, rd8 b 2, rd8 b 3)) (Elf.writeExec img1))
    (some (0x7f, 0x45, 0x4c, 0x46)),
  eq "elfexec: ei class data version" (fun _ => onOk (fun b => (rd8 b 4, rd8 b 5, rd8 b 6)) (Elf.writeExec img1))
    (some (2, 1, 1)),
  eq "elfexec: e_type ET_EXEC" (fun _ => onOk (fun b => rd16 b 16) (Elf.writeExec img1)) (some 2),
  eq "elfexec: e_machine" (fun _ => onOk (fun b => rd16 b 18) (Elf.writeExec img1)) (some 62),
  eq "elfexec: e_entry" (fun _ => onOk (fun b => rd64 b 24) (Elf.writeExec img1)) (some 0x401000),
  eq "elfexec: phoff ehdr phentsize" (fun _ => onOk (fun b => (rd64 b 32, rd16 b 52, rd16 b 54)) (Elf.writeExec img1))
    (some (64, 64, 56)),
  eq "elfexec: one PT_LOAD per segment" (fun _ => onOk (fun b => (loadPhdrs b).size) (Elf.writeExec img1))
    (some 2),
  eq "elfexec: text phdr" (fun _ => onOk (fun b => phdrTuple (loadPhdrs b)[0]!) (Elf.writeExec img1))
    (some (1, 5, 0x1000, 0x401000, 5, 5)),
  eq "elfexec: data phdr" (fun _ => onOk (fun b => phdrTuple (loadPhdrs b)[1]!) (Elf.writeExec img1))
    (some (1, 6, 0x2000, 0x402000, 20, 4)),
  eq "elfexec: text bytes at offset" (fun _ => onOk (fun b => byteAt b 0x1000) (Elf.writeExec img1))
    (some 0xc3),
  eq "elfexec: data bytes at offset" (fun _ => onOk (fun b => byteAt b 0x2000) (Elf.writeExec img1))
    (some 1),
  eq "elfexec: rejects segment below base" (fun _ => (err? (Elf.writeExec imgLow)).isSome) true,
]

/-! ### ar: static archives -/

def arStr (s : String) : Array UInt8 := (s.toList.map (fun c => UInt8.ofNat c.toNat)).toArray

/-- 60-byte ar member header: name[16] mtime[12] uid[6] gid[6] mode[8] size[10] fmag[2]. -/
def arHdr (name : String) (size : Nat) : Array UInt8 :=
  let pad (st : String) (n : Nat) : String := st ++ String.mk (List.replicate (n - st.length) ' ')
  arStr (pad name 16 ++ pad "0" 12 ++ pad "0" 6 ++ pad "0" 6 ++ pad "0" 8 ++ pad (toString size) 10 ++ "`\n")

def arMem (name : String) (data : Array UInt8) : Array UInt8 :=
  arHdr name data.size ++ (if data.size % 2 == 0 then data else data ++ arStr "\n")

def ar1 : ByteArray := { data := arStr "!<arch>\n" ++ arMem "a.o/" (arStr "abc") }

def ar2 : ByteArray := { data := arStr "!<arch>\n" ++ (arMem "a.o/" (arStr "ab") ++ arMem "b.o/" (arStr "xyzw")) }
def arSym : ByteArray := { data := arStr "!<arch>\n" ++ (arMem "/" (Array.mkArray 4 0) ++ arMem "b.o" (arStr "xy")) }
def arLong : ByteArray := { data := arStr "!<arch>\n" ++ (arMem "//" (arStr "long_name.o/\n") ++ arMem "/0" (arStr "xy")) }
def arEmpty : ByteArray := { data := arStr "!<arch>\n" }
def arTrunc : ByteArray := { data := arStr "!<arch>\n" ++ arHdr "a.o/" 100 ++ arStr "abc" }

def errReal {a : Type} (r : CResult a) : Bool :=
  match err? r with
  | some m => !(m.startsWith "not implemented")
  | none => false

def memsOf (r : CResult (Array (String × ByteArray))) : Option (Array (String × Array UInt8)) :=
  (r.map (fun a => a.map (fun m => (m.1, m.2.data)))).toOption



def arCases : List Case := [
  eq "ar: read single member" (fun _ => memsOf (Link.readArchive ar1)) (some #[("a.o", arStr "abc")]),
  eq "ar: write magic" (fun _ => Link.writeArchive #[] #[] |>.data.toList.take 8) [0x21, 0x3c, 0x61, 0x72, 0x63, 0x68, 0x3e, 0x0a],
  eq "ar: two members" (fun _ => memsOf (Link.readArchive ar2)) (some #[("a.o", arStr "ab"), ("b.o", arStr "xyzw")]),
  eq "ar: symbol index skipped" (fun _ => memsOf (Link.readArchive arSym)) (some #[("b.o", arStr "xy")]),
  eq "ar: long name table" (fun _ => memsOf (Link.readArchive arLong)) (some #[("long_name.o", arStr "xy")]),
  eq "ar: empty archive" (fun _ => memsOf (Link.readArchive arEmpty)) (some #[]),
  eq "ar: write roundtrip" (fun _ => memsOf (Link.readArchive (Link.writeArchive #[("x.o", ({ data := arStr "hi" } : ByteArray))] #[]))) (some #[("x.o", arStr "hi")]),
  eq "ar: write long name roundtrip" (fun _ => memsOf (Link.readArchive (Link.writeArchive #[("very_long_name.o", ({ data := arStr "hi" } : ByteArray))] #[]))) (some #[("very_long_name.o", arStr "hi")]),
  eq "ar: write two members roundtrip" (fun o => memsOf (Link.readArchive (Link.writeArchive #[("a.o", { data := arStr "hi" }), ("b.o", { data := arStr "yo" })] #[]))) (some #[("a.o", arStr "hi"), ("b.o", arStr "yo")]),
  check "ar: truncated member rejected" (fun _ => errReal (Link.readArchive arTrunc))
]

/-! ### resolve: archive member extraction -/

/-- Object with `defs` (defined globals) and `undefs` (undefined references). -/
def mko (name : String) (defs : List String) (undefs : List String) : Obj.ObjFile :=
  { name := name,
    sections := #[{ name := ".text", exec := true, data := #[0xc3], size := 1 }],
    symbols := (defs.map (fun n => ({ name := n, sec := some 0 } : Obj.Symbol))).toArray ++
      (undefs.map (fun n => ({ name := n, sec := none } : Obj.Symbol))).toArray }

def objNames (r : CResult (Array Obj.ObjFile)) : Option (Array String) :=
  match r with
  | .ok os => some ((os.map (fun o => o.name)).qsort (fun a b => a < b))
  | .error _ => none

def objNamesRaw (r : CResult (Array Obj.ObjFile)) : Option (Array String) :=
  match r with
  | .ok os => some (os.map (fun o => o.name))
  | .error _ => none

def lib1 : Link.Archive := { name := "lib.a", members := #[mko "m1.o" ["f"] [], mko "m2.o" ["g"] []] }

def resolveCases : List Case := [
  eq "resolve: no archives" (fun _ => objNames (Link.selectObjects #[mko "b.o" [] [], mko "a.o" [] []] #[])) (some #["a.o", "b.o"]),
  eq "resolve: inputs kept in order" (fun _ => objNamesRaw (Link.selectObjects #[mko "b.o" [] [], mko "a.o" [] []] #[])) (some #["b.o", "a.o"]),
  eq "resolve: empty archive ignored" (fun _ => objNames (Link.selectObjects #[mko "a.o" [] []] #[{ name := "e.a", members := #[] }])) (some #["a.o"]),
  eq "resolve: needed member pulled" (fun _ => objNames (Link.selectObjects #[mko "a.o" [] ["f"]] #[lib1])) (some #["a.o", "m1.o"]),
  eq "resolve: unneeded member skipped" (fun _ => objNames (Link.selectObjects #[mko "a.o" [] []] #[lib1])) (some #["a.o"]),
  eq "resolve: satisfied ref not pulled" (fun _ => objNames (Link.selectObjects #[mko "a.o" ["f"] []] #[lib1])) (some #["a.o"]),
  eq "resolve: first member wins" (fun _ => objNames (Link.selectObjects #[mko "a.o" [] ["f"]] #[{ name := "l.a", members := #[mko "m1.o" ["f"] [], mko "m2.o" ["f"] []] }])) (some #["a.o", "m1.o"]),
  eq "resolve: chained pull" (fun _ => objNames (Link.selectObjects #[mko "a.o" [] ["f"]] #[{ name := "l.a", members := #[mko "m1.o" ["f"] ["g"], mko "m2.o" ["g"] []] }])) (some #["a.o", "m1.o", "m2.o"]),
  eq "resolve: two members needed" (fun _ => objNames (Link.selectObjects #[mko "a.o" [] ["f", "g"]] #[lib1])) (some #["a.o", "m1.o", "m2.o"]),
  eq "resolve: second archive used" (fun _ => objNames (Link.selectObjects #[mko "a.o" [] ["h"]] #[lib1, { name := "l2.a", members := #[mko "m3.o" ["h"] []] }])) (some #["a.o", "m3.o"]),
  eq "resolve: member for second object" (fun _ => objNames (Link.selectObjects #[mko "a.o" [] [], mko "b.o" [] ["f"]] #[lib1])) (some #["a.o", "b.o", "m1.o"]),
  eq "resolve: chain across archives" (fun _ => objNames (Link.selectObjects #[mko "a.o" [] ["f"]] #[{ name := "l1.a", members := #[mko "m1.o" ["f"] ["g"]] }, { name := "l2.a", members := #[mko "m3.o" ["g"] []] }])) (some #["a.o", "m1.o", "m3.o"])
]


/-! ### link: layout, symbol resolution and relocation -/

/-- Look up a symbol address in the linked image's symbol table. -/
def imgSym (img : Obj.ExecImage) (n : String) : Option Nat :=
  img.symbols.find? (fun s => s.1 == n) |>.map (fun s => s.2.1)

/-- Entry point and segment bytes, for whole-image comparisons. -/
def imgShape (i : Obj.ExecImage) : Nat × Array (Array UInt8) :=
  (i.entry, i.segments.map (fun s => s.data))

def segBytes (img : Obj.ExecImage) (i : Nat) : Array UInt8 := img.segments[i]!.data

/-- `n` bytes of `b` starting at `i`. -/
def sub (b : Array UInt8) (i n : Nat) : Array UInt8 := (Array.range n).map (fun k => b.get! (i + k))

/-- a.o: one 12-byte .text with an abs64 and a pc32 relocation on the external `ext`. -/
def loA : Obj.ObjFile := {
  name := "a.o",
  sections := #[
    { name := ".text", exec := true, size := 12,
      data := Array.mkArray 12 0x90,
      relocs := #[{ offset := 0, type := .abs64, sym := "ext", addend := 0 },
                  { offset := 8, type := .pc32, sym := "ext", addend := -4 }] }
  ],
  symbols := #[{ name := "_start", sec := some 0 }, { name := "ext", sec := none }] }

/-- b.o: defines `ext` at .text+0. -/
def loB : Obj.ObjFile := {
  name := "b.o",
  sections := #[{ name := ".text", exec := true, size := 4, data := Array.mkArray 4 0x90 }],
  symbols := #[{ name := "ext", sec := some 0 }] }

/-- b2.o: self-contained; `_start` is the second symbol, at .text+4. -/
def loB2 : Obj.ObjFile := {
  name := "b2.o",
  sections := #[{ name := ".text", exec := true, size := 8, data := Array.mkArray 8 0x90 }],
  symbols := #[{ name := "ext", sec := some 0 }, { name := "_start", sec := some 0, value := 4 }] }

/-- c.o: .text plus 8 zero bytes of .rodata. -/
def loC : Obj.ObjFile := {
  name := "c.o",
  sections := #[{ name := ".text", exec := true, size := 4, data := Array.mkArray 4 0x90 },
                { name := ".rodata", size := 8, data := Array.mkArray 8 0 }],
  symbols := #[{ name := "_start", sec := some 0 }] }

/-- d.o: .text, 4 bytes of .data and 16 bytes of 16-aligned .bss; `buf` sits at .bss+4. -/
def loD : Obj.ObjFile := {
  name := "d.o",
  sections := #[{ name := ".text", exec := true, size := 4, data := bs [0x90, 0x90, 0x90, 0x90] },
                { name := ".data", write := true, size := 4, data := bs [1, 2, 3, 4] },
                { name := ".bss", nobits := true, write := true, size := 16, align := 16 }],
  symbols := #[{ name := "_start", sec := some 0 }, { name := "buf", sec := some 2, value := 4 }] }

/-- e.o / f.o: f.o's .text is 8-byte aligned, leaving a 4-byte gap after e.o's. -/
def loE : Obj.ObjFile := {
  name := "e.o",
  sections := #[{ name := ".text", exec := true, size := 4, data := Array.mkArray 4 0x90 }],
  symbols := #[] }

def loF : Obj.ObjFile := {
  name := "f.o",
  sections := #[{ name := ".text", exec := true, size := 4, align := 8, data := bs [0xc3, 0xc3, 0xc3, 0xc3] }],
  symbols := #[{ name := "_start", sec := some 0 }, { name := "ext", sec := some 0 }] }

/-- g.o defines weak `s`; h.o defines strong `s`. -/
def loG : Obj.ObjFile := {
  name := "g.o",
  sections := #[{ name := ".text", exec := true, size := 4, data := Array.mkArray 4 0x90 }],
  symbols := #[{ name := "s", sec := some 0, bind := .weak }, { name := "_start", sec := some 0 }] }

def loH : Obj.ObjFile := {
  name := "h.o",
  sections := #[{ name := ".text", exec := true, size := 4, data := Array.mkArray 4 0x90 }],
  symbols := #[{ name := "s", sec := some 0 }] }

/-- i.o: relocation on an undefined weak symbol. -/
def loI : Obj.ObjFile := {
  name := "i.o",
  sections := #[
    { name := ".text", exec := true, size := 8, data := Array.mkArray 8 0xff,
      relocs := #[{ offset := 0, type := .abs64, sym := "w", addend := 0 }] }
  ],
  symbols := #[{ name := "w", sec := none, bind := .weak }, { name := "_start", sec := some 0 }] }

/-- j.o: abs32, abs32s and plt32 relocations on `e` (at .text+4). -/
def loJ : Obj.ObjFile := {
  name := "j.o",
  sections := #[
    { name := ".text", exec := true, size := 12, data := Array.mkArray 12 0,
      relocs := #[{ offset := 0, type := .abs32, sym := "e", addend := 0 },
                  { offset := 4, type := .abs32s, sym := "e", addend := 0 },
                  { offset := 8, type := .plt32, sym := "e", addend := -4 }] }
  ],
  symbols := #[{ name := "e", sec := some 0, value := 4 }, { name := "_start", sec := some 0 }] }

/-- k.o: pc32 relocation with a negative addend. -/
def loK : Obj.ObjFile := {
  name := "k.o",
  sections := #[
    { name := ".text", exec := true, size := 8, data := Array.mkArray 8 0,
      relocs := #[{ offset := 0, type := .pc32, sym := "e", addend := -8 }] }
  ],
  symbols := #[{ name := "e", sec := some 0, value := 4 }, { name := "_start", sec := some 0 }] }

/-- l.o: abs64 relocation with a nonzero addend. -/
def loL : Obj.ObjFile := {
  name := "l.o",
  sections := #[
    { name := ".text", exec := true, size := 8, data := Array.mkArray 8 0,
      relocs := #[{ offset := 0, type := .abs64, sym := "e", addend := 16 }] }
  ],
  symbols := #[{ name := "e", sec := some 0, value := 4 }, { name := "_start", sec := some 0 }] }

/-- m.o: relocation on a local symbol. -/
def loM : Obj.ObjFile := {
  name := "m.o",
  sections := #[
    { name := ".text", exec := true, size := 8, data := Array.mkArray 8 0,
      relocs := #[{ offset := 0, type := .abs64, sym := "loc", addend := 0 }] }
  ],
  symbols := #[{ name := "loc", sec := some 0, value := 4, bind := .local }, { name := "_start", sec := some 0 }] }

/-- n.o: relocation on the `.rodata` section symbol. -/
def loN : Obj.ObjFile := {
  name := "n.o",
  sections := #[
    { name := ".text", exec := true, size := 8, data := Array.mkArray 8 0,
      relocs := #[{ offset := 0, type := .abs64, sym := ".rodata", addend := 0 }] },
    { name := ".rodata", size := 8, data := Array.mkArray 8 0 }
  ],
  symbols := #[{ name := ".rodata", sec := some 1, bind := .local, kind := .section }, { name := "_start", sec := some 0 }] }

def linkCases : List Case := [
  eq "link: entry address" (fun _ => onOk (·.entry) (Link.link {} #[loA, loB])) (some 0x401000),
  eq "link: single text segment" (fun _ => (onOk (fun i => i.segments.size) (Link.link {} #[loA, loB]))) (some 1),
  eq "link: text segment executable" (fun _ => (onOk (fun i => i.segments[0]!.exec) (Link.link {} #[loA, loB]))) (some true),
  eq "link: text bytes relocated" (fun _ => (onOk (fun i => segBytes i 0) (Link.link {} #[loA, loB])))
    (some (bs [0x0c, 0x10, 0x40, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x90, 0x90, 0x90, 0x90])),
  eq "link: symbol addresses" (fun _ => (onOk (fun i => (imgSym i "_start", imgSym i "ext")) (Link.link {} #[loA, loB])))
    (some (some 0x401000, some 0x40100c)),
  eq "link: entry symbol not first" (fun _ => (onOk (·.entry) (Link.link {} #[loB2]))) (some 0x401004),
  eq "link: undefined reference rejected" (fun _ => (err? (Link.link {} #[loA])).isSome) true,
  eq "link: duplicate definition rejected" (fun _ => (err? (Link.link {} #[loB, loB])).isSome) true,
  eq "link: duplicate definition is real" (fun _ => errReal (Link.link {} #[loB, loB])) true,
  eq "link: missing entry rejected" (fun _ => (err? (Link.link {} #[loB])).isSome) true,
  eq "link: rodata segment" (fun _ => (onOk (fun i => (i.segments.size, i.segments[1]!.vaddr)) (Link.link {} #[loC]))) (some (2, 0x402000)),
  eq "link: rodata bytes" (fun _ => (onOk (fun i => segBytes i 1) (Link.link {} #[loC]))) (some (bs [0,0,0,0,0,0,0,0])),
  eq "link: rodata not writable" (fun _ => (onOk (fun i => i.segments[1]!.write) (Link.link {} #[loC]))) (some false),
  eq "link: data segment" (fun _ => (onOk (fun i => (i.segments[1]!.vaddr, i.segments[1]!.data, i.segments[1]!.write)) (Link.link {} #[loD])))
    (some (0x402000, bs [1, 2, 3, 4], true)),
  eq "link: bss extends memory size" (fun _ => (onOk (fun i => i.segments[1]!.memSize) (Link.link {} #[loD]))) (some 32),
  eq "link: bss symbol address" (fun _ => (onOk (fun i => imgSym i "buf") (Link.link {} #[loD]))) (some (some 0x402014)),
  eq "link: alignment padding" (fun _ => (onOk (fun i => ((segBytes i 0).size, sub (segBytes i 0) 8 4)) (Link.link {} #[loE, loF]))) (some (12, bs [0xc3, 0xc3, 0xc3, 0xc3])),
  eq "link: aligned symbol address" (fun _ => (onOk (fun i => imgSym i "ext") (Link.link {} #[loE, loF]))) (some (some 0x401008)),
  eq "link: strong overrides weak" (fun _ => (onOk (fun i => imgSym i "s") (Link.link {} #[loG, loH]))) (some (some 0x401004)),
  eq "link: undefined weak resolves to 0" (fun _ => (onOk (fun i => segBytes i 0) (Link.link {} #[loI]))) (some (bs [0,0,0,0,0,0,0,0])),
  eq "link: abs32 relocation" (fun _ => (onOk (fun i => sub (segBytes i 0) 0 4) (Link.link {} #[loJ]))) (some (bs [0x04, 0x10, 0x40, 0x00])),
  eq "link: abs32s relocation" (fun _ => (onOk (fun i => sub (segBytes i 0) 4 4) (Link.link {} #[loJ]))) (some (bs [0x04, 0x10, 0x40, 0x00])),
  eq "link: plt32 relocation" (fun _ => (onOk (fun i => sub (segBytes i 0) 8 4) (Link.link {} #[loJ]))) (some (bs [0xf8, 0xff, 0xff, 0xff])),
  eq "link: pc32 negative addend" (fun _ => (onOk (fun i => sub (segBytes i 0) 0 4) (Link.link {} #[loK]))) (some (bs [0xfc, 0xff, 0xff, 0xff])),
  eq "link: abs64 addend" (fun _ => (onOk (fun i => segBytes i 0) (Link.link {} #[loL]))) (some (bs [0x14, 0x10, 0x40, 0, 0, 0, 0, 0])),
  eq "link: local symbol relocation" (fun _ => (onOk (fun i => segBytes i 0) (Link.link {} #[loM]))) (some (bs [0x04, 0x10, 0x40, 0, 0, 0, 0, 0])),
  eq "link: section symbol relocation" (fun _ => (onOk (fun i => segBytes i 0) (Link.link {} #[loN]))) (some (bs [0x00, 0x20, 0x40, 0, 0, 0, 0, 0])),
  eq "linkAll: no archives matches link" (fun _ =>
    (onOk imgShape (Link.linkAll {} #[loA, loB] #[])) == (onOk imgShape (Link.link {} #[loA, loB]))) true,
  eq "linkAll: pulls needed member" (fun _ =>
    (onOk (fun i => i.segments[0]!.data) (Link.linkAll {} #[mko "a.o" ["_start"] ["f"]] #[{ name := "l.a", members := #[mko "m.o" ["f"] []] }])))
    (some (bs [0xc3, 0xc3]))
]

def group : Group := { name := "objlink", cases := asmCases ++ elfrelCases ++ elfexecCases ++ arCases ++ resolveCases ++ linkCases }

end Tests.Unit.ObjLink
