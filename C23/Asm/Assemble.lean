/-
  C23.Asm.Assemble — assemble an `AsmProgram` into a relocatable `Obj.ObjFile`: sections
  (.text/.data/.rodata/.bss plus phase-2 `.tdata/.tbss/.init_array/.fini_array` and arbitrary
  `.section name,"flags",@type` sections), labels and symbol table (local/global/weak/local-declared,
  types, sizes, STT_TLS for thread-local labels), data directives (DataItem.addr → abs64/abs32
  relocations), alignment padding (NOP in executable sections), branch relaxation (rel8 vs rel32 for
  jmp/jcc, iterated to a fixed point), resolution of same-section local label fixups, other fixups →
  relocations (against section symbols for local labels in other sections), `.set` symbol aliases
  (forward references resolved after the pass) and weak undefined symbols.
-/
import C23.Asm.Encode
import C23.Asm.Dwarf
import Std.Data.HashMap

namespace C23.Asm
open C23.X86

/-- REX.B + 2*REX.X bits demanded by a memory operand's base/index registers: any r8–r15
    base needs REX.B, any r8–r15 index REX.X (phase 2 fix, ELEC-615). -/
def memRexBits (m : Mem) : Nat :=
  let b : Nat := match m.base with | .reg (.phys r) => r.num / 8 | _ => 0
  let i : Nat := match m.index with | some (.phys r, _) => r.num / 8 | _ => 0
  b + 2 * i

/-- The x87 memory-form encoder (`EncodeSSE.x87MemF`) emits opcode + ModRM without a REX
    prefix, but with an r8–r15 base or index register REX.B/REX.X are mandatory (e.g.
    `fstpt 0(%r15)` must encode `41 db 3f`, not `db 3f` = `fstpt 0(%rdi)`).  Insert the
    missing REX byte before the opcode here, at the assembler level, so both codegen and
    parsed-text assembly go through it (the integer encoder's `assemble1` already emits
    REX for its own forms). -/
def x87RexFix (i : Instr) (e : Enc) : Enc :=
  match i with
  | .x87 (.fldMem _ m) | .x87 (.fstpMem _ m) | .x87 (.fildMem _ m)
  | .x87 (.fistpMem _ m) | .x87 (.fisttpMem _ m) | .x87 (.fnstcw m) | .x87 (.fldcw m) =>
    if memRexBits m == 0 then e else
      { e with bytes := #[UInt8.ofNat (0x40 + memRexBits m)] ++ e.bytes,
               fixups := e.fixups.map (fun f => { f with offset := f.offset + 1 }) }
  | _ => e

/-- Assemble one instruction with the assembler-level x87 REX fix applied. -/
def encodeAsm (i : Instr) : CResult Enc := do
  let e ← encode i
  return x87RexFix i e

structure SecBuf where
  kind : SectionKind
  /-- Non-"" for `.section name, "flags", @type` (phase 2). -/
  name : String := ""
  /-- Flag letters of a named section: `a` alloc, `w` write, `x` exec, `T` TLS, `M` merge, `S` strings. -/
  flags : String := ""
  /-- `@type` of a named section: "progbits", "nobits", "init_array", "fini_array", "note". -/
  stype : String := ""
  data : Array UInt8 := #[]
  size : Nat := 0         -- for nobits sections
  align : Nat := 1
  fixups : Array (Nat × Fixup) := #[]   -- (instruction start offset, fixup)
  /-- Short-branch (rel8) fixups: (offset of the disp8 byte, target label, addend). -/
  rel8 : Array (Nat × String × Int) := #[]
  deriving Inhabited

def _root_.C23.X86.SectionKind.idx : SectionKind → Nat
  | .text => 0 | .data => 1 | .rodata => 2 | .bss => 3
  | _ => 0

/-- Is this section a NOBITS section (`.bss`-like: size without data bytes)?  The `@type`
    argument may carry an element size after a comma (`@nobits,8`). -/
def SecBuf.isNobits (sb : SecBuf) : Bool :=
  sb.kind == .bss || sb.kind == .tbss || sb.stype.takeWhile (· != ',') == "nobits"

/-- Output section name: the `.section` name, or the canonical name of a fixed section kind. -/
def SecBuf.outName (sb : SecBuf) : String := if sb.name == "" then sb.kind.name else sb.name

