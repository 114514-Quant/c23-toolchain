/-
  C23.Link.Dyn — shared-object linker (ET_DYN, task PH2-P3-SHARED): links relocatable objects
  into an ELF64 shared object the host glibc `ld.so` loads (`c23cc -shared`).

  Layout: base 0, page-aligned segments.  RX segment (`.plt` + `.text`), read-only segment
  (`.dynsym .dynstr .hash .rela.dyn .rela.plt`), writable segment (`.rodata .got .got.plt
  .data .init_array .fini_array .dynamic .bss` — read-only data lives in the writable segment
  because dynamic relocations may point into it, like `.data.rel.ro` in GNU layouts), then the
  TLS template.  Defined globals/weak with default or protected visibility are exported through
  `.dynsym`; references to preemptible symbols go through the GOT/PLT with dynamic relocations
  (GLOB_DAT / JUMP_SLOT / R_X86_64_64 / R_X86_64_TPOFF64).  No lazy binding: DT_FLAGS =
  DF_BIND_NOW, DT_FLAGS_1 = DF_1_NOW.
-/
import C23.Core.Obj
import C23.Link.Layout
import C23.Link.Resolve
import C23.Elf.Dyn
import Std.Data.HashMap

namespace C23.Link
open C23.Obj
open C23.Elf.Dyn

/-! ## Pure helpers (unit-tested in `Tests.Unit.P3.SHARED`) -/

/-- SysV ELF hash of one symbol name (the DT_HASH bucket hash):
    `h = (h << 4) + c` over the low 32 bits, then the top nibble is folded back
    (`h ^= g >> 24; h &= ~g` when the top nibble `g` is nonzero). -/
def elfHash (name : String) : Nat :=
  name.toList.foldl (fun h c =>
    let h1 := (h * 16 + c.toNat) % 0x100000000
    let g := h1 >>> 28
    if g == 0 then h1 else (h1 ^^^ (g * 16)) - g * 0x10000000) 0

/-- The DT_HASH table for `names` (symbol indices are 1-based; index 0 is the null symbol):
    `(nbucket, buckets, chains)` — `buckets[h % nbucket]` heads a chain linked through
    `chains`, terminated by 0. -/
def elfHashTable (names : List String) (nbucket : Nat) : Nat × Array Nat × Array Nat :=
  Id.run do
    let n := names.length + 1
    let nb := max nbucket 1
    let mut buckets : Array Nat := Array.mkArray nb 0
    let mut chains : Array Nat := Array.mkArray n 0
    let mut last : Array Nat := Array.mkArray nb 0
    for i in [0:names.length] do
      let h := i + 1
      let b := elfHash (names.getD i "") % nb
      if buckets[b]! == 0 then
        buckets := buckets.set! b h
      else
        chains := chains.set! last[b]! h
      last := last.set! b h
    (nb, buckets, chains)

/-- One 24-byte ELF64 dynamic symbol table entry. -/
def dynSymEntry (nameOff info vis shndx : Nat) (value : Int) (size : Nat) : List UInt8 :=
  u32 nameOff ++ u8 info ++ u8 vis ++ u16 shndx ++ leBytesInt 8 value ++ u64 size

/-- One 24-byte ELF64 RELA entry. -/
def relaEntry (off symidx typ : Nat) (addend : Int) : List UInt8 :=
  u64 off ++ u64 ((symidx <<< 32) + typ) ++ leBytesInt 8 addend

/-- Write `n` little-endian bytes of `v` into `buf` at `pos`. -/
def writeLe (buf : Array UInt8) (pos n : Nat) (v : Int) : Array UInt8 :=
  Id.run do
    let bs : Array UInt8 := (leBytesInt n v).toArray
    let mut b := buf
    for k in [0:n] do
      b := b.set! (pos + k) (bs.getD k 0)
    b

/-- Copy `src` into `dst` at `pos`. -/
def pasteInto (dst src : Array UInt8) (pos : Nat) : Array UInt8 :=
  Id.run do
    let mut b := dst
    for k in [0:src.size] do
      b := b.set! (pos + k) (src.getD k 0)
    b
/-- What the shared-object link does with one relocation. -/
inductive DynAction where
  /-- resolve at link time against the local definition (no dynamic relocation) -/
  | direct
  /-- a dynamic 8-byte relocation: R_X86_64_64 for data, R_X86_64_GLOB_DAT for a GOT slot,
      R_X86_64_TPOFF64 for an initial-exec TLS offset (R_X86_64_RELATIVE for a local symbol,
      which needs no symbol index) -/
  | dyn64
  /-- a GOT slot plus a PLT entry with R_X86_64_JUMP_SLOT (call of a preemptible function) -/
  | pltJump
  /-- 32-bit non-PIC relocation form: an error in a shared object -/
  | nonPic (reloc : String)
  /-- relocation form not implemented for shared objects -/
  | unsupported (reloc : String)

