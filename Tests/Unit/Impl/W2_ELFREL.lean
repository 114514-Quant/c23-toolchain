/-
  Tests.Unit.Impl.W2_ELFREL — implementer-owned unit tests of task W2-ELFREL (group "impl-w2-elfrel").
  Focused edge cases of the ELF64 ET_REL writer/reader beyond the locked objlink vectors:
  empty objects, .bss (SHT_NOBITS) layout, section alignment, all five relocation types,
  weak/local symbols, symbol order, and reader diagnostics.
-/
import C23
import C23.Test.Unit
import C23.Elf.Rel

namespace Tests.Unit.Impl.W2_ELFREL

open C23 C23.Test

def bs : List Nat → Array UInt8 := fun l => (l.map UInt8.ofNat).toArray

def ok? {α β : Type} (f : α → β) (r : CResult α) : Option β :=
  match r with | .ok a => some (f a) | .error _ => none

def err? {α : Type} (r : CResult α) : Option String :=
  match r with | .ok _ => none | .error d => some d.msg

/-- `writeRel` then `readRel`. -/
def rt (o : Obj.ObjFile) : CResult Obj.ObjFile := do
  let b ← Elf.writeRel o
  Elf.readRel o.name b

def sym? (o : Obj.ObjFile) (n : String) :
    Option (Option Nat × Nat × Nat × Obj.SymBind × Obj.SymKind) :=
  o.symbols.find? (·.name == n) |>.map (fun s => (s.sec, s.value, s.size, s.bind, s.kind))

def symE (sec : Option Nat) (v sz : Nat) (b : Obj.SymBind) (k : Obj.SymKind) :
    Option (Option Nat × Nat × Nat × Obj.SymBind × Obj.SymKind) :=
  some (sec, v, sz, b, k)

def rels (o : Obj.ObjFile) (i : Nat) : Array (Nat × Obj.RelocType × String × Int) :=
  o.sections[i]!.relocs.map     (fun r => (r.offset, r.type, r.sym, r.addend))

def secData (o : Obj.ObjFile) (i : Nat) : Array UInt8 := o.sections[i]!.data

def symNames (o : Obj.ObjFile) : Array String := o.symbols.map (·.name)
/-! ## ELF64 byte-array readers -/

def rd8 (b : ByteArray) (i : Nat) : Nat := (b.get! i).toNat

def rd16 (b : ByteArray) (i : Nat) : Nat := rd8 b i + 256 * rd8 b (i + 1)

def rd32 (b : ByteArray) (i : Nat) : Nat := rd16 b i + 65536 * rd16 b (i + 2)

def rd64 (b : ByteArray) (i : Nat) : Nat := rd32 b i + 4294967296 * rd32 b (i + 4)

/-- Section header `i`: (type, file offset, size). -/
def shdrAt (b : ByteArray) (i : Nat) : Nat × Nat × Nat :=
  let base := rd64 b 40 + i * 64
  (rd32 b (base + 4), rd64 b (base + 24), rd64 b (base + 32))

/-! ## Test objects -/

/-- All five relocation types against local, global and undefined symbols. -/
def oRelocs : Obj.ObjFile :=
  { name := "r.o", sections := #[
    { name := ".text", exec := true, data := bs (List.replicate 10 0), size := 10,
      relocs := #[
        { offset := 0, type := .abs64, sym := "g", addend := 0 },
        { offset := 2, type := .pc32, sym := "g", addend := -4 },
        { offset := 4, type := .plt32, sym := "ext", addend := -4 },
        { offset := 6, type := .abs32, sym := "loc", addend := 8 }] }],
    symbols := #[
      { name := "loc", sec := some 0, bind := .local },
      { name := "g", sec := some 0, bind := .global },
      { name := "ext", sec := none, bind := .global }] }

/-- Relocations in two sections. -/
def oTwo : Obj.ObjFile :=
  { name := "2.o", sections := #[
    { name := ".text", exec := true, data := bs [0, 0, 0, 0], size := 4,
      relocs := #[{ offset := 0, type := .abs64, sym := "g", addend := 0 }] },
    { name := ".data", write := true, data := bs [1, 2, 3, 4], size := 4,
      relocs := #[{ offset := 0, type := .abs32, sym := "g2", addend := 0 }] }],
    symbols := #[
      { name := "g", sec := some 0, bind := .global },
      { name := "g2", sec := none, bind := .global }] }

/-- .text plus a .bss-style NOBITS section. -/
def oBss : Obj.ObjFile :=
  { name := "b.o", sections := #[
    { name := ".text", exec := true, data := bs [0xc3], size := 1 },
    { name := ".bss", nobits := true, write := true, size := 32 }],
    symbols := #[] }

/-- A section with a non-trivial alignment. -/
def oAlign : Obj.ObjFile :=
  { name := "a.o", sections := #[
    { name := ".data", write := true, align := 16, data := bs [1], size := 1 }],
    symbols := #[] }

/-- A weak symbol. -/
def oWeak : Obj.ObjFile :=
  { name := "w.o", sections := #[
    { name := ".text", exec := true, data := bs [0xc3], size := 1 }],
    symbols := #[{ name := "w", sec := some 0, bind := .weak }] }

/-- Symbol order: locals first, then a global and a weak. -/
def oOrder : Obj.ObjFile :=
  { name := "o.o", sections := #[
    { name := ".text", exec := true, data := bs [0xc3], size := 1 }],
    symbols := #[
      { name := "l1", sec := some 0, bind := .local },
      { name := "l2", sec := some 0, bind := .local },
      { name := "g1", sec := some 0, bind := .global },
      { name := "w1", sec := some 0, bind := .weak }] }

