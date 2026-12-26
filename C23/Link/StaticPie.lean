/-
  C23.Link.StaticPie — static PIE linker (ET_DYN, task PIE-CORE): links relocatable objects
  into a directly runnable static position-independent executable (`c23cc -fPIE -pie`).

  Like `C23.Link.Dyn.linkShared` the output is an ET_DYN image linked at base 0 that the kernel
  maps at a random load address; unlike a shared object every symbol is resolved at link time
  (no dynamic imports, no `.dynsym`, no PT_INTERP, no DT_NEEDED), the only dynamic relocations
  are R_X86_64_RELATIVE entries in `.rela.dyn` (one per absolute 64-bit data address), and the
  dynamic table carries just DT_RELA / DT_RELASZ / DT_RELAENT.  The startup file `rcrt1.o`
  (C23 runtime) reads `_DYNAMIC` through the load base and applies those relocations before
  calling any C code, so no writable+executable segment and no text relocations are needed.

  Layout: a read-execute segment (`.text`), one writable segment (`.rodata .got .data
  .init_array .fini_array .dynamic .rela.dyn .bss` — read-only data shares the writable segment
  because RELATIVE relocations may point into it, like `.data.rel.ro` in GNU layouts), then the
  TLS template (its own PT_LOAD + PT_TLS).
-/
import C23.Core.Obj
import C23.Link.Layout
import C23.Link.Resolve
import C23.Link.Dyn
import C23.Elf.Dyn

namespace C23.Link
open C23.Obj
open C23.Elf.Dyn

/-- Options of the static PIE link. -/
structure StaticPieConfig where
  /-- entry symbol (the `_start` of rcrt1.o) -/
  entry : String := "_start"
  deriving Inhabited

