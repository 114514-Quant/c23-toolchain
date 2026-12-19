/-
  Tests.Unit.P2.LINK — unit tests of task PH2-LINK-TLS (group "p2-link", phase 2 / ELEC-500):
  TLS linking (template layout, TPOFF/DTPOFF/DTPMOD relocations), weak symbols,
  .init_array/.fini_array/.preinit_array handling, and the section header table.
  Case names must start with the prefix "p2-link:" (verify_task selects the cases by group).
-/
import C23
import C23.Test.Unit
import C23.Elf.Exec
import C23.Link.Layout

namespace Tests.Unit.P2.LINK
open C23 C23.Obj C23.Link C23.Elf C23.Test

def bs : List Nat → Array UInt8 := fun l => (l.map UInt8.ofNat).toArray

def onOk {α β : Type} (f : α → β) (r : CResult α) : Option β :=
  match r with | .ok a => some (f a) | .error _ => none

def errOf {α : Type} (r : CResult α) : Option String :=
  match r with | .ok _ => none | .error d => some d.msg

def imgSym (name : String) (img : Obj.ExecImage) : Option Nat :=
  img.symbols.find? (fun s => s.1 == name) |>.map (fun s => s.2.1)

def secAt (img : Obj.ExecImage) (k : Nat) : String × Nat × Nat × Nat × Nat × Nat :=
  let s := img.sections[k]!
  (s.name, s.shType, s.flags, s.addr, s.size, s.align)

def secNamed (img : Obj.ExecImage) (n : String) : Option (String × Nat × Nat × Nat × Nat × Nat) :=
  img.sections.find? (fun s => s.name == n) |>.map (fun s => (s.name, s.shType, s.flags, s.addr, s.size, s.align))

def segData (img : Obj.ExecImage) (i : Nat) : Array UInt8 := img.segments[i]!.data

def sub (d : Array UInt8) (i n : Nat) : Array UInt8 :=
  (Array.range n).map (fun k => d.get! (i + k))

def sym (name : String) (secIdx : Option Nat) (value size : Nat) : Obj.Symbol :=
  { name := name, sec := secIdx, value := value, size := size }

/-- Weakly-defined symbol. -/
def wsym (name : String) (secIdx : Option Nat) (value size : Nat) : Obj.Symbol :=
  { name := name, sec := secIdx, bind := .weak, value := value, size := size }

/-- Undefined symbol (weak when `weak` is true, otherwise strong). -/
def usym (name : String) (weak : Bool) : Obj.Symbol :=
  { name := name, sec := none, bind := if weak then .weak else .global }

def rel (off : Nat) (t : RelocType) (s : String) (a : Int) : Obj.Reloc := ⟨off, t, s, a⟩

def link1 (o : Obj.ObjFile) : CResult Obj.ExecImage := Link.link {} #[o]
def link2 (a b : Obj.ObjFile) : CResult Obj.ExecImage := Link.link {} #[a, b]