/-- The dynamic action for relocation `t` against a symbol that is (`preemptible`)
    (default-visibility global/weak, or an import) or not. -/
def dynAction (t : RelocType) (preemptible : Bool) : DynAction :=
  match t with
  | .abs64 => .dyn64
  | .pc32 => if preemptible then .nonPic "R_X86_64_PC32" else .direct
  | .plt32 => if preemptible then .pltJump else .direct
  | .gotpcrel | .gotpcrelx | .rexGotpcrelx => .dyn64
  | .gottpoff => .dyn64
  | .tpoff64 => .dyn64
  | .abs32 => .nonPic "R_X86_64_32"
  | .abs32s => .nonPic "R_X86_64_32S"
  | _ => .unsupported (relocElfName t)

/-- One GOT slot waiting for its dynamic relocation. -/
structure GotSlot where
  /-- initial-exec TLS slot (R_X86_64_TPOFF64) -/
  tls : Bool
  /-- the referenced symbol is preemptible (default-visibility global/weak, or an import) -/
  pre : Bool
  /-- the referenced symbol -/
  sym : String
  /-- dynamic addend of a GLOB_DAT slot (the assembler addend without the -4 pc adjustment) -/
  addend : Int
  /-- TLS template offset of a local TLS symbol -/
  tlsOff : Int
  /-- object the reference comes from (for local-symbol resolution) -/
  obj : Nat
  deriving Inhabited

/-- Options of the shared-object link. -/
structure SharedConfig where
  /-- `-Wl,-soname,NAME` — recorded as `DT_SONAME`. -/
  soname : Option String := none
  deriving Inhabited

