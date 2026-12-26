/-
  Tests.Unit.Impl.W2_LAYOUT — implementer-owned unit tests of task W2-LAYOUT (group "impl-w2-layout").
  Focused cases of C23.Link.Layout: classification of arbitrary section names, alignment,
  relocation overflow checks (32/32S/PC32), weak symbols and the symbol list.
-/
import C23
import C23.Test.Unit

namespace Tests.Unit.Impl.W2_LAYOUT
open C23 C23.Test

def bs : List Nat → Array UInt8 := fun l => (l.map UInt8.ofNat).toArray

def onOk {α β : Type} (f : α → β) (r : CResult α) : Option β :=
  match r with | .ok a => some (f a) | .error _ => none

def errOf {α : Type} (r : CResult α) : Option String :=
  match r with
  | .ok _ => none
  | .error d => some d.msg

def imgSym (img : Obj.ExecImage) (n : String) : Option Nat :=
  img.symbols.find? (fun s => s.1 == n) |>.map (fun s => s.2.1)

def segData (img : Obj.ExecImage) (i : Nat) : Array UInt8 := img.segments[i]!.data

/-- `n` bytes of `b` starting at `i`. -/
def sub (b : Array UInt8) (i n : Nat) : Array UInt8 := (Array.range n).map (fun k => b.get! (i + k))

/-- `n` bytes of segment `seg` starting at `off`, when linking succeeded. -/
def bytesAt (r : CResult Obj.ExecImage) (seg off n : Nat) : Option (Array UInt8) :=
  onOk (fun im => sub (segData im seg) off n) r

def sec (name : String) (exec write : Bool) (data : Array UInt8) : Obj.Section :=
  { name := name, data := data, size := data.size, exec := exec, write := write }