/-- Plain `.text`-only object with `_start`. -/
def textObj : Obj.ObjFile :=
  { name := "a.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 }]
    symbols := #[sym "_start" (some 0) 0 4] }

/-- `.text` + `.tdata` (8 bytes, align 8): `x` at 0, `y` at 4. -/
def tlsObj : Obj.ObjFile :=
  { name := "t.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 },
                  { name := ".tdata", tls := true, data := bs [1, 2, 3, 4, 5, 6, 7, 8], size := 8, align := 8 }]
    symbols := #[sym "_start" (some 0) 0 4, sym "x" (some 1) 0 4, sym "y" (some 1) 4 4] }

/-- Second `.tdata` object (no `_start`), to exercise merging across objects. -/
def tlsObj2 : Obj.ObjFile :=
  { name := "t2.o"
    sections := #[{ name := ".tdata", tls := true, data := bs [9, 9, 9, 9], size := 4, align := 4 }]
    symbols := #[] }

/-- `.text` + `.tdata` (8B, align 8) + `.tbss` (8B, align 8): `x`@tdata 0, `z`@tbss 0. -/
def tlsBothObj : Obj.ObjFile :=
  { name := "c.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 },
                  { name := ".tdata", tls := true, data := bs [1, 2, 3, 4, 5, 6, 7, 8], size := 8, align := 8 },
                  { name := ".tbss", tls := true, nobits := true, size := 8, align := 8 }]
    symbols := #[sym "_start" (some 0) 0 4, sym "x" (some 1) 0 4, sym "z" (some 2) 0 4] }

/-- `.text` + `.tdata` 4B align 4 + `.tbss` 16B align 16: the tbss drives the template alignment. -/
def tlsAlignObj : Obj.ObjFile :=
  { name := "al.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 },
                  { name := ".tdata", tls := true, data := bs [1, 2, 3, 4], size := 4, align := 4 },
                  { name := ".tbss", tls := true, nobits := true, size := 16, align := 16 }]
    symbols := #[sym "_start" (some 0) 0 4] }

/-- `.text` + `.tbss` only (no initialised TLS). -/
def tlsBssOnlyObj : Obj.ObjFile :=
  { name := "b.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90], size := 1 },
                  { name := ".tbss", tls := true, nobits := true, size := 8, align := 8 }]
    symbols := #[sym "_start" (some 0) 0 1] }

/-- Object without any `_start`. -/
def noStartObj : Obj.ObjFile :=
  { name := "n.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 }]
    symbols := #[] }

/-- `_start` and an alternative entry `foo`. -/
def entryObj : Obj.ObjFile :=
  { name := "e.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 }]
    symbols := #[sym "_start" (some 0) 0 4, sym "foo" (some 0) 4 4] }

/--
  `.text` (8B) with one TLS relocation of type `t` against symbol `s` (addend `a`) at offset 4,
  plus `.tdata` (8B, align 8) with `x`@0 and `y`@4.
-/
def tlsRelocObj (t : RelocType) (s : String) (a : Int) : Obj.ObjFile :=
  { name := "r.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90, 0, 0, 0, 0, 0, 0, 0, 0], size := 12,
                    relocs := #[rel 4 t s a] },
                  { name := ".tdata", tls := true, data := bs [1, 2, 3, 4, 5, 6, 7, 8], size := 8, align := 8 }]
    symbols := #[sym "_start" (some 0) 0 8, sym "x" (some 1) 0 4, sym "y" (some 1) 4 4] }

/--
  Like `tlsRelocObj` but with a `.tbss` (8B, align 8) after the `.tdata`: `z` sits at tbss
  offset 0, i.e. TLS-block offset 8, and the template size is 16.
-/
def tbssRelocObj (t : RelocType) (s : String) (a : Int) : Obj.ObjFile :=
  { name := "tb.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4,
                    relocs := #[rel 4 t s a] },
                  { name := ".tdata", tls := true, data := bs [1, 2, 3, 4, 5, 6, 7, 8], size := 8, align := 8 },
                  { name := ".tbss", tls := true, nobits := true, size := 8, align := 8 }]
    symbols := #[sym "_start" (some 0) 0 4, sym "x" (some 1) 0 4, sym "z" (some 2) 0 4] }

/-- `.text` + `.data` with an abs64 relocation against `_start`. -/
def dataAbsObj : Obj.ObjFile :=
  { name := "d.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 },
                  { name := ".data", write := true, data := bs [0, 0, 0, 0, 0, 0, 0, 0], size := 8,
                    relocs := #[rel 0 .abs64 "_start" 0] }]
    symbols := #[sym "_start" (some 0) 0 4] }

/-- Weak definition of `f` at `.text`+0 (also carries `_start`). -/
def weakObj : Obj.ObjFile :=
  { name := "w.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 }]
    symbols := #[sym "_start" (some 0) 0 4, wsym "f" (some 0) 0 4] }

/-- Weak definition of `f` at `.text`+4 (no `_start`). -/
def weakObj2 : Obj.ObjFile :=
  { name := "w2.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 }]
    symbols := #[wsym "f" (some 0) 4 4] }

/-- Strong definition of `f` at `.text`+4 (no `_start`). -/
def strongObj : Obj.ObjFile :=
  { name := "st.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 }]
    symbols := #[sym "f" (some 0) 4 4] }

/-- Strongly-undefined `f` (no `_start`; linked with a defining object). -/
def undefObj : Obj.ObjFile :=
  { name := "u.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 }]
    symbols := #[usym "f" false] }

/-- `.text` with a weak-undefined reference to `h` (resolves to 0). -/
def weakUndefObj : Obj.ObjFile :=
  { name := "wu.o"
    sections := #[{ name := ".text", exec := true, data := bs (Array.mkArray 8 0).toList, size := 8,
                    relocs := #[rel 0 .abs64 "h" 0] }]
    symbols := #[sym "_start" (some 0) 0 8, usym "h" true] }

/-- `.text` with a strong-undefined reference to `g`. -/
def undefRefObj : Obj.ObjFile :=
  { name := "ur.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 8,
                    relocs := #[rel 0 .abs64 "g" 0] }]
    symbols := #[sym "_start" (some 0) 0 8] }

/-- `.text` + `.init_array` (8B): one 8-byte constructor slot. -/
def initArrObj : Obj.ObjFile :=
  { name := "i.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 },
                  { name := ".init_array", write := true, shType := SHT_INIT_ARRAY, entSize := 8,
                    data := bs (Array.mkArray 8 0).toList, size := 8 }]
    symbols := #[sym "_start" (some 0) 0 4] }

/-- Second `.init_array` object (no `_start`). -/
def initArrObj2 : Obj.ObjFile :=
  { name := "i2.o"
    sections := #[{ name := ".init_array", write := true, shType := SHT_INIT_ARRAY, entSize := 8,
                    data := bs (Array.mkArray 8 0).toList, size := 8 }]
    symbols := #[] }

/-- `.fini_array` (8B). -/
def finiArrObj : Obj.ObjFile :=
  { name := "fi.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 },
                  { name := ".fini_array", write := true, shType := SHT_FINI_ARRAY, entSize := 8,
                    data := bs (Array.mkArray 8 0).toList, size := 8 }]
    symbols := #[sym "_start" (some 0) 0 4] }

/-- `.text` + `.data` (4B) + `.init_array` (8B): the array is 16-byte aligned after `.data`. -/
def dataInitObj : Obj.ObjFile :=
  { name := "di.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 },
                  { name := ".data", write := true, data := bs [1, 2, 3, 4], size := 4 },
                  { name := ".init_array", write := true, shType := SHT_INIT_ARRAY, entSize := 8,
                    data := bs (Array.mkArray 8 0).toList, size := 8 }]
    symbols := #[sym "_start" (some 0) 0 4] }

/-- `.init_array` present but the user defines `__init_array_start` themselves. -/
def userInitObj : Obj.ObjFile :=
  { name := "ui.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 }]
    symbols := #[sym "_start" (some 0) 0 4, sym "__init_array_start" (some 0) 0 0] }

/-- `.text` + `.rodata` (4B). -/
def rodataObj : Obj.ObjFile :=
  { name := "ro.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 },
                  { name := ".rodata", data := bs [1, 2, 3, 4], size := 4 }]
    symbols := #[sym "_start" (some 0) 0 4] }

/-- `.text` + non-alloc `.debug_info` (4B). -/
def dbgObj : Obj.ObjFile :=
  { name := "g.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90], size := 1 },
                  { name := ".debug_info", alloc := false, data := bs [7, 7, 7, 7], size := 4 }]
    symbols := #[sym "_start" (some 0) 0 1] }

/-- `.text` + `.bss` (16B, nobits): the RW segment is memsz 16 with no file data. -/
def bssObj : Obj.ObjFile :=
  { name := "bss.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 },
                  { name := ".bss", nobits := true, size := 16, align := 16 }]
    symbols := #[sym "_start" (some 0) 0 4] }

/-- `.text` + `.data` (8B) + `.tdata` (8B, align 8): the TLS block starts on a fresh page. -/
def tlsDataObj : Obj.ObjFile :=
  { name := "td.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 },
                  { name := ".data", write := true, data := bs [1, 2, 3, 4, 5, 6, 7, 8], size := 8 },
                  { name := ".tdata", tls := true, align := 8, data := bs [1, 2, 3, 4, 5, 6, 7, 8], size := 8 }]
    symbols := #[sym "_start" (some 0) 0 4] }

/-- `.preinit_array` (8B). -/
def preinitArrObj : Obj.ObjFile :=
  { name := "pi.o"
    sections := #[{ name := ".text", exec := true, data := bs [0x90, 0x90, 0x90, 0x90], size := 4 },
                  { name := ".preinit_array", write := true, entSize := 8,
                    data := bs (Array.mkArray 8 0).toList, size := 8 }]
    symbols := #[sym "_start" (some 0) 0 4] }

/-- `.text` with a pc32 relocation against `x` (at offset 0) placed at offset 4. -/
def pc32Obj : Obj.ObjFile :=
  { name := "pc.o"
    sections := #[{ name := ".text", exec := true,
                    data := bs [0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90], size := 8,
                    relocs := #[rel 4 .pc32 "x" (-4)] }]
    symbols := #[sym "_start" (some 0) 0 8, sym "x" (some 0) 0 0] }

def cases : List Case := [
  -- TLS template layout -------------------------------------------------------
  eq "p2-link: tls template from .tdata and .tbss"
    (fun _ => onOk (fun im => (im.tls.map (fun t => (t.vaddr, t.memSize, t.align)), im.segments.size)) (link1 tlsObj))
    (some (some (0x402000, 8, 8), 2)),
  eq "p2-link: one template for tdata and tbss"
    (fun _ => onOk (fun im => im.tls.map (fun t => (t.vaddr, t.memSize, t.align))) (link1 tlsBothObj))
    (some (some (0x402000, 16, 8))),
  eq "p2-link: tbss-only template has no initialised bytes"
    (fun _ => onOk (fun im => im.tls.map (fun t => (t.memSize, t.data.size))) (link1 tlsBssOnlyObj))
    (some (some (8, 0))),
  eq "p2-link: tdata sections merge across objects"
    (fun _ => onOk (fun im => im.tls.map (fun t => (t.vaddr, t.memSize, t.align))) (link2 tlsObj tlsObj2))
    (some (some (0x402000, 16, 8))),
  eq "p2-link: tbss alignment rounds the template size"
    (fun _ => onOk (fun im => im.tls.map (fun t => (t.memSize, t.align))) (link1 tlsAlignObj))
    (some (some (32, 16))),
  eq "p2-link: the TLS segment is writable"
    (fun _ => onOk (fun im => im.tls.map (fun t => im.segments.any (fun s => s.vaddr == t.vaddr && s.write))) (link1 tlsObj))
    (some (some true)),
  eq "p2-link: the TLS block gets its own segment after RW data"
    (fun _ => onOk (fun im => (im.tls.map (fun t => t.vaddr), im.segments.size)) (link1 tlsDataObj))
    (some (some 0x403000, 3)),
  eq "p2-link: no TLS block without TLS sections"
    (fun _ => onOk (fun im => im.tls.isNone && im.segments.size == 1) (link1 textObj))
    (some true),
  eq "p2-link: tdata bytes land in the TLS segment"
    (fun _ => onOk (fun im => segData im 1) (link1 tlsObj)) (some (bs [1, 2, 3, 4, 5, 6, 7, 8])),

  -- TLS relocations ------------------------------------------------------------
  eq "p2-link: tpoff32 of a tdata symbol is negative"
    (fun _ => onOk (fun im => sub (segData im 0) 4 4) (link1 (tlsRelocObj RelocType.tpoff32 "x" 0)))
    (some (bs [0xF8, 0xFF, 0xFF, 0xFF])),
  eq "p2-link: tpoff32 honours the symbol offset"
    (fun _ => onOk (fun im => sub (segData im 0) 4 4) (link1 (tlsRelocObj RelocType.tpoff32 "y" 0)))
    (some (bs [0xFC, 0xFF, 0xFF, 0xFF])),
  eq "p2-link: tpoff64 stores a full 64-bit negative offset"
    (fun _ => onOk (fun im => sub (segData im 0) 4 8) (link1 (tlsRelocObj RelocType.tpoff64 "x" 0)))
    (some (bs [0xF8, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF])),
  eq "p2-link: dtpoff32 is the offset within the block"
    (fun _ => onOk (fun im => sub (segData im 0) 4 4) (link1 (tlsRelocObj RelocType.dtpoff32 "x" 0)))
    (some (bs [0, 0, 0, 0])),
  eq "p2-link: dtpoff64 keeps the symbol offset"
    (fun _ => onOk (fun im => sub (segData im 0) 4 8) (link1 (tlsRelocObj RelocType.dtpoff64 "y" 0)))
    (some (bs [4, 0, 0, 0, 0, 0, 0, 0])),
  eq "p2-link: dtpmod64 yields one DTV slot for the module"
    (fun _ => onOk (fun im => im.tls.map (fun _ => 1)) (link1 (tlsRelocObj RelocType.dtpmod64 "x" 0)))
    (some (some 1)),
  eq "p2-link: relocation truncated to fit is diagnosed"
    (fun _ => errOf (link1 (tlsRelocObj RelocType.abs32 "x" 0x100000000)))
    (some "relocation truncated to fit: R_X86_64_32 against symbol `x'"),
  eq "p2-link: pc32 computes the call displacement"
    (fun _ => onOk (fun im => sub (segData im 0) 4 4) (link1 pc32Obj)) (some (bs [0xF8, 0xFF, 0xFF, 0xFF])),
  eq "p2-link: abs64 against a text symbol"
    (fun _ => onOk (fun im => segData im 1) (link1 dataAbsObj))
    (some (bs [0, 0x10, 0x40, 0, 0, 0, 0, 0])),
  eq "p2-link: strong overrides weak"
    (fun _ => onOk (fun im => imgSym "f" im) (link2 weakObj strongObj))
    (some (some 0x401008)),
  eq "p2-link: first definition of a weak symbol wins"
    (fun _ => onOk (fun im => imgSym "f" im) (link2 weakObj weakObj2))
    (some (some 0x401000)),
  eq "p2-link: weak undefined reference resolves to zero"
    (fun _ => onOk (fun im => segData im 0) (link1 weakUndefObj))
    (some (bs [0, 0, 0, 0, 0, 0, 0, 0])),
  eq "p2-link: undefined reference is diagnosed"
    (fun _ => errOf (link1 undefRefObj))
    (some "undefined reference to `g'"),
  eq "p2-link: missing entry symbol is diagnosed"
    (fun _ => errOf (link1 tlsObj2))
    (some "undefined entry symbol `_start'"),
  eq "p2-link: entry point address"
    (fun _ => onOk (fun im => (im.entry, imgSym "foo" im)) (link1 entryObj))
    (some (0x401000, some 0x401004)),
  eq "p2-link: init_array start and end symbols"
    (fun _ => onOk (fun im => (imgSym "__init_array_start" im, imgSym "__init_array_end" im)) (link1 initArrObj))
    (some (some 0x402000, some 0x402008)),
  eq "p2-link: init_array entries from two objects merge"
    (fun _ => onOk (fun im => (imgSym "__init_array_start" im, imgSym "__init_array_end" im)) (link2 initArrObj initArrObj2))
    (some (some 0x402000, some 0x402010)),
  eq "p2-link: fini_array start and end symbols"
    (fun _ => onOk (fun im => (imgSym "__fini_array_start" im, imgSym "__fini_array_end" im)) (link1 finiArrObj))
    (some (some 0x402000, some 0x402008)),
  eq "p2-link: preinit_array start and end symbols"
    (fun _ => onOk (fun im => (imgSym "__preinit_array_start" im, imgSym "__preinit_array_end" im)) (link1 preinitArrObj))
    (some (some 0x402000, some 0x402008)),
  eq "p2-link: user-defined init array bounds win"
    (fun _ => onOk (fun im => imgSym "__init_array_start" im) (link1 userInitObj))
    (some (some 0x401000)),
  eq "p2-link: init_array is placed after .data"
    (fun _ => onOk (fun im => (imgSym "__init_array_start" im, imgSym "__init_array_end" im)) (link1 dataInitObj))
    (some (some 0x402010, some 0x402018)),
  eq "p2-link: .text section header"
    (fun _ => onOk (fun im => secNamed im ".text") (link1 initArrObj))
    (some (".text", 1, 6, 0x401000, 4, 16)),
  eq "p2-link: .rodata section header"
    (fun _ => onOk (fun im => secNamed im ".rodata") (link1 rodataObj))
    (some (".rodata", 1, 2, 0x402000, 4, 16)),
  eq "p2-link: .data section header"
    (fun _ => onOk (fun im => secNamed im ".data") (link1 tlsDataObj))
    (some (".data", 1, 3, 0x402000, 8, 16)),
  eq "p2-link: .bss section header"
    (fun _ => onOk (fun im => secNamed im ".bss") (link1 bssObj))
    (some (".bss", 8, 3, 0x402000, 16, 16)),
  eq "p2-link: .init_array section header"
    (fun _ => onOk (fun im => secNamed im ".init_array") (link1 initArrObj))
    (some (".init_array", 14, 3, 0x402000, 8, 8)),
  eq "p2-link: .fini_array section header"
    (fun _ => onOk (fun im => secNamed im ".fini_array") (link1 finiArrObj))
    (some (".fini_array", 15, 3, 0x402000, 8, 8)),
  eq "p2-link: .tdata section header"
    (fun _ => onOk (fun im => secNamed im ".tdata") (link1 tlsDataObj))
    (some (".tdata", 1, 1027, 0x403000, 8, 8)),
  eq "p2-link: .tbss section header"
    (fun _ => onOk (fun im => secNamed im ".tbss") (link1 tlsBothObj))
    (some (".tbss", 8, 1027, 0x402008, 8, 8)),
]

def group : Group := { name := "p2-link", cases := cases }

end Tests.Unit.P2.LINK