/-- Link relocatable objects into a shared object (ET_DYN, base 0). -/
def linkShared (cfg : SharedConfig) (objs : Array ObjFile) : CResult ExecImage := do
  -- the assembler types thread-local objects `@object`; a symbol in a `.tdata`/`.tbss`
  -- section is STT_TLS regardless (the dynamic symbol table needs the right type, and
  -- `symShndx` must name the TLS section instead of falling back to SHN_ABS)
  let objs : Array ObjFile :=
    objs.map (fun o => { o with symbols := o.symbols.map (fun sym =>
      match sym.sec with
      | some si => if isTlsSection o.sections[si]! then { sym with kind := .tls } else sym
      | none => sym) })
  -- 0. input-section placement.  Classes: 0 text (RX), 1 read-only data, 2 data (classes 1
  --    and 2 share the writable segment: dynamic relocations may point into read-only data,
  --    like `.data.rel.ro` in GNU layouts), 3 nobits; 4/5/6 the constructor arrays (preinit
  --    merged into init).  TLS sections go into the template.
  let mut sizes : Array Nat := #[0, 0, 0, 0, 0, 0, 0]
  let mut bssAlign : Nat := 16
  let mut tlsAlign : Nat := 1
  let mut tdCur : Nat := 0    -- end of the initialised TLS part (.tdata)
  let mut tbCur : Nat := 0    -- end of the whole TLS template
  let mut place : Array (Array SecPlace) := #[]
  for o in objs do
    place := place.push (Array.mkArray o.sections.size (SecPlace.cls 0 0))
  for oi in [0:objs.size] do
    let o := objs[oi]!
    let mut ps := place[oi]!
    for si in [0:o.sections.size] do
      let s := o.sections[si]!
      if !s.nobits && isTlsSection s then
        tdCur := alignUpN tdCur (max s.align 1) + s.size
        tlsAlign := max tlsAlign (max s.align 1)
        ps := ps.set! si (SecPlace.tls (tdCur - s.size))
    place := place.set! oi ps
  tbCur := tdCur
  for oi in [0:objs.size] do
    let o := objs[oi]!
    let mut ps := place[oi]!
    for si in [0:o.sections.size] do
      let s := o.sections[si]!
      if s.nobits && isTlsSection s then
        tbCur := alignUpN tbCur (max s.align 1) + s.size
        tlsAlign := max tlsAlign (max s.align 1)
        ps := ps.set! si (SecPlace.tls (tbCur - s.size))
    place := place.set! oi ps
  let mut dbgNames : Array String := #[]
  let mut dbgSizes : Array Nat := #[]
  let mut dbgAligns : Array Nat := #[]
  let mut arrEnts : Array ArrEnt := #[]
  for oi in [0:objs.size] do
    let o := objs[oi]!
    let mut ps := place[oi]!
    for si in [0:o.sections.size] do
      let s := o.sections[si]!
      if isTlsSection s then continue
      if s.alloc then
        let c := classOf s
        if c == 4 || c == 5 || c == 6 then
          arrEnts := arrEnts.push { obj := oi, sec := si, cls := c,
                                    align := max s.align 1, size := s.size, prio := arrayPrio s.name }
        else
          let off := alignUpN sizes[c]! (max s.align 1)
          sizes := sizes.set! c (off + s.size)
          if c == 3 && max s.align 1 > bssAlign then bssAlign := max s.align 1
          ps := ps.set! si (SecPlace.cls c off)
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
        ps := ps.set! si (SecPlace.dbg g off)
    place := place.set! oi ps
  -- the constructor arrays: preinit+init merged in priority order (one forward walk runs
  -- preinit then init, the GNU order), fini in priority order (glibc walks it backwards)
  let mut initOff : Nat := 0
  for e in (arrEnts.filter (·.cls == 6)).insertionSort (fun a b => a.prio < b.prio) ++
      (arrEnts.filter (·.cls == 4)).insertionSort (fun a b => a.prio < b.prio) do
    let off := alignUpN initOff e.align
    let ps := place[e.obj]!
    place := place.set! e.obj (ps.set! e.sec (SecPlace.cls 4 off))
    initOff := off + e.size
  sizes := sizes.set! 4 initOff
  let mut finiOff : Nat := 0
  for e in (arrEnts.filter (·.cls == 5)).insertionSort (fun a b => a.prio < b.prio) do
    let off := alignUpN finiOff e.align
    let ps := place[e.obj]!
    place := place.set! e.obj (ps.set! e.sec (SecPlace.cls 5 off))
    finiOff := off + e.size
  sizes := sizes.set! 5 finiOff
  -- 1. global symbol table: the first definition of a name wins, a strong definition
  --    overrides a weak one; every defined global/weak with default or protected visibility
  --    is exported through .dynsym, every remaining undefined reference becomes an import
  let mut defs : Std.HashMap String (Nat × Symbol) := {}
  let mut defOrder : Array String := #[]
  for oi in [0:objs.size] do
    for sym in objs[oi]!.symbols do
      if sym.bind == .local || sym.sec.isNone then continue
      match defs.get? sym.name with
      | some (_, prev) =>
        if sym.bind == .global && prev.bind != .global then
          defs := defs.insert sym.name (oi, sym)
      | none =>
        defs := defs.insert sym.name (oi, sym)
        defOrder := defOrder.push sym.name
  let exports : Array Symbol :=
    (defOrder.toList.filterMap (fun n =>
      match defs.get? n with
      | some (_, s) =>
        if (s.bind == .global || s.bind == .weak) && (s.visibility == 0 || s.visibility == 3) then
          some s
        else none
      | none => none)).toArray
  let mut undefSeen : Std.HashMap String Bool := {}   -- name → weak?
  let mut undefOrder : Array String := #[]
  for sec in objs do
    for sym in sec.symbols do
      if sym.sec.isNone && sym.bind != .local && !defs.contains sym.name &&
          !linkerProvided sym.name then
        if !(undefSeen.contains sym.name) then
          undefSeen := undefSeen.insert sym.name (sym.bind == .weak)
          undefOrder := undefOrder.push sym.name
        else if sym.bind == .global then
          undefSeen := undefSeen.insert sym.name false
  let imports : Array (String × Bool) :=
    (undefOrder.toList.map (fun n => (n, (undefSeen.get? n).getD false))).toArray
  let mut symIdx : Std.HashMap String Nat := {}
  for i in [0:exports.size] do
    symIdx := symIdx.insert exports[i]!.name (i + 1)
  for i in [0:imports.size] do
    symIdx := symIdx.insert imports[i]!.1 (exports.size + i + 1)
  -- the dynamic string table (built before the addresses: its size is part of the layout)
  let mut dynstr : List UInt8 := [0]
  let mut nameOff : Std.HashMap String Nat := {}
  for n in exports.toList.map (·.name) ++ imports.toList.map (·.1) ++ cfg.soname.toList do
    if !nameOff.contains n then
      let p := C23.Elf.strtabPut dynstr n
      dynstr := p.1
      nameOff := nameOff.insert n p.2
  let dynstrSize := dynstr.length
  -- is this reference preemptible?  (a local definition in the referencing object always
  -- resolves locally; otherwise a default-visibility global/weak definition or an import)
  let preOf (oi : Nat) (nm : String) : Bool :=
    if objs[oi]!.symbols.any (fun t => t.name == nm && t.bind == .local && t.sec.isSome) then
      false
    else
      match defs.get? nm with
      | some (_, d) => (d.bind == .global || d.bind == .weak) && d.visibility == 0
      | none => true
  -- the TLS offset of a local TLS symbol (its placement in the template)
  let tlsOffOf (oi : Nat) (nm : String) : Nat :=
    match objs[oi]!.symbols.find? (fun s => s.name == nm) with
    | some s => match s.sec with
      | some si => match place[oi]![si]! with
        | SecPlace.tls off => off + s.value
        | _ => s.value
      | none => s.value
    | none => 0
  -- 2. the GOT/PLT allocation pass (address-independent: counts and slot indices only)
  let mut slots : Array GotSlot := #[]
  let mut pltSyms : Array String := #[]
  let mut nRelaDyn : Nat := 1   -- .got.plt[0] = &_DYNAMIC (R_X86_64_RELATIVE)

  for oi in [0:objs.size] do
    for si in [0:objs[oi]!.sections.size] do
      match place[oi]![si]! with
      | SecPlace.cls c _ =>
        if c != 3 then
          for r in objs[oi]!.sections[si]!.relocs do
            match r.type with
            | .abs64 => nRelaDyn := nRelaDyn + 1
            | .tpoff64 => nRelaDyn := nRelaDyn + 1
            | .gotpcrel | .gotpcrelx | .rexGotpcrelx | .gottpoff =>
              let tls := r.type == .gottpoff
              let pre := preOf oi r.sym
              slots := slots.push { tls := tls, pre := pre, sym := r.sym,
                                    addend := r.addend + 4,
                                    tlsOff := (Int.ofNat (tlsOffOf oi r.sym)), obj := oi }
              nRelaDyn := nRelaDyn + 1
            | .plt32 =>
              if preOf oi r.sym then
                if !(pltSyms.contains r.sym) then
                  pltSyms := pltSyms.push r.sym
            | _ => pure ()
      | _ => pure ()
  -- 3. the synthetic-section sizes and the segment addresses
  let page : Nat := 0x1000
  let nDynsym := 1 + exports.size + imports.size
  let dynsymSize := 24 * nDynsym
  let nBucket := max 1 (nDynsym / 2)
  let hashSize := 8 + 4 * (nBucket + nDynsym)
  let pltSize := 16 * pltSyms.size
  let gotSize := 8 * slots.size
  let gotpltSize := 24 + 8 * pltSyms.size
  let relaSize := 24 * nRelaDyn
  let relapltSize := 24 * pltSyms.size
  let initSize := sizes[4]!
  let finiSize := sizes[5]!
  let nTags := 11 + (if 0 < pltSyms.size then 3 else 0) +
    (if 0 < initSize then 2 else 0) + (if 0 < finiSize then 2 else 0) +
    (if cfg.soname.isSome then 1 else 0)
  let dynSize := 16 * (nTags + 1)
  let textAddr := page
  let textPad := alignUpN pltSize 16
  let textEnd := textAddr + textPad + sizes[0]!
  let roAddr := max (alignUpN textEnd page) (textAddr + page)
  let dsAddr := roAddr
  let dstrAddr := dsAddr + dynsymSize
  let hashAddr := alignUpN (dstrAddr + dynstrSize) 8
  let relaAddr := alignUpN (hashAddr + hashSize) 8
  let relapltAddr := alignUpN (relaAddr + relaSize) 8
  let roEnd := relapltAddr + relapltSize
  let rwAddr := max (alignUpN roEnd page) (roAddr + page)
  let rodAddr := rwAddr
  let gotAddr := alignUpN (rodAddr + sizes[1]!) 8
  let gtpAddr := gotAddr + gotSize
  let dataAddr := alignUpN (gtpAddr + gotpltSize) 16
  let initAddr := alignUpN (dataAddr + sizes[2]!) 8
  let finAddr := alignUpN (initAddr + initSize) 8
  let dynAddr := alignUpN (finAddr + finiSize) 8
  let bssAddr := alignUpN (dynAddr + dynSize) (max bssAlign 16)
  let rwEnd := bssAddr + sizes[3]!
  let tlsAddr := max (alignUpN rwEnd page) (rwAddr + page)
  let tlsTotal := alignUpN tbCur tlsAlign
  -- 4. the symbol addresses (first definition wins, strong overrides weak)
  let classBase : Array Nat := #[textAddr + textPad, rodAddr, dataAddr, bssAddr, initAddr, finAddr, 0]
  let symAddrOf (nm : String) : Nat :=
    match defs.get? nm with
    | some (doi, d) => match d.sec with
      | some si => match place[doi]![si]! with
        | SecPlace.cls c off => classBase[c]! + off + d.value
        | SecPlace.tls off => off + d.value
        | SecPlace.dbg _ off => off + d.value
      | none => d.value
    | none => 0
  let mut symAddr : Std.HashMap String Nat := {}
  let mut symSize : Std.HashMap String Nat := {}
  let mut symOrder : Array String := #[]
  for nm in defOrder do
    let d := (defs.get? nm).get!
    symAddr := symAddr.insert nm (symAddrOf nm)
    symSize := symSize.insert nm d.2.size
    symOrder := symOrder.push nm
  symAddr := symAddr.insert "__init_array_start" initAddr
  symAddr := symAddr.insert "__init_array_end" (initAddr + initSize)
  symAddr := symAddr.insert "__fini_array_start" finAddr
  symAddr := symAddr.insert "__fini_array_end" (finAddr + finiSize)
  symAddr := symAddr.insert "_GLOBAL_OFFSET_TABLE_" gotAddr
  -- 5. the section buffers
  let mut bufs : Array (Array UInt8) := #[
    Array.mkArray sizes[0]! 0, Array.mkArray sizes[1]! 0, Array.mkArray sizes[2]! 0,
    Array.mkArray 0 0, Array.mkArray sizes[4]! 0, Array.mkArray sizes[5]! 0, Array.mkArray 0 0]
  let mut dbgBufs : Array (Array UInt8) := dbgSizes.map (fun n => Array.mkArray n 0)
  let mut tlsBuf : Array UInt8 := Array.mkArray tdCur 0
  for oi in [0:objs.size] do
    for si in [0:objs[oi]!.sections.size] do
      let s := objs[oi]!.sections[si]!
      match place[oi]![si]! with
      | SecPlace.cls c off =>
        if c != 3 && !s.nobits then
          let mut b := bufs[c]!
          for k in [0:s.data.size] do
            b := b.set! (off + k) (s.data.getD k 0)
          bufs := bufs.set! c b
      | SecPlace.tls off =>
        if !s.nobits then
          let mut b := tlsBuf
          for k in [0:s.data.size] do
            b := b.set! (off + k) (s.data.getD k 0)
          tlsBuf := b
      | SecPlace.dbg g off =>
        let mut b := dbgBufs[g]!
        for k in [0:s.data.size] do
          b := b.set! (off + k) (s.data.getD k 0)
        dbgBufs := dbgBufs.set! g b
  -- 6. the relocation pass: patch the fields, collect the dynamic relocations
  --    (.rela.dyn entries in `rels`; the JUMP_SLOTs of .rela.plt are added with the PLT)
  let symErr (k : String) (sym : String) : String :=
    s!"relocation {k} against `{sym}' can not be used when making a shared object; recompile with -fPIC"
  let symIdxOf (nm : String) : Nat := (symIdx.get? nm).getD 0
  let symAddrIn (oi : Nat) (nm : String) : Nat :=
    match defs.get? nm with
    | some _ => symAddrOf nm
    | none =>
      match objs[oi]!.symbols.find? (fun y => y.name == nm && y.sec.isSome && y.bind == .local) with
      | some y => match y.sec with
        | some ysi => match place[oi]![ysi]! with
          | SecPlace.cls c off => classBase[c]! + off + y.value
          | SecPlace.tls off => off + y.value
          | SecPlace.dbg _ off => off + y.value
        | none => y.value
      | none => 0
  let mut rels : Array (Nat × Nat × Nat × Int) := #[]
  let mut slotIdx : Nat := 0
  for oi in [0:objs.size] do
    for sj in [0:objs[oi]!.sections.size] do
      match place[oi]![sj]! with
      | SecPlace.cls c off =>
        let base : Nat := classBase[c]! + off
        for r in objs[oi]!.sections[sj]!.relocs do
          let field : Nat := base + r.offset
          let wOff : Nat := off + r.offset
          let sv : Nat := symAddrIn oi r.sym
          let pre : Bool := preOf oi r.sym
          match r.type with
          | .abs64 =>
            if pre then
              bufs := bufs.set! c (writeLe bufs[c]! wOff 8 0)
              rels := rels.push (field, symIdxOf r.sym, 1, r.addend)
            else
              let v : Int := (sv : Int) + r.addend
              bufs := bufs.set! c (writeLe bufs[c]! wOff 8 v)
              rels := rels.push (field, 0, 8, v)
          | .tpoff64 =>
            bufs := bufs.set! c (writeLe bufs[c]! wOff 8 0)
            if pre then
              rels := rels.push (field, symIdxOf r.sym, 18, 0)
            else
              rels := rels.push (field, 0, 18, (Int.ofNat (tlsOffOf oi r.sym)))
          | _ =>
            if r.type == .pc32 && pre then
              fail (symErr "R_X86_64_PC32" r.sym)
            else if r.type == .plt32 && pre then
              let idx := (pltSyms.findIdx? (fun n => n == r.sym)).getD 0
              bufs := bufs.set! c (writeLe bufs[c]! wOff 4 ((textAddr + 16 * idx : Int) + r.addend - (field : Int)))
            else if r.type == .pc32 || r.type == .plt32 then
              bufs := bufs.set! c (writeLe bufs[c]! wOff 4 ((sv : Int) + r.addend - (field : Int)))
            else if r.type == .gotpcrel || r.type == .gotpcrelx || r.type == .rexGotpcrelx
                || r.type == .gottpoff then
              bufs := bufs.set! c (writeLe bufs[c]! wOff 4 ((gotAddr + 8 * slotIdx : Int) + r.addend - (field : Int)))
              slotIdx := slotIdx + 1
            else if r.type == .abs32 || r.type == .abs32s then
              fail (symErr (relocElfName r.type) r.sym)
            else
              fail s!"unsupported relocation {relocElfName r.type} against `{r.sym}' in shared object"
      | _ => pure ()
  -- 7. the PLT: `jmp *disp(%rip)` to the JUMP_SLOT in .got.plt (BIND_NOW: no PLT0)
  let sonameOff : Nat := match cfg.soname with
    | some n => (nameOff.get? n).getD 0
    | none => 0
  let mut pltBuf : Array UInt8 := Array.mkArray pltSize 0
  let mut jrels : Array (Nat × Nat × Nat × Int) := #[]
  for i in [0:pltSyms.size] do
    let pa : Nat := textAddr + 16 * i
    let disp : Int := ((gtpAddr + 24 + 8 * i : Int)) - ((pa + 6 : Int))
    pltBuf := pltBuf.set! (16 * i) 0xff
    pltBuf := pltBuf.set! (16 * i + 1) 0x25
    pltBuf := writeLe pltBuf (16 * i + 2) 4 disp
    for k in [0:10] do
      pltBuf := pltBuf.set! (16 * i + 6 + k) 0xcc
    jrels := jrels.push (gtpAddr + 24 + 8 * i, symIdxOf pltSyms[i]!, 7, 0)
  -- .got.plt[0] holds &_DYNAMIC via a RELATIVE relocation
  rels := rels.push (gtpAddr, 0, 8, dynAddr)
  -- the GOT slots: one dynamic relocation each (TPOFF64 / GLOB_DAT / RELATIVE)
  for i in [0:slots.size] do
    let sl := slots[i]!
    let sa : Nat := gotAddr + 8 * i
    if sl.tls then
      if sl.pre then
        rels := rels.push (sa, symIdxOf sl.sym, 18, 0)
      else
        rels := rels.push (sa, 0, 18, sl.tlsOff)
    else if sl.pre then
      rels := rels.push (sa, symIdxOf sl.sym, 6, sl.addend)
    else
      rels := rels.push (sa, 0, 8, ((sl.addend : Int) + (symAddrOf sl.sym : Int)))
  -- 8. the dynamic table
  let tags : List (Nat × Nat) :=
    [(DT_HASH, hashAddr), (DT_STRTAB, dstrAddr), (DT_SYMTAB, dsAddr), (DT_STRSZ, dynstrSize),
     (DT_SYMENT, 24), (DT_RELA, relaAddr), (DT_RELASZ, relaSize), (DT_RELAENT, 24),
     (DT_PLTGOT, gtpAddr), (DT_FLAGS, DF_BIND_NOW), (DT_FLAGS_1, DF_1_NOW)] ++
    (if pltSyms.size > 0 then [(DT_PLTREL, 7), (DT_JMPREL, relapltAddr), (DT_PLTRELSZ, relapltSize)] else []) ++
    (if initSize > 0 then [(DT_INIT_ARRAY, initAddr), (DT_INIT_ARRAYSZ, initSize)] else []) ++
    (if finiSize > 0 then [(DT_FINI_ARRAY, finAddr), (DT_FINI_ARRAYSZ, finiSize)] else []) ++
    (if cfg.soname.isSome then [(DT_SONAME, sonameOff)] else [])
  let dynBuf : Array UInt8 := (dynBytes tags).toArray
  -- 9. the dynamic symbol table: entry 0 is the null symbol, then the exports, then imports
  let outRanges : Array (Nat × Nat) := #[
    (dsAddr, dynsymSize), (dstrAddr, dynstrSize), (hashAddr, hashSize),
    (relaAddr, relaSize), (relapltAddr, relapltSize),
    (textAddr, pltSize), (textAddr + textPad, sizes[0]!),
    (rodAddr, sizes[1]!), (gotAddr, gotSize), (gtpAddr, gotpltSize),
    (dataAddr, sizes[2]!), (initAddr, initSize), (finAddr, finiSize),
    (dynAddr, dynSize), (bssAddr, sizes[3]!)]
  let symInfo (s : Symbol) : Nat :=
    let b : Nat := match s.bind with | .global => 1 | .weak => 2 | .local => 0
    let t : Nat := match s.kind with
      | .func => 2 | .object => 1 | .tls => 6 | .section => 3 | .notype => 0
    b * 16 + t
  let shndxOf (v : Nat) : Nat :=
    match outRanges.findIdx? (fun p => p.1 <= v && v < p.1 + p.2) with
    | some k => k + 1
    | none => 0xfff1
  let symShndx (s : Symbol) : Nat :=
    if s.kind == .tls then
      if symAddrOf s.name < tdCur then 14 else 15
    else shndxOf (symAddrOf s.name)
  let dsList : Array UInt8 :=
    ((List.replicate 24 (0 : UInt8)) ++
    exports.toList.flatMap (fun s =>
      dynSymEntry ((nameOff.get? s.name).getD 0) (symInfo s) s.visibility
        (symShndx s) (symAddrOf s.name : Int) s.size) ++
    (imports.toList.map (·.1)).flatMap (fun n =>
      dynSymEntry ((nameOff.get? n).getD 0) 0x10 0 0 0 0)).toArray
  let ht := elfHashTable (exports.toList.map (·.name) ++ imports.toList.map (·.1)) nBucket
  let hashBuf : Array UInt8 :=
    ((u32 ht.1 ++ u32 nDynsym ++ ht.2.1.toList.flatMap u32 ++ ht.2.2.toList.flatMap u32).toArray)
  let relaBuf : Array UInt8 :=
    (rels.toList.flatMap (fun r => relaEntry r.1 r.2.1 r.2.2.1 r.2.2.2)).toArray
  let jrelaBuf : Array UInt8 :=
    (jrels.toList.flatMap (fun r => relaEntry r.1 r.2.1 r.2.2.1 r.2.2.2)).toArray
  -- 10. the section table (ELF index = array index + 1; the writer appends .symtab,
  --     .strtab and .shstrtab)
  let secs : Array ExecSection :=
    #[{ name := ".dynsym", shType := SHT_DYNSYM, flags := SHF_ALLOC, addr := dsAddr,
        size := dynsymSize, align := 8, link := 2, info := 1, entSize := 24 },
      { name := ".dynstr", shType := SHT_STRTAB, flags := SHF_ALLOC, addr := dstrAddr,
        size := dynstrSize },
      { name := ".hash", shType := 5, flags := SHF_ALLOC, addr := hashAddr,
        size := hashSize, align := 8, link := 1, entSize := 4 },
      { name := ".rela.dyn", shType := SHT_RELA, flags := SHF_ALLOC, addr := relaAddr,
        size := relaSize, align := 8, link := 1, entSize := 24 },
      { name := ".rela.plt", shType := SHT_RELA, flags := SHF_ALLOC + SHF_INFO_LINK,
        addr := relapltAddr, size := relapltSize, align := 8, link := 1, info := 10,
        entSize := 24 },
      { name := ".plt", shType := SHT_PROGBITS, flags := SHF_ALLOC + SHF_EXECINSTR,
        addr := textAddr, size := pltSize, align := 16 },
      { name := ".text", shType := SHT_PROGBITS, flags := SHF_ALLOC + SHF_EXECINSTR,
        addr := textAddr + textPad, size := sizes[0]!, align := 16 },
      { name := ".rodata", shType := SHT_PROGBITS, flags := SHF_ALLOC + SHF_WRITE,
        addr := rodAddr, size := sizes[1]!, align := 16 },
      { name := ".got", shType := SHT_PROGBITS, flags := SHF_ALLOC + SHF_WRITE, addr := gotAddr,
        size := gotSize, align := 8, entSize := 8 },
      { name := ".got.plt", shType := SHT_PROGBITS, flags := SHF_ALLOC + SHF_WRITE,
        addr := gtpAddr, size := gotpltSize, align := 8, entSize := 8 },
      { name := ".data", shType := SHT_PROGBITS, flags := SHF_ALLOC + SHF_WRITE,
        addr := dataAddr, size := sizes[2]!, align := 16 },
      { name := ".init_array", shType := SHT_INIT_ARRAY, flags := SHF_ALLOC + SHF_WRITE,
        addr := initAddr, size := initSize, align := 8, entSize := 8 },
      { name := ".fini_array", shType := SHT_FINI_ARRAY, flags := SHF_ALLOC + SHF_WRITE,
        addr := finAddr, size := finiSize, align := 8, entSize := 8 },
      { name := ".tdata", shType := SHT_PROGBITS, flags := SHF_ALLOC + SHF_WRITE + SHF_TLS,
        addr := tlsAddr, size := tdCur, align := tlsAlign },
      { name := ".tbss", shType := SHT_NOBITS, flags := SHF_ALLOC + SHF_WRITE + SHF_TLS,
        addr := tlsAddr + tdCur, size := tbCur - tdCur, align := tlsAlign },
      { name := ".dynamic", shType := SHT_DYNAMIC, flags := SHF_ALLOC, addr := dynAddr,
        size := dynSize, align := 8, link := 2, entSize := 16 },
      { name := ".bss", shType := SHT_NOBITS, flags := SHF_ALLOC + SHF_WRITE,
        addr := bssAddr, size := sizes[3]!, align := 16 }]
  let dbgSecs : Array ExecSection := Id.run do
    let mut out : Array ExecSection := #[]
    for g in [0:dbgNames.size] do
      out := out.push { name := dbgNames[g]!, shType := SHT_PROGBITS, flags := 0,
                        data := dbgBufs[g]!, size := dbgBufs[g]!.size, align := dbgAligns[g]! }
    out
  let secs := secs ++ dbgSecs
  -- 11. the segment buffers and the image
  let rxData : Array UInt8 :=
    pasteInto (pasteInto (Array.mkArray (textPad + sizes[0]!) 0) pltBuf 0) bufs[0]! textPad
  let roData : Array UInt8 :=
    pasteInto (pasteInto (pasteInto (pasteInto (pasteInto
      (Array.mkArray (roEnd - roAddr) 0) dsList (dsAddr - roAddr)) dynstr.toArray
      (dstrAddr - roAddr)) hashBuf (hashAddr - roAddr)) relaBuf (relaAddr - roAddr))
      jrelaBuf (relapltAddr - roAddr)
  let rwData : Array UInt8 :=
    pasteInto (pasteInto (pasteInto (pasteInto (pasteInto
      (Array.mkArray (rwEnd - rwAddr) 0) bufs[1]! (rodAddr - rwAddr))
      bufs[2]! (dataAddr - rwAddr)) bufs[4]! (initAddr - rwAddr)) bufs[5]! (finAddr - rwAddr))
      dynBuf (dynAddr - rwAddr)
  let tlsSeg : Option TlsImage :=
    if tlsTotal > 0 then
      some { vaddr := tlsAddr, data := tlsBuf, memSize := tlsTotal, align := tlsAlign }
    else none
  let segs : Array Segment := #[
    { vaddr := textAddr, data := rxData, memSize := textEnd - textAddr, exec := true },
    { vaddr := roAddr, data := roData, memSize := roEnd - roAddr },
    { vaddr := rwAddr, data := rwData, memSize := rwEnd - rwAddr, write := true }] ++
    -- the TLS template must be mapped: glibc's ld.so reads the initialisation image through
    -- the PT_TLS p_vaddr, so a PT_LOAD has to cover it (p_memsz > p_filesz zeroes .tbss)
    (match (tlsSeg : Option TlsImage) with
     | some t => #[{ vaddr := t.vaddr, data := t.data, memSize := t.memSize, write := true }]
     | none => #[])
  let syms : Array (String × Nat × Nat) :=
    (symOrder.map (fun n => (n, (symAddr.get? n).getD 0, (symSize.get? n).getD 0)))
  return { entry := 0, segments := segs, symbols := syms, tls := tlsSeg, sections := secs }

/-- Link relocatable objects into a shared object (ET_DYN): same archive sweep as an
    executable link, but undefined references are allowed (they become dynamic imports). -/
def linkSharedAll (cfg : SharedConfig) (objs : Array ObjFile) (archives : Array Archive) : CResult ExecImage := do
  let sel ← selectSharedObjects objs archives
  linkShared cfg sel
