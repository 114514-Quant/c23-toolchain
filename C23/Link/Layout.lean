/-
  C23.Link.Layout — output layout and relocation: merge input sections by class (text, rodata,
  data, bss, .init_array, .fini_array, .preinit_array) honouring alignment, merge the SHF_TLS
  sections (.tdata/.tbss) into the TLS template (x86-64 variant II, local-exec), assign virtual
  addresses (text at `defaultBase+0x1000`, one page-aligned segment per class, the TLS block in
  its own R+W segment after the data segment), compute symbol addresses (globals, locals,
  section symbols per object; TLS symbols carry their offset within the TLS block), apply
  relocations with overflow checks (R_X86_64_64/PC32/PLT32/32/32S, TLS: TPOFF32/TPOFF64/
  DTPOFF32/DTPOFF64/DTPMOD64; every other relocation type is rejected with a diagnostic
  naming the file, section, offset and type — never silently resolved as S+A), collect the
  non-alloc sections (.debug_* etc.) into merged output sections with their relocations
  applied, and produce the `ExecImage` with entry `_start`, the symbol list and the section
  header table.  The constructor arrays are ordered by priority (`.init_array.N` ascending,
  plain sections last in link order), the .preinit_array entries are merged in front of the
  .init_array region, and the merged .fini_array is emitted in reverse entry order (task
  PH2-FIX-CTOR).

  OWNER: task PH2-LINK-TLS (extends the phase-2 layout of task W2-LAYOUT).
-/
import C23.Core.Obj
import Std.Data.HashMap

namespace C23.Link
open C23.Obj

structure LinkConfig where
  entry : String := "_start"
  deriving Repr, Inhabited

def alignUpN (n a : Nat) : Nat := if a == 0 then n else (n + a - 1) / a * a

/-- Value to store for a relocation (before truncation to the field size). -/
def relocValue (t : RelocType) (s a p : Int) : Int :=
  match t with
  | .abs64 | .abs32 | .abs32s => s + a
  | .pc32 | .plt32 => s + a - p
  -- phase 2: TLS relocations are computed by `tlsRelocValue` (they need the TLS block size);
  -- the remaining GOT/dynamic forms are phase 3
  | _ => s + a

/-- ELF name of a relocation type, for diagnostics. -/
def relocElfName : RelocType → String
  | .abs64 => "R_X86_64_64"
  | .abs32 => "R_X86_64_32"
  | .abs32s => "R_X86_64_32S"
  | .pc32 => "R_X86_64_PC32"
  | .plt32 => "R_X86_64_PLT32"
  | .gotpcrel => "R_X86_64_GOTPCREL"
  | .gotpcrelx => "R_X86_64_GOTPCRELX"
  | .rexGotpcrelx => "R_X86_64_REX_GOTPCRELX"
  | .gottpoff => "R_X86_64_GOTTPOFF"
  | .tpoff32 => "R_X86_64_TPOFF32"
  | .tpoff64 => "R_X86_64_TPOFF64"
  | .dtpoff32 => "R_X86_64_DTPOFF32"
  | .dtpoff64 => "R_X86_64_DTPOFF64"
  | .dtpmod64 => "R_X86_64_DTPMOD64"
  | .tlsgd => "R_X86_64_TLSGD"
  | .tlsld => "R_X86_64_TLSLD"
  | .copy => "R_X86_64_COPY"
  | .globDat => "R_X86_64_GLOB_DAT"
  | .jumpSlot => "R_X86_64_JUMP_SLOT"
  | .relative => "R_X86_64_RELATIVE"
  | .pc64 => "R_X86_64_PC64"
  | .gotoff64 => "R_X86_64_GOTOFF64"
  | .gotpc32 => "R_X86_64_GOTPC32"

/-- Relocation types the static linker actually implements.  Anything else must be rejected
    with a diagnostic naming the file, section, offset and type — never silently resolved as
    `S+A` (task PH2-FIX-CTOR).  Implemented: the plain data/code forms, the PC-relative and
    PLT forms, the GOT-based forms (GOTPCREL/GOTPCRELX/REX_GOTPCRELX, GOTTPOFF) and the
    local-exec TLS forms (TPOFF32/64, DTPOFF32/64, DTPMOD64). -/
def relocSupported : RelocType → Bool
  | .abs64 | .abs32 | .abs32s | .plt32 | .pc32
  | .gotpcrel | .gotpcrelx | .rexGotpcrelx
  | .tpoff32 | .tpoff64 | .dtpoff32 | .dtpoff64 | .dtpmod64
  | .gottpoff => true
  | _ => false

/-- Can the relocated value be stored in the field of relocation type `t`?  `_32` is
    zero-extended (unsigned 32-bit); the PC-relative forms and `_32S` are sign-extended
    (signed 32-bit); 64-bit fields always fit. -/