def obj1 (secs : Array Obj.Section) : Obj.ObjFile :=
  { name := "a.o", sections := secs, symbols := #[{ name := "_start", sec := some 0 }] }

/-- Link one object with the default config. -/
def link1 (o : Obj.ObjFile) : CResult Obj.ExecImage := Link.link {} #[o]

/-- Link two objects with the default config. -/
def link2 (a b : Obj.ObjFile) : CResult Obj.ExecImage := Link.link {} #[a, b]

/-- `.text` (1 byte) plus a flag-less `.text.cold` — both must land in the text segment. -/
def textCold : Obj.ObjFile :=
  obj1 #[sec ".text" true false (bs [0xc3]), sec ".text.cold" false false (bs [0xc3])]

/-- `.text` plus a flag-less `.rodata.str1.1`. -/
def textRo : Obj.ObjFile :=
  obj1 #[sec ".text" true false (bs [0xc3]), sec ".rodata.str1.1" false false (bs [1, 2, 3, 0])]

/-- `.text` plus a flag-less `.data.rel.ro`. -/
def textData : Obj.ObjFile :=
  obj1 #[sec ".text" true false (bs [0xc3]), sec ".data.rel.ro" false false (bs [1, 2, 3, 4])]

/-- `.text` plus a non-alloc `.comment` section. -/
def withComment : Obj.ObjFile :=
  { name := "a.o"
    sections := #[sec ".text" true false (bs [0xc3]),
                  { name := ".comment", alloc := false, data := bs [1, 2, 3, 4, 5] }]
    symbols := #[{ name := "_start", sec := some 0 }] }

/-- `.text` plus a flag-less `.eh_frame` — no name hint matches the data classes. -/
def ehFrame : Obj.ObjFile :=
  obj1 #[sec ".text" true false (bs [0x90]), sec ".eh_frame" false false (bs [0, 0, 0, 0])]

/-- `.text` plus a flag-less `.bss.arr` — the name puts it in the bss class. -/
def bssObj : Obj.ObjFile :=
  obj1 #[sec ".text" true false (bs [0x90]), sec ".bss.arr" false false (bs [0, 0, 0, 0, 0, 0, 0, 0])]

/-- Two objects whose defined globals populate `.symtab` in definition order. -/
def symA : Obj.ObjFile :=
  { name := "a.o"
    sections := #[{ name := ".text", exec := true, size := 4, data := bs [0x90, 0x90, 0x90, 0x90] }]
    symbols := #[{ name := "aa", sec := some 0, size := 4 }, { name := "_start", sec := some 0 }] }

def symB : Obj.ObjFile :=
  { name := "b.o"
    sections := #[{ name := ".text", exec := true, size := 2, data := bs [0x90, 0x90] }]
    symbols := #[{ name := "bb", sec := some 0, size := 2 }] }

/-- A local symbol must not enter the image's symbol list. -/
def localObj : Obj.ObjFile :=
  { name := "a.o"
    sections := #[{ name := ".text", exec := true, size := 4, data := bs [0x90, 0x90, 0x90, 0x90] }]
    symbols := #[{ name := "loc", sec := some 0, value := 4, bind := .local },
                 { name := "_start", sec := some 0 }] }

/-- Defines weak `w` at .text+0. -/
def weakA : Obj.ObjFile :=
  { name := "a.o"
    sections := #[{ name := ".text", exec := true, size := 4, data := bs [0x90, 0x90, 0x90, 0x90] }]
    symbols := #[{ name := "w", sec := some 0, bind := .weak }, { name := "_start", sec := some 0 }] }

/-- Also defines weak `w`, at .text+4. -/
def weakB : Obj.ObjFile :=
  { name := "b.o"
    sections := #[{ name := ".text", exec := true, size := 4, data := bs [0x90, 0x90, 0x90, 0x90] }]
    symbols := #[{ name := "w", sec := some 0, value := 4, bind := .weak }] }

/-- Defines strong `s` at .text+4. -/
def strongS : Obj.ObjFile :=
  { name := "a.o"
    sections := #[{ name := ".text", exec := true, size := 8,
                    data := bs [0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90, 0x90] }]
    symbols := #[{ name := "s", sec := some 0, value := 4 }, { name := "_start", sec := some 0 }] }

/-- Declares `s` as an undefined weak reference. -/
def weakS : Obj.ObjFile :=
  { name := "b.o", sections := #[], symbols := #[{ name := "s", sec := none, bind := .weak }] }

/-- Also defines strong `s` at .text+0 — clashes with `strongS`. -/
def strongS2 : Obj.ObjFile :=
  { name := "c.o"
    sections := #[{ name := ".text", exec := true, size := 1, data := bs [0x90] }]
    symbols := #[{ name := "s", sec := some 0 }] }

/-- Object with one relocation on global `e` (defined at .text+0) at .text offset 0. -/
def relocObj (t : Obj.RelocType) (addend : Int) : Obj.ObjFile :=
  { name := "r.o"
    sections := #[{ name := ".text", exec := true, size := 8, data := bs [0, 0, 0, 0, 0, 0, 0, 0],
                    relocs := #[{ offset := 0, type := t, sym := "e", addend := addend }] }]
    symbols := #[{ name := "e", sec := some 0 }, { name := "_start", sec := some 0 }] }

/-- Relocation on an undefined strong symbol. -/
def undefRef : Obj.ObjFile :=
  { name := "u.o"
    sections := #[{ name := ".text", exec := true, size := 8, data := bs [0, 0, 0, 0, 0, 0, 0, 0],
                    relocs := #[{ offset := 0, type := .abs64, sym := "missing", addend := 0 }] }]
    symbols := #[{ name := "missing", sec := none }, { name := "_start", sec := some 0 }] }

/-- `.text` (4 bytes) plus a 4-byte `.tdata` (align 4) with global `tv` at +0 and a
    `.tpoff32` relocation on `tv` at `.text+0`. -/
def tlsObj4 : Obj.ObjFile :=
  { name := "t.o"
    sections := #[{ name := ".text", exec := true, size := 4, data := bs [0xc3, 0, 0, 0],
                    relocs := #[{ offset := 0, type := .tpoff32, sym := "tv", addend := 0 }] },
                  { name := ".tdata", data := bs [1, 2, 3, 4], size := 4, align := 4, tls := true }]
    symbols := #[{ name := "tv", sec := some 1 }, { name := "_start", sec := some 0 }] }

/-- Same but the `.tdata` has alignment 64 and 8 bytes — the template size must round
    up to the alignment (the runtime places the block right below the TCB). -/
def tlsAlign64 : Obj.ObjFile :=
  { tlsObj4 with
    sections := #[{ name := ".text", exec := true, size := 4, data := bs [0xc3, 0, 0, 0],
                    relocs := #[{ offset := 0, type := .tpoff32, sym := "tv", addend := 0 }] },
                  { name := ".tdata", data := bs [1, 2, 3, 4, 5, 6, 7, 8], size := 8, align := 64, tls := true }] }

/-- Same but the `.tdata` is a single align-1 byte — the smallest possible TLS block.
    The tpoff must be `-1` (block size 1): the linker and `start.c` must round the
    block size with the same formula or the initialiser is unreadable (ELEC-567). -/
def tlsObj1 : Obj.ObjFile :=
  { tlsObj4 with
    sections := #[{ name := ".text", exec := true, size := 4, data := bs [0xc3, 0, 0, 0],
                    relocs := #[{ offset := 0, type := .tpoff32, sym := "tvc", addend := 0 }] },
                  { name := ".tdata", data := bs [7], size := 1, align := 1, tls := true }]
    symbols := #[{ name := "tvc", sec := some 1 }, { name := "_start", sec := some 0 }] }

/-- `.tdata` (4 bytes, align 4) followed by a `.tbss` (8 bytes, align 8) — the template
    is 16 bytes: 4 initialised + 4 padding + 8 zero-filled. -/
def tlsTbss : Obj.ObjFile :=
  { tlsObj4 with
    sections := #[{ name := ".text", exec := true, size := 4, data := bs [0, 0, 0, 0],
                    relocs := #[{ offset := 0, type := .tpoff32, sym := "tb", addend := 0 }] },
                  { name := ".tdata", data := bs [1, 2, 3, 4], size := 4, align := 4, tls := true },
                  { name := ".tbss", nobits := true, size := 8, align := 8, tls := true }]
    symbols := #[{ name := "tv", sec := some 1 }, { name := "tb", sec := some 2 },
                  { name := "_start", sec := some 0 }] }

/-- Relocation on an undefined weak symbol; the 0xff bytes must be overwritten with 0. -/
def weakUndefRef : Obj.ObjFile :=
  { name := "w.o"
    sections := #[{ name := ".text", exec := true, size := 8, data := bs [1, 1, 1, 1, 1, 1, 1, 1],
                    relocs := #[{ offset := 0, type := .abs64, sym := "ext", addend := 0 }] }]
    symbols := #[{ name := "ext", sec := none, bind := .weak }, { name := "_start", sec := some 0 }] }

/-! ## String-literal merge sections (P3) -/

/-- `.text` plus a mergeable `.rodata.str1.1` holding "hi\0", global `sa` on it. -/
def strObjA : Obj.ObjFile :=
  { name := "a.o"
    sections := #[sec ".text" true false (bs [0xc3]),
                  { name := ".rodata.str1.1", merge := true, strings := true, data := bs [104, 105, 0] }]
    symbols := #[{ name := "_start", sec := some 0 }, { name := "sa", sec := some 1 }] }

/-- The same literal text in a second TU, global `sb` on it. -/
def strObjB : Obj.ObjFile :=
  { strObjA with name := "b.o", symbols := #[{ name := "sb", sec := some 1 }] }

/-- "abcd\0ef..." — the tail-merge donor "abcdef\0". -/
def strTailFull : Obj.ObjFile :=
  { name := "f.o"
    sections := #[sec ".text" true false (bs [0xc3]),
                  { name := ".rodata.str1.1", merge := true, strings := true,
                    data := bs [97, 98, 99, 100, 101, 102, 0] }]
    symbols := #[{ name := "_start", sec := some 0 }, { name := "sfull", sec := some 1 }] }

/-- "def\0" — a tail of the donor; GNU ld shares the tail. -/
def strTailDef : Obj.ObjFile :=
  { name := "g.o"
    sections := #[sec ".text" true false (bs [0xc3]),
                  { name := ".rodata.str1.1", merge := true, strings := true,
                    data := bs [100, 101, 102, 0] }]
    symbols := #[{ name := "sdef", sec := some 1 }] }

/-- One section holding "ab\0ab\0" — the second unit dedups against the first. -/
def strTwice : Obj.ObjFile :=
  { name := "t.o"
    sections := #[sec ".text" true false (bs [0xc3]),
                  { name := ".rodata.str1.1", merge := true, strings := true,
                    data := bs [97, 98, 0, 97, 98, 0] }]
    symbols := #[{ name := "_start", sec := some 0 }, { name := "s1", sec := some 1 },
                 { name := "s2", sec := some 1, value := 3 }] }

/-- Width-1 and width-2 merge sections: two independent dedup groups. -/
def strWidths : Obj.ObjFile :=
  { name := "w.o"
    sections := #[sec ".text" true false (bs [0xc3]),
                  { name := ".rodata.str1.1", merge := true, strings := true, data := bs [97, 98, 0] },
                  { name := ".rodata.str1.2", merge := true, strings := true, entSize := 2,
                    data := bs [97, 0, 98, 0] }]
    symbols := #[{ name := "_start", sec := some 1 }, { name := "s1", sec := some 1 },
                 { name := "s2", sec := some 2 }] }

/-- "a\0b\0" — two units; a symbol at offset 2 must land on the second unit. -/
def strNulSplit : Obj.ObjFile :=
  { name := "n.o"
    sections := #[sec ".text" true false (bs [0xc3]),
                  { name := ".rodata.str1.1", merge := true, strings := true,
                    data := bs [97, 0, 98, 0] }]
    symbols := #[{ name := "_start", sec := some 0 }, { name := "sa", sec := some 1 },
                 { name := "sb", sec := some 1, value := 2 }] }