/-- State produced by one assembly pass. -/
structure PassState where
  secs : Array SecBuf
  labels : Std.HashMap String (Nat × Nat)
  /-- Branch relaxation candidates: (item index, section index, instruction start, target). -/
  brs : Array (Nat × Nat × Nat × String)
  globals : List String
  weaks : List String
  /-- phase 2: `.local`-declared symbols (bind local even if also `.globl`) -/
  locals : List String
  types : Std.HashMap String SymType
  sizes : Std.HashMap String Nat
  /-- phase 2: `.set` alias names, in program order (for symbol-table emission) -/
  aliases : Array String
  /-- phase 2: `.file` entries and `.loc` rows (for `Asm.Dwarf.buildDebugSections`) -/
  files : Array (Nat × String) := #[]
  rows : Array LineRow := #[]
  /-- phase 2 (DBG1): `.cfi_*` rows — (section index, offset of the next instruction, directive) -/
  cfis : Array (Nat × Nat × Cfi) := #[]
  /-- L3-DBG2 (MAN110): type records (`AsmItem.dbgType`), in program order; one DIE per
      `TypeKey`, first occurrence wins. -/
  dbgTypes : Array (Debug.TypeKey × Debug.DType) := #[]
  /-- variable / formal-parameter records (`AsmItem.dbgVar`) -/
  dbgVars : Array Debug.Var := #[]
  /-- L3-DBG3-LINE: for each `dbgVar` record, the `.file` number in force where it was
      emitted (parallel to `dbgVars`; feeds the DIEs' `DW_AT_decl_file`). -/
  varFiles : Array Nat := #[]
  /-- function records (`AsmItem.dbgFunc`): subprogram symbol → its `DType.func` key -/
  dbgFuncs : Array (String × Debug.TypeKey) := #[]
  deriving Inhabited

/-- One pass over the program. `short[idx]` = true encodes item `idx`'s jmp/jcc-to-symbol in the
    2-byte rel8 form (the caller only sets this for branches that can reach their target). -/
def assemblePass (p : AsmProgram) (short : Array Bool) : CResult PassState := do
  let mut secs : Array SecBuf := #[{ kind := .text }, { kind := .data }, { kind := .rodata }, { kind := .bss }]
  let mut cur : Nat := 0
  let mut labels : Std.HashMap String (Nat × Nat) := {}
  let mut brs : Array (Nat × Nat × Nat × String) := #[]
  let mut globals : List String := []
  let mut weaks : List String := []
  let mut locals : List String := []
  let mut types : Std.HashMap String SymType := {}
  let mut sizes : Std.HashMap String Nat := {}
  let mut aliases : Array String := #[]
  let mut pendingSets : Array (String × String) := #[]
  let mut files : Array (Nat × String) := #[]
  let mut rows : Array LineRow := #[]
  let mut cfis : Array (Nat × Nat × Cfi) := #[]
  let mut dbgTypes : Array (Debug.TypeKey × Debug.DType) := #[]
  let mut dbgVars : Array Debug.Var := #[]
  let mut varFiles : Array Nat := #[]
  let mut dbgFuncs : Array (String × Debug.TypeKey) := #[]
  let mut curFile : Nat := 1
  for idx in [0:p.size] do
    match p[idx]! with
    | .section s =>
      match secs.findIdx? (fun sb => sb.name == "" && sb.kind == s) with
      | some i => cur := i
      | none =>
        secs := secs.push { kind := s }
        cur := secs.size - 1
    | .sectionNamed n fl ty =>
      match secs.findIdx? (fun sb => sb.name == n || (sb.name == "" && sb.kind.name == n)) with
      | some i => cur := i
      | none =>
        secs := secs.push { kind := .data, name := n, flags := fl, stype := ty }
        cur := secs.size - 1
    | .file n name =>
      -- L3-DBG3-LINE: one entry per file number (first wins — CG may re-emit a `.file`
      -- marker to switch the current file back for a following `dbgVar` record)
      unless files.any (fun p => p.1 == n) do files := files.push (n, name)
      curFile := n
    | .loc f l c =>
      let sb := secs[cur]!
      rows := rows.push { sec := cur, offset := sb.data.size, file := f, line := l, col := c }
      curFile := f
    | .label l =>
      let sb := secs[cur]!
      labels := labels.insert l (cur, if sb.isNobits then sb.size else sb.data.size)
    | .globl n => globals := n :: globals
    | .weak n => weaks := n :: weaks
    | .localSym n => locals := n :: locals
    -- L3-DBG2 records (MAN110): collected into `DebugInput` (Asm.Dwarf)
    | .dbgType k t => dbgTypes := dbgTypes.push (k, t)
    | .dbgVar v => dbgVars := dbgVars.push v; varFiles := varFiles.push curFile
    | .dbgFunc f t => dbgFuncs := dbgFuncs.push (f, t)
    | .symType n t => types := types.insert n t
    | .symSize n s => sizes := sizes.insert n s
    | .setSym n t =>
      match labels.get? t with
      | some loc => labels := labels.insert n loc
      | none => pendingSets := pendingSets.push (n, t)
      aliases := aliases.push n
    | .align n =>
      let sb := secs[cur]!
      if sb.isNobits then
        secs := secs.set! cur { sb with size := (sb.size + n - 1) / n * n, align := max sb.align n }
      else
        let pad := (n - sb.data.size % n) % n
        let fill : UInt8 := if sb.kind == .text || sb.flags.contains 'x' then 0x90 else 0
        secs := secs.set! cur { sb with data := sb.data ++ Array.mkArray pad fill, align := max sb.align n }
    | .data d =>
      let sb := secs[cur]!
      if sb.isNobits then
        match d with
        | .zero n => secs := secs.set! cur { sb with size := sb.size + n }
        | _ => fail ".bss can only contain zeros"
      else
        match d with
        | .bytes b => secs := secs.set! cur { sb with data := sb.data ++ b }
        | .zero n => secs := secs.set! cur { sb with data := sb.data ++ Array.mkArray n 0 }
        | .addr s a sz =>
          let kind : Obj.RelocType := if sz == 8 then .abs64 else .abs32
          let off := sb.data.size
          secs := secs.set! cur { sb with data := sb.data ++ Array.mkArray sz 0,
                                          fixups := sb.fixups.push (off, { offset := 0, kind := kind, sym := s, addend := a }) }
    | .instr (.dbgLoc f l c) =>
      -- phase 2: line-table row for `Asm.Dwarf` (no bytes); CG emits `.dbgLoc` as an instruction,
      -- so object files assembled in memory (`c23cc -g -c`) get the same rows as a parsed `.loc`
      let sb := secs[cur]!
      rows := rows.push { sec := cur, offset := sb.data.size, file := f, line := l, col := c }
      curFile := f
    | .instr (.asmUses _ _) | .instr (.asmDefs _ _) => pure ()   -- phase 2 pseudo-instructions
    | .instr (.cfi d) =>
      -- phase 2 (DBG1): record the CFA directive with the offset of the next instruction
      let sb := secs[cur]!
      cfis := cfis.push (cur, sb.data.size, d)
    | .instr i =>
      let sb := secs[cur]!
      let off := sb.data.size
      let brSym : Option String := match i with
        | .jmp (.sym s) => some s
        | .jcc _ s => some s
        | _ => none
      match brSym with
      | some s =>
        brs := brs.push (idx, cur, off, s)
        -- short form: `jmp rel8` (EB) / `jcc rel8` (70+cond), 2 bytes, disp8 patched later
        let shortOp : Option UInt8 := match i with
          | .jmp _ => if short[idx]! then some 0xEB else none
          | .jcc c _ => if short[idx]! then some (UInt8.ofNat (0x70 + c.num)) else none
          | _ => none
        match shortOp with
        | some op =>
          secs := secs.set! cur { sb with data := sb.data ++ #[op, 0],
                                          rel8 := sb.rel8.push (off + 1, s, 0) }
        | none =>
          let e ← encodeAsm i
          secs := secs.set! cur { sb with data := sb.data ++ e.bytes,
                                          fixups := sb.fixups ++ (e.fixups.toArray.map (fun f => (off, f))) }
      | none =>
        let e ← encodeAsm i
        secs := secs.set! cur { sb with data := sb.data ++ e.bytes,
                                        fixups := sb.fixups ++ (e.fixups.toArray.map (fun f => (off, f))) }
  -- resolve pending `.set` aliases (forward references; two rounds for alias chains)
  for _ in [0:2] do
    for (n, t) in pendingSets do
      match labels.get? t with
      | some loc => labels := labels.insert n loc
      | none => pure ()
  return { secs := secs, labels := labels, brs := brs, globals := globals, weaks := weaks,
           locals := locals, types := types, sizes := sizes, aliases := aliases,
           files := files, rows := rows, cfis := cfis,
           dbgTypes := dbgTypes, dbgVars := dbgVars, varFiles := varFiles, dbgFuncs := dbgFuncs }

/-- Decide, from one pass's label table, which branches can use the short rel8 form:
    same-section, non-global/non-weak target within signed 8-bit reach. -/
def decideShort (st : PassState) (n : Nat) : Array Bool := Id.run do
  let mut f : Array Bool := Array.mkArray n false
  for (i, sec, pos, s) in st.brs do
    if st.globals.contains s || st.weaks.contains s then
      continue
    match st.labels.get? s with
    | some (lsec, loff) =>
      let d : Int := (loff : Int) - ((pos + 2 : Nat) : Int)
      if lsec == sec && fitsI8 d then f := f.set! i true
    | none => pure ()
  f

/-- Relocation kind for a `sym@GOTPCREL(%rip)` operand, selected from the instruction bytes
    like GNU as: skip legacy prefixes and REX, then a REX.W `mov` load (opcode 8B/8A) keeps
    REX_GOTPCRELX (the linker may relax it to a direct reference); a non-REX.W `mov` load,
    or an indirect call/jmp through the GOT slot (FF /2, /4), gets GOTPCRELX; anything else
    gets GOTPCREL. -/
def gotpcrelKind (data : Array UInt8) (istart : Nat) : Obj.RelocType := Id.run do
  let legacy (b : UInt8) : Bool :=
    b == 0x66 || b == 0x67 || b == 0x64 || b == 0x65 || b == 0x2E || b == 0x3E ||
    b == 0x26 || b == 0x36 || b == 0xF0 || b == 0xF2 || b == 0xF3
  let mut i := istart
  let mut rexW := false
  let mut go := true
  while go do
    match data[i]? with
    | some b =>
      if legacy b then
        i := i + 1
      else if 0x40 ≤ b && b ≤ 0x4F then
        rexW := b.toNat &&& 8 != 0
        i := i + 1
      else
        go := false
    | none => go := false
  match data[i]? with
  | some 0x8B | some 0x8A => if rexW then .rexGotpcrelx else .gotpcrelx
  | some 0xFF => .gotpcrelx
  | _ => .gotpcrel

/-- The relocation kind actually emitted for a fixup: a direct `call` (E8) to a symbol is a
    PLT32 relocation even when written without `@PLT` (matching GNU as, so `ld.lld -shared`
    never sees a text relocation; a `jmp` E9 keeps PC32 — a PIC tail call to a preemptible
    function goes through the GOT instead), and GOTPCREL operands pick their exact kind from
    the encoding. -/
def fixRelocKind (data : Array UInt8) (istart : Nat) (k : Obj.RelocType) : Obj.RelocType :=
  match k with
  | .pc32 => if data[istart]? == some 0xE8 then .plt32 else .pc32
  | .gotpcrel | .gotpcrelx | .rexGotpcrelx => gotpcrelKind data istart
  | _ => k

/-- Relocation kinds that may be rewritten to the section symbol for a local label in
    another section: ordinary data (`abs64`/`abs32`/`abs32s`) and direct PC-relative
    (`pc32`) references — matching GNU as.  GOT/PLT/TLS kinds must keep the original
    symbol: their addend applies to the GOT slot or the TLS block, not to the symbol's
    position inside its section, and rewriting the symbol would point the relocation at
    the wrong object (ELEC-615). -/
def secSymReloc (k : Obj.RelocType) : Bool :=
  match k with
  | .pc32 | .abs32 | .abs32s | .abs64 => true
  | _ => false

def assemble (name : String) (p : AsmProgram) : CResult Obj.ObjFile := do
  -- Branch relaxation, iterated to a fixed point: start with every branch in the long (rel32)
  -- form; after each pass mark the branches whose same-section local target is within rel8
  -- reach; shrinking changes offsets, so repeat until the decision set is stable.
  let mut short : Array Bool := Array.mkArray p.size false
  let mut st : PassState := { secs := #[], labels := {}, brs := #[], globals := [], weaks := [],
                              locals := [], types := {}, sizes := {}, aliases := #[] }
  for _ in [0 : 2 * p.size + 8] do
    let s ← assemblePass p short
    let ns := decideShort s p.size
    st := s
    if ns == short then
      break
    short := ns
  let secs := st.secs
  let labels := st.labels
  let globals := st.globals
  let weaks := st.weaks
  let locals := st.locals
  let types := st.types
  let sizes := st.sizes
  -- sections: name, flags and sh_type from the section kind or the `.section` arguments
  let mut outSecs : Array Obj.Section := #[]
  for si in [0:secs.size] do
    let sb := secs[si]!
    let mut data := sb.data
    let mut relocs : Array Obj.Reloc := #[]
    -- short-branch displacements: disp8 = target - (disp8 position + 1)
    for (bpos, s, a) in sb.rel8 do
      match labels.get? s with
      | some (lsec, loff) =>
        let v : Int := (loff : Int) + a - ((bpos + 1 : Nat) : Int)
        if lsec == si && fitsI8 v then
          data := data.set! bpos (Obj.leBytesInt 1 v |>.head!)
        else
          fail s!"branch relaxation failed: {s} out of rel8 range"
      | none => pure ()   -- unreachable: short branches always target a known label
    for (istart, f0) in sb.fixups do
      let pos := istart + f0.offset
      -- `call f@PLT` (PIC codegen): the suffix selects the PLT32 relocation and is not part
      -- of the symbol name
      let fx :=
        if f0.sym.endsWith "@PLT" || f0.sym.endsWith "@plt" then
          let k := fixRelocKind data istart f0.kind
          { f0 with sym := f0.sym.take (f0.sym.length - 4),
                    kind := if k == .pc32 then .plt32 else k }
        else
          { f0 with kind := fixRelocKind data istart f0.kind }
      let f := fx
      match labels.get? f.sym with
      | some (lsec, loff) =>
        if lsec == si && (f.kind == .pc32 || f.kind == .plt32) && !(globals.contains f.sym) && !(weaks.contains f.sym) && !(locals.contains f.sym) then
          -- same-section local label: resolve to a constant
          let v : Int := (loff : Int) + f.addend - (pos : Int)
          let bs := Obj.leBytesInt 4 v
          for k in [0:4] do data := data.set! (pos + k) bs[k]!
        else if globals.contains f.sym || weaks.contains f.sym then
          relocs := relocs.push { offset := pos, type := f.kind, sym := f.sym, addend := f.addend }
        else if secSymReloc f.kind || f.sym.startsWith ".L" then
          -- local label in another section: relocate against the section symbol
          -- (ordinary data and direct PC-relative references; `.L` labels have no symbol-table
          -- entry, so every kind must fall back to the section symbol for them)
          relocs := relocs.push { offset := pos, type := f.kind, sym := secs[lsec]!.outName, addend := f.addend + loff }
        else
          -- GOT/PLT/TLS relocations keep the original symbol: the addend applies to the
          -- GOT slot / PLT / TLS block, not to the symbol's position in its section
          relocs := relocs.push { offset := pos, type := f.kind, sym := f.sym, addend := f.addend }
      | none => relocs := relocs.push { offset := pos, type := f.kind, sym := f.sym, addend := f.addend }
    let fl := sb.flags
    let execS := sb.kind == .text || fl.contains 'x'
    -- a named `.section` is writable only when its flag letters say so (the fixed kinds
    -- keep their canonical writability); `.note.GNU-stack` and `.rodata.str1.N` must not
    -- come out writable just because the fallback kind is `.data`
    let writeS := if sb.name != "" then fl.contains 'w'
      else sb.kind == .data || sb.kind == .bss || sb.kind == .tdata || sb.kind == .tbss
        || sb.kind == .initArray || sb.kind == .finiArray
    let allocS := if sb.name != "" then fl.contains 'a' else true
    let tlsS := sb.kind == .tdata || sb.kind == .tbss || fl.contains 'T'
    -- `@type` may carry an element size after a comma (`.section n,"aMS",@progbits,1`)
    let tyName := (sb.stype.splitOn ",").getD 0 ""
    let entSize := ((sb.stype.splitOn ",").getD 1 "").toNat?.getD 0
    let shEnt := if fl.contains 'M' then entSize else 0
    let shT : Nat := match sb.kind with
      | .initArray => Obj.SHT_INIT_ARRAY
      | .finiArray => Obj.SHT_FINI_ARRAY
      | _ => if tyName == "init_array" then Obj.SHT_INIT_ARRAY
             else if tyName == "fini_array" then Obj.SHT_FINI_ARRAY
             else if tyName == "note" then Obj.SHT_NOTE else 0
    outSecs := outSecs.push { name := sb.outName, nobits := sb.isNobits, alloc := allocS,
                              write := writeS, exec := execS, align := sb.align,
                              tls := tlsS, merge := fl.contains 'M', strings := fl.contains 'S',
                              entSize := shEnt, shType := shT, data := if sb.isNobits then #[] else data,
                              size := if sb.isNobits then sb.size else data.size, relocs := relocs }
  -- symbols: section symbols, then labels in program order, then `.set` aliases
  let mut syms : Array Obj.Symbol := #[]
  for i in [0:outSecs.size] do
    syms := syms.push { name := outSecs[i]!.name, sec := some i, bind := .local, kind := .section }
  for it in p do
    match it with
    | .label n =>
      if n.startsWith ".L" && !(globals.contains n) && !(weaks.contains n) then
        continue
      match labels.get? n with
      | some (si, off) =>
        let bind : Obj.SymBind := if locals.contains n then .local
          else if weaks.contains n then .weak else if globals.contains n then .global else .local
        let tlsSec := secs[si]?.map (fun sb => sb.kind == .tdata || sb.kind == .tbss) |>.getD false
        let kind : Obj.SymKind := match types.get? n with
          | some .func => .func | some .object => .object
          | _ => if tlsSec then .tls else .notype
        -- a function's size is exact when CG marks its end with `.Lfe.<name>` (relaxation-proof);
        -- otherwise the `.size` value
        let size := match labels.get? (".Lfe." ++ n) with
          | some (sj, e) => if sj == si && e ≥ off then e - off else sizes.getD n 0
          | none => sizes.getD n 0
        syms := syms.push { name := n, sec := some si, value := off, size := size,
                            bind := bind, kind := kind }
      | none => pure ()
    | _ => pure ()
  for n in st.aliases do
    match labels.get? n with
    | some (si, off) =>
      let bind : Obj.SymBind := if locals.contains n then .local
        else if weaks.contains n then .weak else if globals.contains n then .global else .local
      let tlsSec := secs[si]?.map (fun sb => sb.kind == .tdata || sb.kind == .tbss) |>.getD false
      let kind : Obj.SymKind := match types.get? n with
        | some .func => .func | some .object => .object
        | _ => if tlsSec then .tls else .notype
      syms := syms.push { name := n, sec := some si, value := off, size := sizes.getD n 0,
                          bind := bind, kind := kind }
    | none => pure ()
  -- phase 2: DWARF sections from `.file`/`.loc` (Asm.Dwarf, task PH2-DWARF-LINE)
  let baseSecs := outSecs.size
  if !st.rows.isEmpty || !st.cfis.isEmpty || !st.dbgTypes.isEmpty ||
      !st.dbgVars.isEmpty || !st.dbgFuncs.isEmpty then
    let funcs : Array (String × Nat × Nat × Nat) := syms.filterMap (fun y =>
      match y.sec with
      | some si => if y.kind == .func then some (y.name, si, y.value, y.size) else none
      | none => none)
    -- a function named by `.dbg_func` but not marked `.type …, @function` still gets a
    -- subprogram DIE: take its section/offset from the label definition
    let funcs := st.dbgFuncs.foldl (fun acc p =>
      if acc.any (fun g => g.1 == p.1) then acc
      else match labels.get? p.1 with
        | some (si, off) => acc.push (p.1, si, off, sizes.getD p.1 0)
        | none => acc) funcs
    let dbg ← buildDebugSections { files := st.files, rows := st.rows, funcs := funcs,
                                   textSize := (outSecs[0]?.map (·.size)).getD 0,
                                   cfis := st.cfis.map (fun (s, o, d) => { sec := s, offset := o, op := d }),
                                   dbgTypes := st.dbgTypes, dbgVars := st.dbgVars,
                                   varFiles := st.varFiles,
                                   dbgFuncs := st.dbgFuncs }
    outSecs := outSecs ++ dbg
    -- section symbols for the appended DWARF sections: the FDE CIE-pointer relocation
    -- references the `.debug_frame` section symbol, which must be defined
    for i in [baseSecs:outSecs.size] do
      syms := syms.push { name := outSecs[i]!.name, sec := some i, bind := .local,
                          kind := .section }
  -- undefined symbols referenced by relocations
  for s in outSecs do
    for r in s.relocs do
      unless syms.any (fun y => y.name == r.sym) do
        syms := syms.push { name := r.sym, sec := none,
                            bind := if weaks.contains r.sym then .weak else .global }
  return { name := name, sections := outSecs, symbols := syms }

end C23.Asm