def relocFits : RelocType → Int → Bool
  | .abs64, _ => true
  | .copy, _ => true
  | .globDat, _ => true
  | .jumpSlot, _ => true
  | .relative, _ => true
  | .dtpmod64, _ => true
  | .dtpoff64, _ => true
  | .tpoff64, _ => true
  | .pc64, _ => true
  | .gotoff64, _ => true
  | .abs32, v => 0 ≤ v && v ≤ 4294967295
  | _, v => -2147483648 ≤ v && v ≤ 2147483647

/-- Value of a TLS relocation: `off` = offset of the symbol within the TLS block, `a` the
    addend, `tlsSize` = round_up(PT_TLS p_memsz, p_align) — the distance from the block start
    to the TCB (x86-64 TLS variant II, local-exec: `sym@tpoff = off - tlsSize`, negative). -/
def tlsRelocValue (t : RelocType) (off a tlsSize : Int) : Int :=
  match t with
  | .tpoff32 | .tpoff64 => off + a - tlsSize
  | .dtpoff32 | .dtpoff64 => off
  | .dtpmod64 => 1
  | _ => off + a

/-- Is this a TLS relocation (resolved against the TLS block, not a virtual address)? -/
def isTlsReloc (t : RelocType) : Bool :=
  match t with
  | .tpoff32 | .tpoff64 | .dtpoff32 | .dtpoff64 | .dtpmod64 => true
  | _ => false

/-- Classify an input section into the output classes: 0 = read-execute, 1 = read-only data,
    2 = read-write data, 3 = nobits, 4 = .init_array, 5 = .fini_array, 6 = .preinit_array.
    The flags decide; the name only breaks ties for sections without distinguishing flags, so
    arbitrary section names (`.text.startup`, `.data.rel.ro`, `.rodata.str1.1`, `.bss`, ...)
    land in the right segment.  TLS sections never reach this (they go into the TLS template).
    The constructor arrays are recognised by section type or name *before* the flags: GNU ld
    collects them by type, and the assembler may emit them without the W flag (task
    PH2-FIX-CTOR). -/
def classOf (s : Section) : Nat :=
  if s.exec then 0
  else if s.name.startsWith ".preinit_array" then 6   -- before the type check: the
                                                      -- assembler types it @init_array
  else if s.shType == SHT_INIT_ARRAY || s.name.startsWith ".init_array" then 4
  else if s.shType == SHT_FINI_ARRAY || s.name.startsWith ".fini_array" then 5
  else if s.name.startsWith ".preinit_array" then 6
  else if s.nobits then 3
  else if s.write then 2
  else if s.name.startsWith ".bss" then 3
  else if s.name.startsWith ".tdata" then 2
  else if s.name.startsWith ".tbss" then 3
  else if s.name.startsWith ".text" then 0
  else if s.name.startsWith ".data" then 2
  else 1

/-- Sentinel priority of a plain (unnumbered) constructor-array section. -/
def arrayPrioPlain : Nat := 0x100000000

/-- Priority of a constructor-array section: `.init_array.00101` / `.fini_array.00101` /
    `.preinit_array.00101` carry the 5-digit priority `101`; a plain section (no numeric
    suffix) sorts after all numbered ones, in link order.  Matches GNU ld / lld. -/
def arrayPrio (name : String) : Nat :=
  match name.splitOn "." with
  | _ :: _ :: suf :: _ => suf.toNat?.getD arrayPrioPlain
  | _ => arrayPrioPlain

/-- One constructor-array entry waiting for its output offset. -/
structure ArrEnt where
  obj : Nat
  sec : Nat
  cls : Nat
  align : Nat
  size : Nat
  prio : Nat

/-- Does this section belong to the TLS template?  SHF_TLS decides; the names `.tdata*`/
    `.tbss*` are honoured too (the object reader cannot recover the flag from every input). -/
def isTlsSection (s : Section) : Bool :=
  s.tls || s.name.startsWith ".tdata" || s.name.startsWith ".tbss"

/-- Placement of one input section in the output image. -/
inductive SecPlace where
  /-- merged into output class `c` at byte `off` within the class -/
  | cls (c off : Nat)
  /-- merged into the TLS template at byte `off` -/
  | tls (off : Nat)
  /-- merged into non-alloc output group `g` at byte `off` -/
  | dbg (g : Nat) (off : Nat)
  deriving Inhabited

/-- Names the linker provides itself when the program has no such array (empty iteration). -/
def linkerProvided (n : String) : Bool :=
  n == "__init_array_start" || n == "__init_array_end" ||
  n == "__fini_array_start" || n == "__fini_array_end" ||
  n == "__preinit_array_start" || n == "__preinit_array_end" ||
  -- GNU as emits an undefined `_GLOBAL_OFFSET_TABLE_` in TLS objects; ld defines it.
  n == "_GLOBAL_OFFSET_TABLE_" ||
  -- task PIE-CORE: rcrt1.o (the self-relocating static PIE start file) references `_DYNAMIC`;
  -- the static PIE linker defines it at the `.dynamic` address.
  n == "_DYNAMIC"