/-- A reference (abs64, addend 2) to global `s` defined in a mergeable section. -/
def strRefObj : Obj.ObjFile :=
  { name := "r.o"
    sections := #[{ name := ".text", exec := true, size := 8, data := bs [0, 0, 0, 0, 0, 0, 0, 0],
                    relocs := #[{ offset := 0, type := .abs64, sym := "s", addend := 2 }] }]
    symbols := #[{ name := "_start", sec := some 0 }] }

/-- Defines `s` inside a mergeable `.rodata.str1.1`. -/
def strDefObj : Obj.ObjFile :=
  { name := "d.o"
    sections := #[sec ".text" true false (bs [0xc3]),
                  { name := ".rodata.str1.1", merge := true, strings := true, data := bs [104, 105, 0] }]
    symbols := #[{ name := "s", sec := some 1 }] }

def cases : List Case := [
  -- classification of arbitrary section names
  eq "layout-impl: .text.cold joins the text segment"
    (fun _ => onOk (fun i => (i.segments.size, (segData i 0).size)) (link1 textCold))
    (some (1, 2)),
  eq "layout-impl: .rodata.str1.1 gets a read-only segment"
    (fun _ => onOk (fun i =>
      (i.segments.size, i.segments[1]!.vaddr, i.segments[1]!.write, i.segments[1]!.exec)) (link1 textRo))
    (some (2, 0x402000, false, false)),
  eq "layout-impl: .data.rel.ro gets a writable segment"
    (fun _ => onOk (fun i => (i.segments.size, i.segments[1]!.vaddr, i.segments[1]!.write)) (link1 textData))
    (some (2, 0x402000, true)),
  eq "layout-impl: non-alloc section is excluded"
    (fun _ => onOk (fun i => (i.segments.size, (segData i 0).size)) (link1 withComment))
    (some (1, 1)),
  eq "layout-impl: .eh_frame joins the read-only segment"
    (fun _ => onOk (fun i => (i.segments.size, i.segments[1]!.write)) (link1 ehFrame))
    (some (2, false)),
  eq "layout-impl: .bss-named section reserves bss space"
    (fun _ => onOk (fun i => (i.segments.size, i.segments[1]!.memSize, (segData i 1).size)) (link1 bssObj))
    (some (2, 8, 0)),
  -- the symbol list for .symtab
  eq "layout-impl: symbol list order and sizes"
    (fun _ => onOk (fun i => i.symbols) (link2 symA symB))
    -- the linker now always defines the ctor/dtor array boundary symbols (PH2-FIX-CTOR, FIX-P2-MAN57)
    (some #[("aa", 0x401000, 4), ("_start", 0x401000, 0), ("bb", 0x401004, 2),
            ("__init_array_start", 0x402000, 0), ("__init_array_end", 0x402000, 0),
            ("__fini_array_start", 0x402000, 0), ("__fini_array_end", 0x402000, 0),
            ("__preinit_array_start", 0x402000, 0), ("__preinit_array_end", 0x402000, 0)]),
  eq "layout-impl: local symbol not in symtab"
    (fun _ => onOk (fun i => (imgSym i "loc", imgSym i "_start")) (link1 localObj))
    (some (none, some 0x401000)),
  -- weak symbols
  eq "layout-impl: two weak definitions — first wins"
    (fun _ => onOk (fun i => imgSym i "w") (link2 weakA weakB))
    (some (some 0x401000)),
  eq "layout-impl: strong overrides weak"
    (fun _ => onOk (fun i => imgSym i "s") (link2 strongS weakS))
    (some (some 0x401004)),
  eq "layout-impl: two strong definitions rejected"
    (fun _ => (errOf (link2 strongS strongS2)).isSome) true,
  eq "layout-impl: undefined strong reference rejected"
    (fun _ => (errOf (link1 undefRef)).isSome) true,
  eq "layout-impl: undefined weak reference resolves to 0"
    (fun _ => onOk (fun i => segData i 0) (link1 weakUndefRef))
    (some (bs [0, 0, 0, 0, 0, 0, 0, 0])),
  -- relocation overflow checks (S = P = 0x401000)
  eq "layout-impl: abs32 overflow rejected"
    (fun _ => (errOf (link1 (relocObj .abs32 4290768896))).isSome) true,
  eq "layout-impl: abs32 at the top boundary"
    (fun _ => onOk (fun i => sub (segData i 0) 0 4) (link1 (relocObj .abs32 4290768895)))
    (some (bs [0xff, 0xff, 0xff, 0xff])),
  eq "layout-impl: abs32 at the bottom boundary"
    (fun _ => onOk (fun i => sub (segData i 0) 0 4) (link1 (relocObj .abs32 (-4198400))))
    (some (bs [0, 0, 0, 0])),
  eq "layout-impl: abs32 below zero rejected"
    (fun _ => (errOf (link1 (relocObj .abs32 (-4198401)))).isSome) true,
  eq "layout-impl: abs32s overflow rejected"
    (fun _ => (errOf (link1 (relocObj .abs32s 2143285248))).isSome) true,
  eq "layout-impl: abs32s at the top boundary"
    (fun _ => onOk (fun i => sub (segData i 0) 0 4) (link1 (relocObj .abs32s 2143285247)))
    (some (bs [0xff, 0xff, 0xff, 0x7f])),
  eq "layout-impl: pc32 at the top boundary"
    (fun _ => onOk (fun i => sub (segData i 0) 0 4) (link1 (relocObj .pc32 2147483647)))
    (some (bs [0xff, 0xff, 0xff, 0x7f])),
  eq "layout-impl: pc32 overflow rejected"
    (fun _ => (errOf (link1 (relocObj .pc32 2147483648))).isSome) true,
  eq "layout-impl: pc32 at the bottom boundary"
    (fun _ => onOk (fun i => sub (segData i 0) 0 4) (link1 (relocObj .pc32 (-2147483648))))
    (some (bs [0, 0, 0, 0x80])),
  eq "layout-impl: pc32 below the bottom rejected"
    (fun _ => (errOf (link1 (relocObj .pc32 (-2147483649)))).isSome) true,
  eq "layout-impl: abs64 large addend"
    (fun _ => onOk (fun i => segData i 0) (link1 (relocObj .abs64 4611686018427387904)))
    (some (bs [0, 0x10, 0x40, 0, 0, 0, 0, 0x40])),
  -- TLS template layout and tpoff (x86-64 variant II, local-exec)
  eq "layout-impl: TLS symbol carries its offset within the block"
    (fun _ => onOk (fun i => imgSym i "tv") (link1 tlsObj4)) (some (some 0)),
  eq "layout-impl: TLS template keeps the initialisation image and alignment"
    (fun _ => onOk (fun im => (im.tls.map (fun t => t.data), im.tls.map (fun t => t.align))) (link1 tlsObj4))
    (some (some (bs [1, 2, 3, 4]), some 4)),
  eq "layout-impl: TLS template size rounds up to the section alignment"
    (fun _ => onOk (fun im => (im.tls.map (fun t => t.memSize), im.tls.map (fun t => t.align))) (link1 tlsAlign64))
    (some (some 64, some 64)),
  eq "layout-impl: tpoff32 of the first TLS variable is -tlsSize"
    (fun _ => bytesAt (link1 tlsObj4) 0 0 4) (some (bs [0xfc, 0xff, 0xff, 0xff])),
  eq "layout-impl: tpoff32 with an align-1 block is -1"
    (fun _ => bytesAt (link1 tlsObj1) 0 0 4) (some (bs [0xff, 0xff, 0xff, 0xff])),
  eq "layout-impl: .tbss joins the template after .tdata"
    (fun _ => onOk (fun im => (im.tls.map (fun t => t.memSize), imgSym im "tb")) (link1 tlsTbss))
    (some (some 16, some 8)),
  -- string-literal merge sections (P3)
  eq "layout-impl: identical string units dedup across objects"
    (fun _ => onOk (fun i => (imgSym i "sa", imgSym i "sb", (segData i 1).size)) (link2 strObjA strObjB))
    (some (some 0x402000, some 0x402000, 3)),
  eq "layout-impl: a string unit tail-merges into a longer unit"
    (fun _ => onOk (fun i => ((imgSym i "sfull").get! + 3, (imgSym i "sdef").get!, (segData i 1).size))
                (link2 strTailFull strTailDef))
    (some (0x402003, 0x402003, 7)),
  eq "layout-impl: repeated units inside one section dedup"
    (fun _ => onOk (fun i => (imgSym i "s1", imgSym i "s2", (segData i 1).size)) (link1 strTwice))
    (some (some 0x402000, some 0x402000, 3)),
  eq "layout-impl: different element widths never merge"
    (fun _ => onOk (fun i => (imgSym i "s1", imgSym i "s2", (segData i 1).size)) (link1 strWidths))
    (some (some 0x402000, some 0x402004, 8)),
  eq "layout-impl: a NUL splits a section into independently merged units"
    (fun _ => onOk (fun i => (imgSym i "sa", imgSym i "sb", (segData i 1).size)) (link1 strNulSplit))
    (some (some 0x402000, some 0x402002, 4)),
  eq "layout-impl: a reference into a merged section relocates to the merged copy"
    (fun _ => bytesAt (link2 strRefObj strDefObj) 0 0 8)
    (some (bs [2, 0x20, 0x40, 0, 0, 0, 0, 0]))
]

def group : Group := { name := "impl-w2-layout", cases := cases }

end Tests.Unit.Impl.W2_LAYOUT