/-- Link relocatable objects into a static PIE (ET_DYN at base 0). -/
def linkStaticPie (cfg : StaticPieConfig) (objs : Array ObjFile) : CResult ExecImage := do
  -- the assembler types thread-local objects `@object`; a symbol in a `.tdata`/`.tbss`
  -- section is STT_TLS regardless
  let objs : Array ObjFile :=
    objs.map (fun o => { o with symbols := o.symbols.map (fun sym =>
      match sym.sec with
      | some si => if isTlsSection o.sections[si]! then { sym with kind := .tls } else sym
      | none => sym) })
  -- 0. input-section placement.  Classes: 0 text (RX), 1 read-only data, 2 data (classes 1
  --    and 2 share the writable segment: RELATIVE relocations may point into read-only data,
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
  -- the constructor arrays: first preinit then init in priority order (the GNU order),
  -- fini in priority order (glibc walks it backwards)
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
  --PIE-MARK2--
  -- 1. global symbol table: the first definition of a name wins, a strong definition
  --    overrides a weak one.  Undefined strong references were already rejected by
  --    `selectObjects`; weak undefined references resolve to 0.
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
  -- the TLS offset of a TLS symbol (its placement in the template)
  let tlsOffOf (oi : Nat) (nm : String) : Nat :=
    match defs.get? nm with
    | some (doi, d) => match d.sec with
      | some si => match place[doi]![si]! with
        | SecPlace.tls off => off + d.value
        | _ => d.value
      | none => d.value
    | none =>
      match objs[oi]!.symbols.find? (fun s => s.name == nm) with
      | some s => match s.sec with
        | some si => match place[oi]![si]! with
          | SecPlace.tls off => off + s.value
          | _ => s.value
        | none => s.value
      | none => 0
  -- 2. the GOT/RELA allocation pass (address-independent: counts only).  Every absolute
  --    64-bit data address becomes one R_X86_64_RELATIVE entry; every address GOT slot
  --    (GOTPCREL family) one more; initial-exec TLS slots are filled statically.
  let mut nRela : Nat := 0
  let mut nGot : Nat := 0
  for oi in [0:objs.size] do
    for si in [0:objs[oi]!.sections.size] do
      match place[oi]![si]! with
      | SecPlace.cls c _ =>
        if c != 3 then
          for r in objs[oi]!.sections[si]!.relocs do
            match r.type with
            | .abs64 => if c != 0 then nRela := nRela + 1
            | .gotpcrel | .gotpcrelx | .rexGotpcrelx => nGot := nGot + 1; nRela := nRela + 1
            | .gottpoff => nGot := nGot + 1
            | _ => pure ()
      | SecPlace.tls _ =>
        for r in objs[oi]!.sections[si]!.relocs do
          if r.type == .abs64 then nRela := nRela + 1
      | _ => pure ()
  -- 3. the synthetic-section sizes and the segment addresses
  let page : Nat := 0x1000
  let gotSize := 8 * nGot
  let relaSize := 24 * nRela
  let initSize := sizes[4]!
  let finiSize := sizes[5]!
  let dynSize := 16 * 4   -- DT_RELA, DT_RELASZ, DT_RELAENT, DT_NULL
  let textAddr := page
  let textEnd := textAddr + sizes[0]!
  let dataAddr0 := max (alignUpN textEnd page) (textAddr + page)
  let rodAddr := dataAddr0
  let gotAddr := alignUpN (rodAddr + sizes[1]!) 8
  let dataAddr := alignUpN (gotAddr + gotSize) 8
  let initAddr := alignUpN (dataAddr + sizes[2]!) 8
  let finiAddr := alignUpN (initAddr + initSize) 8
  let dynAddr := alignUpN (finiAddr + finiSize) 8
  let relaAddr := alignUpN (dynAddr + dynSize) 8
  let bssAddr := alignUpN (relaAddr + relaSize) (max bssAlign 16)
  let rwEnd := bssAddr + sizes[3]!
  let tlsAddr := max (alignUpN rwEnd page) (dataAddr0 + page)
  let tlsTotal := alignUpN tbCur tlsAlign
  let tlsSize : Int := tlsTotal
  --PIE-MARK3--
  -- 4. the symbol addresses (first definition wins, strong overrides weak)
  let classBase : Array Nat := #[textAddr, rodAddr, dataAddr, bssAddr, initAddr, finiAddr, 0]
  -- linker-provided symbols (Layout.linkerProvided): resolved even though no object defines them
  let linkerAddr : String → Nat := fun n =>
    if n == "__init_array_start" then initAddr
    else if n == "__init_array_end" then initAddr + initSize
    else if n == "__fini_array_start" then finiAddr
    else if n == "__fini_array_end" then finiAddr + finiSize
    else if n == "__preinit_array_start" then initAddr
    else if n == "__preinit_array_end" then initAddr
    else if n == "_GLOBAL_OFFSET_TABLE_" then gotAddr
    else if n == "_DYNAMIC" then dynAddr
    else 0
  let symAddrOf (nm : String) : Nat :=
    match defs.get? nm with
    | some (doi, d) => match d.sec with
      | some si => match place[doi]![si]! with
        | SecPlace.cls c off => classBase[c]! + off + d.value
        | SecPlace.tls off => off + d.value
        | SecPlace.dbg _ off => off + d.value
      | none => d.value
    | none => linkerAddr nm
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
      | none => linkerAddr nm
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
  symAddr := symAddr.insert "__fini_array_start" finiAddr
  symAddr := symAddr.insert "__fini_array_end" (finiAddr + finiSize)
  symAddr := symAddr.insert "_GLOBAL_OFFSET_TABLE_" gotAddr
  symAddr := symAddr.insert "_DYNAMIC" dynAddr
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
  -- The merged .fini_array is emitted in reverse entry order, like the executable
  -- linker (C23/Link/Layout.lean, task PH2-FIX-CTOR): our libc's destructor runner
  -- walks the array forwards, so reversing the entries here gives the GNU order
  -- (destructors of the last-registered constructor run first).  Done before the
  -- relocation pass so the R_X86_64_RELATIVE offsets refer to the final layout;
  -- the relocation pass maps fini offsets through the same reversal.
  if finiSize > 0 && finiSize % 8 == 0 then
    let n := finiSize / 8
    let src := bufs[5]!
    let mut rb : Array UInt8 := Array.mkArray finiSize 0
    for i in [0:n] do
      for j in [0:8] do
        rb := rb.set! (i * 8 + j) (src[(n - 1 - i) * 8 + j]!)
    bufs := bufs.set! 5 rb
  --PIE-MARK4--
  -- 6. the relocation pass: patch the fields, collect the R_X86_64_RELATIVE relocations
  --    (one per absolute 64-bit data address, applied by rcrt1.o at load time)
  let mut rels : Array (Nat × Nat × Nat × Int) := #[]
  let mut gotBuf : Array UInt8 := Array.mkArray gotSize 0
  let mut gotIdx : Nat := 0
  for oi in [0:objs.size] do
    for sj in [0:objs[oi]!.sections.size] do
      match place[oi]![sj]! with
      | SecPlace.cls c off =>
        let base : Nat := classBase[c]! + off
        for r in objs[oi]!.sections[sj]!.relocs do
          -- the merged .fini_array is emitted reversed (see above): map the field
          -- offset through the same 8-byte-entry reversal
          let raw := off + r.offset
          let wOff : Nat :=
            if c == 5 && finiSize % 8 == 0 then (finiSize / 8 - 1 - raw / 8) * 8 + raw % 8
            else raw
          let field : Nat := classBase[c]! + wOff
          let sv : Nat := symAddrIn oi r.sym
          match r.type with
          | .abs64 =>
            if c == 0 then
              fail s!"relocation R_X86_64_64 against `{r.sym}' can not be used when making a static PIE; recompile with -fPIE"
            else
              let v : Int := (sv : Int) + r.addend
              bufs := bufs.set! c (writeLe bufs[c]! wOff 8 v)
              rels := rels.push (field, 0, 8, v)
          | .pc32 | .plt32 =>
            bufs := bufs.set! c (writeLe bufs[c]! wOff 4 ((sv : Int) + r.addend - (field : Int)))
          | .gotpc32 =>
            bufs := bufs.set! c (writeLe bufs[c]! wOff 4 ((gotAddr : Int) - (field : Int)))
          | .gotpcrel | .gotpcrelx | .rexGotpcrelx | .gottpoff =>
            -- fill this relocation's own GOT slot: an address slot holds the referenced
            -- address (one RELATIVE relocation), an initial-exec TLS slot the static tpoff
            -- (base-invariant, no relocation)
            let v8 : Int :=
              if r.type == .gottpoff then (sv : Int) - (tlsSize : Int)
              else (sv : Int) + (r.addend + 4)
            gotBuf := writeLe gotBuf (8 * gotIdx) 8 v8
            bufs := bufs.set! c (writeLe bufs[c]! wOff 4 ((gotAddr + 8 * gotIdx : Int) + r.addend - (field : Int)))
            gotIdx := gotIdx + 1
          | _ =>
            if isTlsReloc r.type then
              let v := tlsRelocValue r.type (sv : Int) r.addend (tlsSize : Int)
              let n := if r.type == .tpoff32 || r.type == .dtpoff32 then 4 else 8
              unless relocFits r.type v do
                fail s!"relocation truncated to fit: {relocElfName r.type} against symbol `{r.sym}'"
              bufs := bufs.set! c (writeLe bufs[c]! wOff n v)
            else
              fail s!"unsupported relocation {relocElfName r.type} against `{r.sym}' in static PIE"
      | SecPlace.tls off =>
        let base : Nat := tlsAddr + off
        for r in objs[oi]!.sections[sj]!.relocs do
          let field : Nat := base + r.offset
          let wOff : Nat := off + r.offset
          let sv : Nat := symAddrIn oi r.sym
          if r.type == .abs64 then
            let v : Int := (sv : Int) + r.addend
            tlsBuf := writeLe tlsBuf wOff 8 v
            rels := rels.push (field, 0, 8, v)
          else if isTlsReloc r.type then
            let v := tlsRelocValue r.type (sv : Int) r.addend (tlsSize : Int)
            let n := if r.type == .tpoff32 || r.type == .dtpoff32 then 4 else 8
            tlsBuf := writeLe tlsBuf wOff n v
          else
            fail s!"unsupported relocation {relocElfName r.type} against `{r.sym}' in static PIE"
      | _ => pure ()
  --PIE-MARK5--
  -- 7. the dynamic table: only the RELATIVE relocation array (rcrt1.o walks it through the
  --    load base before calling any C code)
  let dynBuf : Array UInt8 :=
    (dynBytes [(DT_RELA, relaAddr), (DT_RELASZ, relaSize), (DT_RELAENT, 24)]).toArray
  let relaBuf : Array UInt8 :=
    (rels.toList.flatMap (fun r => relaEntry r.1 r.2.1 r.2.2.1 r.2.2.2)).toArray
  -- 8. the segment buffers and the image
  let rxData : Array UInt8 :=
    pasteInto (Array.mkArray (textEnd - textAddr) 0) bufs[0]! 0
  let rwData : Array UInt8 :=
    pasteInto (pasteInto (pasteInto (pasteInto (pasteInto (pasteInto
      (Array.mkArray (rwEnd - dataAddr0) 0) bufs[1]! (rodAddr - dataAddr0))
      gotBuf (gotAddr - dataAddr0)) bufs[2]! (dataAddr - dataAddr0))
      bufs[4]! (initAddr - dataAddr0)) bufs[5]! (finiAddr - dataAddr0))
      dynBuf (dynAddr - dataAddr0)
  let rwData := pasteInto rwData relaBuf (relaAddr - dataAddr0)
  let tlsSeg : Option TlsImage :=
    if tlsTotal > 0 then
      some { vaddr := tlsAddr, data := tlsBuf, memSize := tlsTotal, align := tlsAlign }
    else none
  let segs : Array Segment := #[
    { vaddr := textAddr, data := rxData, memSize := textEnd - textAddr, exec := true },
    { vaddr := dataAddr0, data := rwData, memSize := rwEnd - dataAddr0, write := true }] ++
    (match (tlsSeg : Option TlsImage) with
     | some t => #[{ vaddr := t.vaddr, data := t.data, memSize := t.memSize, write := true }]
     | none => #[])
  let syms : Array (String × Nat × Nat) :=
    (symOrder.map (fun n => (n, (symAddr.get? n).getD 0, (symSize.get? n).getD 0)))
  let some ea := symAddr.get? cfg.entry
    | fail s!"entry symbol `{cfg.entry}' not found among the inputs"
  -- 9. the section table (ELF index = array index + 1; the writer appends .symtab,
  --    .strtab and .shstrtab)
  let secs : Array ExecSection :=
    #[{ name := ".text", shType := SHT_PROGBITS, flags := SHF_ALLOC + SHF_EXECINSTR,
        addr := textAddr, size := sizes[0]!, align := 16 },
      { name := ".rodata", shType := SHT_PROGBITS, flags := SHF_ALLOC + SHF_WRITE,
        addr := rodAddr, size := sizes[1]!, align := 16 },
      { name := ".got", shType := SHT_PROGBITS, flags := SHF_ALLOC + SHF_WRITE,
        addr := gotAddr, size := gotSize, align := 8, entSize := 8 },
      { name := ".data", shType := SHT_PROGBITS, flags := SHF_ALLOC + SHF_WRITE,
        addr := dataAddr, size := sizes[2]!, align := 16 },
      { name := ".init_array", shType := SHT_INIT_ARRAY, flags := SHF_ALLOC + SHF_WRITE,
        addr := initAddr, size := initSize, align := 8, entSize := 8 },
      { name := ".fini_array", shType := SHT_FINI_ARRAY, flags := SHF_ALLOC + SHF_WRITE,
        addr := finiAddr, size := finiSize, align := 8, entSize := 8 },
      { name := ".rela.dyn", shType := SHT_RELA, flags := SHF_ALLOC,
        addr := relaAddr, size := relaSize, align := 8, entSize := 24 },
      { name := ".dynamic", shType := SHT_DYNAMIC, flags := SHF_ALLOC + SHF_WRITE,
        addr := dynAddr, size := dynSize, align := 8, entSize := 16 },
      { name := ".tdata", shType := SHT_PROGBITS, flags := SHF_ALLOC + SHF_WRITE + SHF_TLS,
        addr := tlsAddr, size := tdCur, align := tlsAlign },
      { name := ".tbss", shType := SHT_NOBITS, flags := SHF_ALLOC + SHF_WRITE + SHF_TLS,
        addr := tlsAddr + tdCur, size := tbCur - tdCur, align := tlsAlign },
      { name := ".bss", shType := SHT_NOBITS, flags := SHF_ALLOC + SHF_WRITE,
        addr := bssAddr, size := sizes[3]!, align := 16 }]
  let dbgSecs : Array ExecSection := Id.run do
    let mut out : Array ExecSection := #[]
    for g in [0:dbgNames.size] do
      out := out.push { name := dbgNames[g]!, shType := SHT_PROGBITS, flags := 0,
                        data := dbgBufs[g]!, size := dbgBufs[g]!.size, align := dbgAligns[g]! }
    out
  let secs := secs ++ dbgSecs
  return { entry := ea, segments := segs, symbols := syms, tls := tlsSeg, sections := secs }

/-- Serialise a static PIE: the shared-object writer (ET_DYN, base 0) with the entry point
    patched into the ELF64 header (`e_entry`, bytes 24..31). -/
def writeStaticPie (img : ExecImage) : CResult ByteArray := do
  let bytes ← Elf.Dyn.writeShared img
  let bs : Array UInt8 := (leBytesInt 8 (img.entry : Int)).toArray
  let mut data := bytes.data
  for j in [0:8] do
    data := data.set! (24 + j) (bs.getD j 0)
  return ⟨data⟩

/-- Link a static PIE from relocatable objects and archives: the same strict archive sweep
    as an executable link (every undefined strong reference is an error). -/
def linkStaticPieAll (cfg : StaticPieConfig) (objs : Array ObjFile) (archives : Array Archive) :
    CResult ExecImage := do
  let sel ← selectObjects objs archives
  linkStaticPie cfg sel

end C23.Link