/-! ## String-literal merge sections (SHF_MERGE | SHF_STRINGS)

Input sections with both flags hold NUL-terminated strings of a fixed element width
(`.rodata.str1.1` for `char`/`u8` literals, `.rodata.str1.2`/`.str1.4` for wide ones).
The linker splits every such input section into whole units (a unit = the bytes up to and
including the terminating zero unit; a trailing unterminated tail stays its own unit),
deduplicates equal units across all inputs — including tail merging, a unit that is a
tail of an already-placed unit shares the tail, like GNU ld — and rewrites every
relocation that reaches into these sections (symbol value + addend) to the merged offset.
Literals with embedded NULs are handled by the same split: each NUL-terminated piece is
merged on its own and interior pointers relocate into the right piece. -/

/-- Is this input section a string-merge section (SHF_MERGE|SHF_STRINGS with contents)? -/
def isStrMerge (s : Section) : Bool := s.merge && s.strings && !s.nobits

/-- Element size of a string-merge section: the suffix of the name (`.rodata.str1.1`),
    else the recorded `entSize`, else 1. -/
def strEntSize (s : Section) : Nat :=
  let tail := (s.name.splitOn ".").reverse.head?.getD ""
  (tail.toNat?).getD (if 0 < s.entSize then s.entSize else 1)

/-- One dedup group: the merged units of all string-merge input sections of one output
    class and element width. `frags` keeps every placed unit for tail matching. -/
private structure StrGroup where
  cls : Nat
  entSize : Nat
  buf : Array UInt8
  frags : Array (Array UInt8 × Nat)
  exact : Std.HashMap (Array UInt8) Nat
  deriving Inhabited

/-- One offset rewrite for a merged input section: bytes at `oldOff` (a unit start) live
    at `newOff` in the group buffer; offsets inside the unit shift by the same delta. -/
private structure StrMapEntry where
  oldOff : Nat
  newOff : Nat
  len : Nat

/-- Does `b` end with `tail`? -/
def endsWithBytes (b tail : Array UInt8) : Bool :=
  tail.size ≤ b.size &&
    (Array.range tail.size).all (fun k => b[b.size - tail.size + k]! == tail[k]!)

/-- Split `data` into NUL-terminated units of `e` bytes: (start, length) pairs covering
    all of `data`; the last unit may be an unterminated tail. -/
def splitStrUnits (data : Array UInt8) (e : Nat) : Array (Nat × Nat) := Id.run do
  let n := data.size
  let mut out : Array (Nat × Nat) := #[]
  let mut i : Nat := 0
  while i < n do
    let mut j := i
    while j + e ≤ n && !((Array.range e).all (fun k => data[j + k]! == 0)) do
      j := j + e
    if j + e ≤ n then
      out := out.push (i, j + e - i)
      i := j + e
    else
      out := out.push (i, n - i)
      i := n
  return out