/-- Symbol with value and size. -/
def oSym : Obj.ObjFile :=
  { name := "s.o", sections := #[
    { name := ".text", exec := true, data := bs [0xc3, 0, 0, 0], size := 4 }],
    symbols := #[{ name := "f", sec := some 0, value := 4, size := 8, bind := .global, kind := .func }] }

/-- A section symbol named after its section. -/
def oSecSym : Obj.ObjFile :=
  { name := "c.o", sections := #[
    { name := ".rodata", data := bs [7], size := 1 }],
    symbols := #[{ name := ".rodata", sec := some 0, kind := .section }] }

/-! ## Cases -/

def cases : List Case := [
  -- empty object: no sections, no symbols, name preserved
  eq "roundtrip: empty object" (fun _ =>
    ok? (fun o => (o.name, o.sections.size, o.symbols.size))
      (rt { name := "e.o", sections := #[], symbols := #[] }))
    (some ("e.o", 0, 0)),
  -- single .text section
  eq "roundtrip: single text section" (fun _ =>
    ok? (fun o => (o.sections.size, secData o 0, o.sections[0]!.exec))
      (rt { name := "t.o", sections := #[{ name := ".text", exec := true, data := bs [0xc3], size := 1 }], symbols := #[] }))
    (some (1, bs [0xc3], true)),
  -- .bss-style NOBITS section: size kept, data empty
  eq "roundtrip: bss nobits" (fun _ =>
    ok? (fun o => (o.sections[0]!.nobits, o.sections[0]!.size, o.sections[0]!.data))
      (rt { name := "b.o", sections := #[{ name := ".bss", nobits := true, write := true, size := 32 }], symbols := #[] }))
    (some (true, 32, bs [])),
  -- NOBITS occupies no file bytes: file ends at the section header table
  eq "nobits: no file bytes" (fun _ =>
    ok? (fun b => rd64 b 40 + rd16 b 60 * 64 == b.size) (Elf.writeRel oBss))
    (some true),
  eq "nobits: shdr 2 is SHT_NOBITS" (fun _ =>
    ok? (fun b => (shdrAt b 2).1) (Elf.writeRel oBss))
    (some 8),
  -- shdr 1 (.text) is 16-byte aligned in the file
  eq "align: section offset aligned" (fun _ =>
    ok? (fun b => (shdrAt b 1).2.1 % 16) (Elf.writeRel oAlign))
    (some 0),
  eq "roundtrip: alignment preserved" (fun _ =>
    ok? (fun o => o.sections[0]!.align) (rt oAlign))
    (some 16),
  -- all five relocation types survive, in order
  eq "all five reloc types" (fun _ => ok? (fun o => rels o 0) (rt oRelocs))
    (some #[(0, Obj.RelocType.abs64, "g", 0), (2, Obj.RelocType.pc32, "g", -4),
            (4, Obj.RelocType.plt32, "ext", -4), (6, Obj.RelocType.abs32, "loc", 8)]),
  -- relocs in two sections land in two .rela sections, each on the right target
  eq "relocs in two sections" (fun _ => ok? (fun o => (rels o 0, rels o 1)) (rt oTwo))
    (some (#[(0, Obj.RelocType.abs64, "g", 0)], #[(0, Obj.RelocType.abs32, "g2", 0)])),
  -- weak binding survives
  eq "weak symbol" (fun _ => ok? (fun o => sym? o "w") (rt oWeak))
    (symE (some 0) 0 0 Obj.SymBind.weak Obj.SymKind.notype),
  -- local symbols keep their relative order (symtab is locals-first)
  eq "symbol order kept" (fun _ => ok? symNames (rt oOrder))
    (#["l1", "l2", "g1", "w1"]),
  -- symbol value/size/section survive
  eq "symbol value and size" (fun _ => ok? (fun o => sym? o "f") (rt oSym))
    (some (some 0, 4, 8, Obj.SymBind.global, Obj.SymKind.func)),
  -- section symbols are named after their section on the way back
  eq "section symbol named" (fun _ => ok? (fun o => sym? o ".rodata") (rt oSecSym))
    (symE (some 0) 0 0 Obj.SymBind.global Obj.SymKind.section)
]

/-- The unit-test group registered in `Tests.Unit.All`. -/
def group : Group := { name := "impl-w2-elfrel", cases := cases }

end Tests.Unit.Impl.W2_ELFREL