def link (cfg : LinkConfig) (objs : Array ObjFile) : CResult ExecImage := do
  -- 0. string-merge sections: split their contents into NUL-terminated units and
  --    deduplicate the units across all inputs (equal units, and units that are a tail
  --    of an already-placed unit, share one copy in a per-class/width group buffer)
  let mut groups : Array StrGroup := #[]
  let mut secGroups : Array (Array (Option Nat)) := #[]
  let mut secMaps : Array (Array (Option (Array StrMapEntry))) := #[]
  for o in objs do
    let mut gs : Array (Option Nat) := Array.mkArray o.sections.size (none : Option Nat)
    let mut ms : Array (Option (Array StrMapEntry)) := Array.mkArray o.sections.size (none : Option (Array StrMapEntry))
    for si in [0:o.sections.size] do
      let s := o.sections[si]!
      if isStrMerge s then
        let e := max (strEntSize s) 1
        -- our own `.rodata.str1.N` carries a spurious W (the assembler marks every named
        -- section writable); the name, not the flag, decides the class
        let c : Nat := if s.name.startsWith ".rodata" then 1 else classOf s
        let mut gi : Nat := 0
        match groups.findIdx? (fun g => g.cls == c && g.entSize == e) with
        | some i => gi := i
        | none =>
          groups := groups.push { cls := c, entSize := e, buf := #[], frags := #[], exact := {} }
          gi := groups.size - 1
        let mut m : Array StrMapEntry := #[]
        for (st, ln) in splitStrUnits s.data e do
          let unit := (Array.range ln).map (fun k => s.data[st + k]!)
          let g0 := groups[gi]!
          let (off, fresh) :=
            match g0.exact.get? unit with
            | some x => (x, false)
            | none =>
              match g0.frags.find? (fun (p : Array UInt8 × Nat) => endsWithBytes p.1 unit) with
              | some p => (p.2 + (p.1.size - unit.size), false)
              | none => (g0.buf.size, true)
          if fresh then
            groups := groups.set! gi { g0 with
              buf := g0.buf ++ unit, frags := g0.frags.push (unit, off), exact := g0.exact.insert unit off }
          m := m.push { oldOff := st, newOff := off, len := ln }
        ms := ms.set! si (some m)
        gs := gs.set! si (some gi)
    secGroups := secGroups.push gs
    secMaps := secMaps.push ms
  -- the merged group buffers take their space after the normal sections of the class
  let mut groupOff : Array Nat := #[]
  -- 1. place sections: place[obj][sec]
  let mut sizes : Array Nat := #[0, 0, 0, 0, 0, 0, 0]
  let mut bssAlign : Nat := 16
  let mut tlsAlign : Nat := 1
  let mut tdCur : Nat := 0    -- end of the initialised TLS part (.tdata)
  let mut tbCur : Nat := 0    -- end of the whole TLS template (.tdata + .tbss)
  let mut place : Array (Array SecPlace) := #[]
  for o in objs do
    place := place.push (Array.mkArray o.sections.size (.cls 0 0))
  let mut arrEnts : Array ArrEnt := #[]
  -- TLS: .tdata first (all objects), so .tbss can be placed after all of it
  for oi in [0:objs.size] do
    let o := objs[oi]!
    let mut ps := place[oi]!
    for si in [0:o.sections.size] do
      let s := o.sections[si]!
      if !s.nobits && (s.tls || s.name.startsWith ".tdata") then
        tdCur := alignUpN tdCur (max s.align 1) + s.size
        tlsAlign := max tlsAlign (max s.align 1)
        ps := ps.set! si (.tls (tdCur - s.size))
    place := place.set! oi ps
  tbCur := tdCur
  -- everything else: .tbss, the seven classes, the non-alloc groups
  let mut dbgNames : Array String := #[]
  let mut dbgSizes : Array Nat := #[]
  let mut dbgAligns : Array Nat := #[]
  for oi in [0:objs.size] do
    let o := objs[oi]!
    let mut ps := place[oi]!
    for si in [0:o.sections.size] do
      let s := o.sections[si]!
      if !s.nobits && (s.tls || s.name.startsWith ".tdata") then
        continue   -- placed by the first sweep
      if s.alloc then
        if s.nobits && (s.tls || s.name.startsWith ".tbss") then
          let off := alignUpN tbCur (max s.align 1)
          tbCur := off + s.size
          tlsAlign := max tlsAlign (max s.align 1)
          ps := ps.set! si (.tls off)
        else if isStrMerge s then
          -- placed by its string-merge group: no space of its own
          ps := ps.set! si (.cls (groups[secGroups[oi]![si]!.get!]!.cls) 0)
        else
          let c := classOf s
          if c == 4 || c == 5 || c == 6 then
            -- constructor-array entries: collected here, ordered by priority below
            arrEnts := arrEnts.push { obj := oi, sec := si, cls := c,
                                      align := max s.align 1, size := s.size,
                                      prio := arrayPrio s.name }
          else
            sizes := sizes.set! c (alignUpN sizes[c]! (max s.align 1) + s.size)
            if c == 3 then bssAlign := max bssAlign (max s.align 1)
            ps := ps.set! si (.cls c (sizes[c]! - s.size))
      else
        let g0 := dbgNames.findIdx? (fun n => n == s.name)
        let g := g0.getD dbgNames.size
        if g0.isNone then
          dbgNames := dbgNames.push s.name
          dbgSizes := dbgSizes.push 0
          dbgAligns := dbgAligns.push 1
        let off := alignUpN dbgSizes[g]! (max s.align 1)
        dbgSizes := dbgSizes.set! g (off + s.size)
        dbgAligns := dbgAligns.set! g (max dbgAligns[g]! (max s.align 1))
        ps := ps.set! si (.dbg g off)
    place := place.set! oi ps
  -- constructor entries: order them by priority (numbered sections ascending, plain
  -- sections last in link order); the .preinit_array entries are merged in front of the
  -- .init_array entries so that one forward walk of the merged region runs preinit, then
  -- init (task PH2-FIX-CTOR).  The output has no separate .preinit_array section.
  let mut arrOff4 : Nat := 0
  let mut preinitSize : Nat := 0
  for e in (arrEnts.filter (·.cls == 6)).insertionSort (fun a b => a.prio < b.prio)
      ++ (arrEnts.filter (·.cls == 4)).insertionSort (fun a b => a.prio < b.prio) do
    let o := alignUpN arrOff4 e.align
    place := place.set! e.obj ((place[e.obj]!).set! e.sec (.cls 4 o))
    arrOff4 := o + e.size
    if e.cls == 6 then preinitSize := arrOff4
  let mut arrOff5 : Nat := 0
  for e in (arrEnts.filter (·.cls == 5)).insertionSort (fun a b => a.prio < b.prio) do
    let o := alignUpN arrOff5 e.align
    place := place.set! e.obj ((place[e.obj]!).set! e.sec (.cls 5 o))
    arrOff5 := o + e.size
  sizes := sizes.set! 4 arrOff4
  sizes := sizes.set! 5 arrOff5
  -- the merged string groups take their space after the normal sections of the class
  for g in [0:groups.size] do
    let gr := groups[g]!
    let off := alignUpN sizes[gr.cls]! (max gr.entSize 1)
    groupOff := groupOff.push off
    sizes := sizes.set! gr.cls (off + gr.buf.size)
  -- the GOT (task PH2-PIC): one slot per GOT-form relocation occurrence (GOTPCREL/GOTPCRELX
  -- for addresses, GOTTPOFF for initial-exec TLS), placed at the end of the read-only data
  -- class.  No dedup by symbol name: a local symbol is relocated against its section symbol
  -- plus an addend, so two accesses to different statics of one TU share the name but need
  -- different slot values.
  let gotKeyOf : RelocType → Option Bool
    | .gotpcrel | .gotpcrelx | .rexGotpcrelx => some false
    | .gottpoff => some true
    | _ => none
  let mut gotCount := 0
  for o in objs do
    for s in o.sections do
      for r in s.relocs do
        if gotKeyOf r.type |>.isSome then
          gotCount := gotCount + 1
  -- with no GOT-form relocation the layout is byte-identical to the pre-PIC one
  let gotOff := if gotCount == 0 then sizes[1]! else alignUpN sizes[1]! 8
  if gotCount > 0 then
    sizes := sizes.set! 1 (gotOff + 8 * gotCount)
  let page : Nat := 0x1000
  let textAddr := defaultBase + page
  let roAddr := alignUpN (textAddr + sizes[0]!) page
  let dataAddr := alignUpN (roAddr + sizes[1]!) page
  -- the constructor arrays chain after .data, 16-byte aligned only when present, so empty
  -- arrays never open alignment gaps in front of .bss
  let arrBase (prevEnd sz : Nat) : Nat := if sz > 0 then alignUpN prevEnd 16 else prevEnd
  let arr4Addr := arrBase (dataAddr + sizes[2]!) sizes[4]!
  let arr5Addr := arrBase (arr4Addr + sizes[4]!) sizes[5]!
  let arr6Addr := arrBase (arr5Addr + sizes[5]!) sizes[6]!
  let bssAddr := alignUpN (arr6Addr + sizes[6]!) bssAlign
  let classBase := #[textAddr, roAddr, dataAddr, bssAddr, arr4Addr, arr5Addr, arr6Addr]
  -- the image in memory ends at the bss end; the file data may reach further (constructor
  -- arrays without any bss), so the segment size covers both
  let rwEnd := max (bssAddr + sizes[3]!) (arr6Addr + sizes[6]!)
  let hasRw := sizes[2]! + sizes[3]! + sizes[4]! + sizes[5]! + sizes[6]! > 0
  let hasTls := tbCur > 0
  let tlsAddr := alignUpN (if hasRw then rwEnd else dataAddr) page
  let tlsTotal := alignUpN tbCur tlsAlign
  let secAddr (oi si : Nat) : Nat :=
    match place[oi]![si]! with
    | .cls c off => classBase[c]! + off
    | .tls off => off          -- TLS symbols carry their offset within the block
    | .dbg g off => off
  -- merged offset of byte `off` of input section `si` of object `oi` (identity for
  -- non-merged sections)
  let mapStrOff (oi si off : Nat) : Nat :=
    match secMaps[oi]![si]! with
    | some m => (m.find? (fun e => off ≥ e.oldOff && off < e.oldOff + e.len)).map
        (fun e => e.newOff + (off - e.oldOff)) |>.getD off
    | none => off
  -- address of byte `off` of input section `si` of object `oi`: merged string sections
  -- resolve through their group buffer and offset map
  let addrIn (oi si off : Nat) : Nat :=
    match secGroups[oi]![si]! with
    | some gi => classBase[groups[gi]!.cls]! + groupOff[gi]! + mapStrOff oi si off
    | none => secAddr oi si + off
  -- 2. symbol table: the first definition of a name wins, a strong definition overrides a
  --    weak one, two strong definitions of one name are an error
  let mut symAddr : Std.HashMap String Nat := {}
  let mut symStrong : Std.HashMap String Bool := {}
  let mut symSize : Std.HashMap String Nat := {}
  let mut symOrder : Array String := #[]
  for oi in [0:objs.size] do
    for sym in objs[oi]!.symbols do
      if sym.bind == .local then continue
      if let some si := sym.sec then
        let a := addrIn oi si sym.value
        if symAddr.contains sym.name then
          if sym.bind == .global then
            if symStrong.get? sym.name == some true then
              fail s!"multiple definition of `{sym.name}'"
            symAddr := symAddr.insert sym.name a
            symStrong := symStrong.insert sym.name true
            symSize := symSize.insert sym.name sym.size
        else
          symAddr := symAddr.insert sym.name a
          symStrong := symStrong.insert sym.name (sym.bind == .global)
          symSize := symSize.insert sym.name sym.size
          symOrder := symOrder.push sym.name
  -- symbols that are declared undefined: weak ones resolve to 0 unless the name is also
  -- strongly undefined
  let mut undefKind : Std.HashMap String Bool := {}   -- true = weak, false = strong
  for o in objs do
    for sym in o.symbols do
      if sym.sec.isNone && sym.bind != .local then
        if sym.bind == .global then
          undefKind := undefKind.insert sym.name false
        else if !(undefKind.contains sym.name) then
          undefKind := undefKind.insert sym.name true
  -- linker-provided boundary symbols, defined for every program (start = end for an
  -- empty array) so that startup code referencing them always links.  The init bounds
  -- cover the merged preinit+init region: the libc constructor runner walks it forward,
  -- which yields the GNU order preinit_array, then .init_array (task PH2-FIX-CTOR).
  if !symAddr.contains "__init_array_start" then
    symAddr := symAddr.insert "__init_array_start" arr4Addr
    symAddr := symAddr.insert "__init_array_end" (arr4Addr + sizes[4]!)
    symSize := symSize.insert "__init_array_start" 0
    symSize := symSize.insert "__init_array_end" 0
  if !symAddr.contains "__fini_array_start" then
    symAddr := symAddr.insert "__fini_array_start" arr5Addr
    symAddr := symAddr.insert "__fini_array_end" (arr5Addr + sizes[5]!)
    symSize := symSize.insert "__fini_array_start" 0
    symSize := symSize.insert "__fini_array_end" 0
  if !symAddr.contains "__preinit_array_start" then
    symAddr := symAddr.insert "__preinit_array_start" arr4Addr
    symAddr := symAddr.insert "__preinit_array_end" (arr4Addr + preinitSize)
    symSize := symSize.insert "__preinit_array_start" 0
    symSize := symSize.insert "__preinit_array_end" 0
  for nm in ["__init_array_start", "__init_array_end", "__fini_array_start", "__fini_array_end",
      "__preinit_array_start", "__preinit_array_end"] do
    if symAddr.contains nm then symOrder := symOrder.push nm
  -- 3. copy the section contents into the class buffers
  let mut bufs : Array (Array UInt8) :=
    #[Array.mkArray sizes[0]! 0x90, Array.mkArray sizes[1]! 0, Array.mkArray sizes[2]! 0,
      Array.mkArray 0 0, Array.mkArray sizes[4]! 0, Array.mkArray sizes[5]! 0, Array.mkArray sizes[6]! 0]
  let mut dbgBufs : Array (Array UInt8) := dbgSizes.map (fun n => Array.mkArray n 0)
  let mut tdataBuf : Array UInt8 := Array.mkArray tdCur 0
  let copyInto (dst : Array UInt8) (src : Array UInt8) (pos : Nat) : Array UInt8 := Id.run do
    let mut b := dst
    for k in [0:src.size] do
      b := b.set! (pos + k) src[k]!
    b
  -- the merged string group buffers land after the copied sections of their class
  for g in [0:groups.size] do
    let gr := groups[g]!
    if gr.cls != 3 then
      bufs := bufs.set! gr.cls (copyInto bufs[gr.cls]! gr.buf groupOff[g]!)
  for oi in [0:objs.size] do
    let o := objs[oi]!
    for si in [0:o.sections.size] do
      let s := o.sections[si]!
      match place[oi]![si]! with
      | .cls c off =>
        if c != 3 && !s.nobits && secGroups[oi]![si]!.isNone then
          bufs := bufs.set! c (copyInto bufs[c]! s.data off)
      | .tls off =>
        if !s.nobits then
          tdataBuf := copyInto tdataBuf s.data off
      | .dbg g off =>
        dbgBufs := dbgBufs.set! g (copyInto dbgBufs[g]! s.data off)
  -- 4. relocations
  let tlsSize : Int := tlsTotal
  let lookup (n : String) : CResult Nat := do
    match symAddr.get? n with
    | some a => return a
    | none =>
      if undefKind.get? n == some true then return 0
      else if linkerProvided n then return 0
      else fail s!"undefined reference to `{n}'"
  -- GOT slots are filled while the relocations are applied (one slot per GOT-form
  -- relocation, in encounter order): a non-GOT-form slot value needs the section-symbol /
  -- addend resolution of the very relocation that references it
  let gotBase : Nat := classBase[1]! + gotOff
  let gotAddr (idx : Nat) : Nat := gotBase + 8 * idx
  let mut gotNext : Nat := 0
  for oi in [0:objs.size] do
    let o := objs[oi]!
    let lookupLocal (n : String) : CResult Nat := do
      match o.symbols.find? (fun y => y.name == n && y.sec.isSome && y.bind == .local) with
      | some y => return addrIn oi y.sec.get! y.value
      | none => lookup n
    for si in [0:o.sections.size] do
      let s := o.sections[si]!
      for r in s.relocs do
        unless relocSupported r.type do
          fail s!"{o.name}: unimplemented relocation {relocElfName r.type} (type {r.type.elfNum}) in section '{s.name}' at offset {r.offset} against `{r.sym}'"
        -- a symbol in a merged string section: for a section symbol the addend is an
        -- offset into the input section, so fold it in before mapping through the merge
        -- (the pc32 adjustment -4 is part of the relocation, not an offset into the
        -- section); for a named local symbol map the symbol itself and apply the addend
        -- arithmetically afterwards — it may reach outside the symbol's unit (e.g. `-1`
        -- to include the byte a tail-merged string now shares with a longer one)
        -- the -4 is the pc32 adjustment (the displacement field is the last 4 bytes of the
        -- instruction); the GOT forms resolve to a slot address the same way
        let adj : Int := match r.type with
          | .pc32 | .plt32 | .gotpcrel | .gotpcrelx | .rexGotpcrelx | .gottpoff => -4
          | _ => 0
        let (S, a) ←
          match o.symbols.find? (fun y => y.name == r.sym && y.sec.isSome && y.bind == .local) with
          | some y =>
              let ysi := y.sec.get!
              match secGroups[oi]![ysi]! with
              | some _ =>
                  if y.kind == .section then
                    let off : Int := ((y.value : Int) + r.addend) - adj
                    pure (addrIn oi ysi (max off 0 |>.toNat), adj)
                  else
                    pure (addrIn oi ysi y.value, r.addend)
              | none => pure (secAddr oi ysi + y.value, r.addend)
          | none => pure (← lookup r.sym, r.addend)
        let P := addrIn oi si r.offset
        let v ←
          match isTlsReloc r.type, gotKeyOf r.type with
          | true, _ => pure (tlsRelocValue r.type S a tlsSize)
          | false, some tls => do
              -- fill this relocation's own slot: a non-TLS slot holds the referenced
              -- address; a TLS slot the initial-exec tpoff (offset within the TLS block
              -- minus the block size, negative).  `S` already carries a section symbol's
              -- addend; for a named symbol the addend minus the pc32 adjustment folds in
              -- arithmetically (it is -4 for our GOT forms, i.e. a no-op).
              let va : Int := S + (a - adj)
              let v8 : Int := if tls then va - tlsSize else va
              let bs8 := leBytesInt 8 v8
              let mut b8 := bufs[1]!
              for j in [0:8] do
                b8 := b8.set! (gotOff + 8 * gotNext + j) bs8[j]!
              bufs := bufs.set! 1 b8
              let gi := gotNext
              gotNext := gi + 1
              -- the slot address plays the role of `S`; the -4 is the pc32 adjustment
              -- (independent of `a`, which for a section symbol is the offset into the
              -- section, already folded into the slot value above)
              pure ((gotAddr gi : Int) - 4 - P)
          | false, none => pure (relocValue r.type S a P)
        unless relocFits r.type v do
          fail s!"relocation truncated to fit: {relocElfName r.type} against symbol `{r.sym}'"
        let bs := leBytesInt r.type.size v
        match place[oi]![si]! with
        | .cls c off =>
          if c != 3 then
            let wOff := match secGroups[oi]![si]! with
              | some gi => groupOff[gi]! + mapStrOff oi si r.offset
              | none => off + r.offset
            let mut b := bufs[c]!
            for k in [0:bs.length] do
              b := b.set! (wOff + k) bs[k]!
            bufs := bufs.set! c b
        | .tls off =>
          let mut b := tdataBuf
          for k in [0:bs.length] do
            b := b.set! (off + r.offset + k) bs[k]!
          tdataBuf := b
        | .dbg g off =>
          let mut b := dbgBufs[g]!
          for k in [0:bs.length] do
            b := b.set! (off + r.offset + k) bs[k]!
          dbgBufs := dbgBufs.set! g b
  -- The merged .fini_array is emitted in reverse entry order: glibc's call_fini walks the
  -- array backwards (last entry first), while our libc's destructor runner walks it
  -- forwards, so the linker reverses the entries once here to get the GNU order
  -- (destructors of the last-registered constructor run first; task PH2-FIX-CTOR).
  if sizes[5]! > 0 && sizes[5]! % 8 == 0 then
    let n := sizes[5]! / 8
    let src := bufs[5]!
    let mut rb : Array UInt8 := Array.mkArray sizes[5]! 0
    for i in [0:n] do
      for j in [0:8] do
        rb := rb.set! (i * 8 + j) (src[(n - 1 - i) * 8 + j]!)
    bufs := bufs.set! 5 rb
  -- 5. entry point and segments
  let some entry := symAddr.get? cfg.entry | fail s!"undefined entry symbol `{cfg.entry}'"
  let mut segs : Array Segment := #[{ vaddr := textAddr, data := bufs[0]!, memSize := sizes[0]!, exec := true }]
  if sizes[1]! > 0 then
    segs := segs.push { vaddr := roAddr, data := bufs[1]!, memSize := sizes[1]! }
  if sizes[2]! + sizes[3]! + sizes[4]! + sizes[5]! + sizes[6]! > 0 then
    -- file data: .data, then the constructor arrays (16-byte aligned); the tail up to
    -- `rwEnd` is bss (zero-filled at load time, not in the file)
    let dataEnd := arr6Addr + sizes[6]!
    let mut rw : Array UInt8 := Array.mkArray (dataEnd - dataAddr) 0
    rw := copyInto rw bufs[2]! 0
    rw := copyInto rw bufs[4]! (arr4Addr - dataAddr)
    rw := copyInto rw bufs[5]! (arr5Addr - dataAddr)
    rw := copyInto rw bufs[6]! (arr6Addr - dataAddr)
    segs := segs.push { vaddr := dataAddr, data := rw, memSize := rwEnd - dataAddr, write := true }
  if hasTls then
    segs := segs.push { vaddr := tlsAddr, data := tdataBuf, memSize := tlsTotal, write := true }
  let tlsImg : Option TlsImage :=
    if hasTls then some { vaddr := tlsAddr, data := tdataBuf, memSize := tlsTotal, align := tlsAlign } else none
  -- 6. section header table: the loaded classes, then the non-alloc groups
  let mut secs : Array ExecSection := #[]
  if sizes[0]! > 0 then
    secs := secs.push { name := ".text", shType := SHT_PROGBITS, flags := SHF_ALLOC + SHF_EXECINSTR, addr := textAddr, size := sizes[0]!, align := 16 }
  if sizes[1]! > 0 then
    secs := secs.push { name := ".rodata", shType := SHT_PROGBITS, flags := SHF_ALLOC, addr := roAddr, size := sizes[1]!, align := 16 }
  if sizes[2]! > 0 then
    secs := secs.push { name := ".data", shType := SHT_PROGBITS, flags := SHF_ALLOC + SHF_WRITE, addr := dataAddr, size := sizes[2]!, align := 16 }
  if sizes[4]! > 0 then
    secs := secs.push { name := ".init_array", shType := SHT_INIT_ARRAY, flags := SHF_ALLOC + SHF_WRITE, addr := arr4Addr, size := sizes[4]!, align := 8, entSize := 8 }
  if sizes[5]! > 0 then
    secs := secs.push { name := ".fini_array", shType := SHT_FINI_ARRAY, flags := SHF_ALLOC + SHF_WRITE, addr := arr5Addr, size := sizes[5]!, align := 8, entSize := 8 }
  if sizes[6]! > 0 then
    secs := secs.push { name := ".preinit_array", shType := SHT_INIT_ARRAY, flags := SHF_ALLOC + SHF_WRITE, addr := arr6Addr, size := sizes[6]!, align := 8, entSize := 8 }
  if sizes[3]! > 0 then
    secs := secs.push { name := ".bss", shType := SHT_NOBITS, flags := SHF_ALLOC + SHF_WRITE, addr := bssAddr, size := sizes[3]!, align := bssAlign }
  if hasTls then
    secs := secs.push { name := ".tdata", shType := SHT_PROGBITS, flags := SHF_ALLOC + SHF_WRITE + SHF_TLS, addr := tlsAddr, size := tdCur, align := tlsAlign }
    if tbCur > tdCur then
      secs := secs.push { name := ".tbss", shType := SHT_NOBITS, flags := SHF_ALLOC + SHF_WRITE + SHF_TLS, addr := tlsAddr + tdCur, size := tbCur - tdCur, align := tlsAlign }
  for g in [0:dbgNames.size] do
    if dbgSizes[g]! > 0 then
      secs := secs.push { name := dbgNames[g]!, shType := SHT_PROGBITS, flags := 0, addr := 0, data := dbgBufs[g]!, size := dbgSizes[g]!, align := dbgAligns[g]! }
  let symbols := symOrder.map (fun n => (n, (symAddr.get? n).get!, (symSize.get? n).get!))
  return { entry := entry, segments := segs, symbols := symbols, tls := tlsImg, sections := secs }

end C23.Link
