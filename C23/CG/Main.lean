/-
  C23.CG.Main — LOCKED (Leader-owned): code generation pipeline for a module.
-/
import C23.CG.ISel
import C23.CG.RegAlloc
import C23.CG.Frame
import C23.CG.Debug
import C23.CG.Pic
import C23.Asm.Parse
import C23.Core.LangOpts

namespace C23.CG
open C23.X86

/-- L3-DBG3-DIE (F3): the compilation directory — the absolute current directory at process
    start, which is the compile-time CWD for the `c23cc` driver.  Captured once at module
    initialization (the code generators are pure, so they cannot query the filesystem). -/
initialize compDir : String ← toString <$> IO.currentDir

/-- Does a static initializer (the byte image of a string literal) contain an all-zero
    element of `e` bytes before its final element?  For `e = 1` this is an embedded NUL
    byte; for wide literals (`e = 2/4/8`) it is a zero code unit.  The terminating
    element itself does not count. -/
def strLitHasNulElem (items : List DataItem) (e : Nat) : Bool :=
  let e := max e 1
  let bs := items.foldl (fun acc d => match d with
    | .bytes b => acc ++ b
    | _ => acc) #[]
  let m := bs.size / e
  let isNulElem (i : Nat) : Bool := (bs.extract (i * e) ((i + 1) * e)).all (· == 0)
  (List.range (m - 1)).any isNulElem

def emitGlobal (g : IR.Global) : AsmProgram := Id.run do
  let sec : SectionKind := match g.init with
    | none => if g.tls then .tbss else .bss
    | some _ => if g.tls then .tdata else if g.readOnly then .rodata else .data
  -- phase 3: string literals (unnamed static read-only byte objects named `.Lstr.*`)
  -- go into a merge section `.rodata.str1.<width>` with SHF_MERGE|SHF_STRINGS so the
  -- linker can merge equal literals across TUs; the element width is the literal's
  -- alignment (1 = char/u8, 2 = char16_t, 4 = wchar_t/char32_t).
  -- A literal with an embedded NUL element (before its terminator) must NOT be
  -- mergeable: the linker merges per NUL-terminated unit, which would break the
  -- literal's contiguous byte layout (interior pointers / memcmp past the first NUL).
  -- Such literals keep plain `.rodata` (same choice as GCC's mergeable_string_section).
  let mergeable :=
    g.sectionName.isNone && g.isStatic && g.readOnly && g.name.startsWith ".Lstr"
    && !strLitHasNulElem (g.init.getD []) g.align
  let secItem : AsmItem :=
    if mergeable then
      .sectionNamed s!".rodata.str1.{g.align}" "aMS" s!"progbits,{g.align}"
    else match g.sectionName with
    | some n => .sectionNamed n (if g.readOnly then "a" else "aw") (if g.init.isNone then "nobits" else "progbits")
    | none => .section sec
  let mut out : AsmProgram := #[secItem, .align (max g.align 1)]
  if g.isWeak then out := out.push (.weak g.name)
  else unless g.isStatic do out := out.push (.globl g.name)
  out := out.push (.symType g.name .object)
  out := out.push (.symSize g.name g.size)
  out := out.push (.label g.name)
  match g.init with
  | none => out := out.push (.data (.zero g.size))
  | some items => for d in items do out := out.push (.data d)
  return out

def codegenFunc (m : IR.Module) (f : IR.Func) (pic : Bool := false) (debug : Bool := false) :
    CResult AsmProgram := do
  let mf ← selectFunc m f
  -- task PH2-P3-PIC: with `-fPIC`, rewrite preemptible-symbol references to GOT/PLT form
  -- (static symbols and `.L` labels keep direct `%rip`-relative addressing)
  let mf := if pic then picRewrite m mf else mf
  let ra ← allocate mf
  -- phase 2 (DBG1): with `-g`, the frame carries `.cfi_*` directives and the entry line row
  -- (L3-DBG3-LINE: the entry row names the definition file's `.file` number)
  let items ← finalize ra debug f.loc.line (dbgFileNo (dbgFiles m) f.loc.file) f.dbgVars
      m.dbgTags m.dbgTypedefs
  -- phase 2: function attributes (weak, section, alignment) applied to the header from CG.Frame
  let items := items.map (fun it => match it with
    | .globl n => if f.isWeak && n == f.name then AsmItem.weak n else it
    | .section .text => match f.sectionName with
      | some sn => AsmItem.sectionNamed sn "ax" "progbits"
      | none => it
    | _ => it)
  let items := if f.isWeak && f.isStatic then items.push (.weak f.name) else items
  let items := if f.alignment > 1 then
      match items[0]? with
      | some first => #[first, AsmItem.align f.alignment] ++ items.extract 1 items.size
      | none => items
    else items
  -- L3-DBG2: the subprogram DIE (its type key; `Asm.Dwarf` fills the rest from `inp.funcs`)
  -- L3-DBG3-TYPEDEF2: a return type spelled with a typedef name points the subprogram's
  -- `DW_AT_type` at the typedef's DIE — the substituted record is emitted in `codegenWith`.
  let items := if debug then
    match f.dbgTy with
    | some ty =>
      let fk := match funcTypeTd m.dbgTags m.dbgTypedefs f.dbgRetTyName ty with
        | some (k, _) => k
        | none => keyOf m.dbgTags ty
      -- L3-DBG3-DIE (O1): internal-linkage (static) functions are marked with a
      -- `.static:`-prefixed pseudo-entry so the assembler's `DW_AT_external` logic can
      -- drop the flag (a C identifier can never contain `.`, so no real symbol collides).
      let items := if f.isStatic && !f.isWeak then
        items.push (.dbgFunc s!".static:{f.name}" fk) else items
      items.push (.dbgFunc f.name fk)
    | none => items
  else items
  return items

/-- 5-digit zero-padded decimal rendering of a priority (`.init_array.00101`). -/
private def pad5 (n : Nat) : String :=
  let s := toString n
  String.mk (List.replicate (5 - min s.length 5) '0') ++ s

/-- Constructor section entries (task PH3-CTORPRIO): a function with a priority
    goes into `.init_array.NNNNN` / `.fini_array.NNNNN` (5-digit, zero-padded) — one section
    per distinct priority, ascending — while unprioritised functions keep the plain
    `.init_array` / `.fini_array`.  The linker sorts the numbered sections by priority
    ascending and runs the plain sections last (GNU ld / lld rule). -/
private def emitArray (fs : Array IR.Func) (prio : IR.Func → Option Nat)
    (plainSec : SectionKind) (base ty : String) : Array AsmItem := Id.run do
  let mut out : Array AsmItem := #[]
  let keyed : Array (Nat × IR.Func) :=
    (fs.filter (fun f => (prio f).isSome)
      |>.map (fun f => ((prio f).getD 0, f))
      |>.insertionSort (fun a b => a.1 <= b.1))
  let mut cur : Option Nat := none
  for (n, f) in keyed do
    if cur != some n then
      out := out.push (.sectionNamed s!"{base}.{pad5 n}" "aw" ty)
      out := out.push (.align 8)
      cur := some n
    out := out.push (.data (.addr f.name 0 8))
  let rest : Array IR.Func := fs.filter (fun f => (prio f).isNone)
  unless rest.isEmpty do
    out := out.push (.section plainSec)
    out := out.push (.align 8)
    for f in rest do out := out.push (.data (.addr f.name 0 8))
  return out

/-- L3DBG2: Sema names every block-scope `static` object `<base>.<n>` (`Sema.freshName`,
    so each declaration gets its own symbol).  Source identifiers never contain `.`, so a
    global named `<base>.<digits>` (base nonempty, not `.`-prefixed, not `__func__.*`) is
    such an object; its DWARF DIE must use the source name `<base>`. -/
private def blockStaticBase (name : String) : Option String :=
  if name.startsWith "." || name.startsWith "__func__." then none else
  match name.splitOn "." with
  | [base, suf] =>
    if base.isEmpty || suf.isEmpty || !suf.all Char.isDigit then none else some base
  | _ => none

/-- The function whose body declares the block-scope static `g`: the last function
    defined in the SAME FILE at or before the declaration's line (C has no nested
    functions, so a declaration line sits inside exactly one function's source range;
    matching the file keeps a header's statics from latching onto a main-file function
    whose line numbers overlap the header's). -/
private def blockStaticOwnerFn (m : IR.Module) (g : IR.Global) : Option String :=
  if g.loc.line == 0 then none else
  m.funcs.toList.foldl (fun best f =>
    if f.loc.file == g.loc.file && f.loc.line <= g.loc.line then
      match best with
      | some (bl, bn) => if f.loc.line > bl then some (f.loc.line, f.name) else some (bl, bn)
      | none => some (f.loc.line, f.name)
    else best) none
  |>.map (fun p => p.2)

/-- `(owning function symbol, source name)` for a block-scope static, or `none` when `g`
    is an ordinary file-scope object (debugged at CU level under its own name). -/
private def dbgOwnerOf (m : IR.Module) (g : IR.Global) : Option (String × String) := do
  let base ← blockStaticBase g.name
  let fn ← blockStaticOwnerFn m g
  return (fn, base)

/-- Phase 2 code generation with options (docs/PHASE2.md): debug `.file`, thread-local and
    attribute-carrying globals, weak references, aliases, constructors/destructors and file-scope
    asm. -/
def codegenWith (m : IR.Module) (opts : LangOpts := {}) : CResult AsmProgram := do
  let mut out : AsmProgram := #[]
  -- L3-DBG3-LINE: one `.file` entry per source file the unit's debug locations name (the
  -- main file first); every `.loc`/`dbgLoc` and DIE then refers to the right file number.
  -- L3-DBG3-DIE (F3): `.file 0` carries the compilation directory (the CU's
  -- `DW_AT_comp_dir`) — the absolute current directory at compile time.
  if opts.debug then
    out := out.push (.file 0 compDir)
    let tbl := dbgFiles m
    for i in [0:tbl.size] do
      out := out.push (.file (i+1) tbl[i]!)
  -- task PIE-CORE: with `-fPIE`/`-pie` every symbol resolves inside the executable, so the
  -- default direct `%rip`-relative addressing is already position-independent — no GOT/PLT
  -- rewrite (GCC's -fPIE semantics)
  let pic := opts.pic && !opts.pie
  for f in m.funcs do out := out ++ (← codegenFunc m f pic opts.debug)
  for g in m.globals do out := out ++ emitGlobal g
  -- L3-DBG2: type records for every type referenced by functions, locals and globals
  if opts.debug then
    let tbl := dbgFiles m
    let tds := m.dbgTypedefs
    let uses := namedUses m
    let roots : List C23.QType :=
      m.funcs.toList.flatMap (fun f =>
        (match f.dbgTy with | some t => [t] | none => []) ++
        f.dbgVars.toList.map (fun d => d.ty)) ++
      m.globals.toList.filterMap (fun g => g.dbgTy)
    for t in C23.CG.collect m.dbgTags tds m.dbgMemberTyNames roots do
      out := out.push (.dbgType t.1 t.2)
    -- L3-DBG3-TYPEDEF2: the `DW_TAG_typedef` DIEs (and their cv-qualifier chains) for the
    -- typedef names the module's declarations spell, plus the substituted subprogram type
    -- records of functions whose return type is spelled with one
    for (k, t) in typedefRecords m.dbgTags tds uses do
      out := out.push (.dbgType k t)
    for f in m.funcs do
      if let some rn := f.dbgRetTyName then
        if let some ty := f.dbgTy then
          if let some (k, r) := funcTypeTd m.dbgTags m.dbgTypedefs rn ty then
            out := out.push (.dbgType k r)
    -- CU-level variable DIEs: globals (static or external, plain or TLS) at CU level.
    -- L3DBG2: a block-scope `static` keeps its unique symbol (`n.1`) but is debugged under
    -- its source name as a child of the declaring function's subprogram DIE (gcc does the
    -- same) -- gdb's `print n` / `print bump::n` need that nesting.
    for g in m.globals do
      if let some ty := g.dbgTy then
        let own := dbgOwnerOf m g
        let v : C23.Debug.Var :=
          { name := match own with | some (_, b) => b | none => g.name,
            ty := keyOfTd m.dbgTags tds g.dbgTyName ty,
            loc := if g.tls then C23.Debug.Loc.tls g.name else C23.Debug.Loc.addr g.name,
            line := g.loc.line,
            func := match own with | some (fn, _) => some fn | none => none,
            isParam := false, external := !g.isStatic }
        -- L3-DBG3-LINE: switch the current file back to the object's own, so the assembler
        -- records the right `DW_AT_decl_file` for this CU-level record
        out := out.push (.file (dbgFileNo tbl g.loc.file) (tbl.getD (dbgFileNo tbl g.loc.file - 1) ""))
        out := out.push (.dbgVar v)
  for w in m.weakRefs do out := out.push (.weak w)
  for (n, t) in m.aliases do
    out := out ++ #[.globl n, .setSym n t]
  let ctors := m.funcs.filter (·.isConstructor)
  unless ctors.isEmpty do
    out := out ++ emitArray ctors (·.ctorPriority) .initArray ".init_array" "init_array"
  let dtors := m.funcs.filter (·.isDestructor)
  unless dtors.isEmpty do
    out := out ++ emitArray dtors (·.dtorPriority) .finiArray ".fini_array" "fini_array"
  for text in m.toplevelAsm do
    out := out ++ (← Asm.parseAsm "<asm>" text)
  -- task PIC: mark the stack as non-executable; every object carries the note so `ld.lld`
  -- never warns about missing `.note.GNU-stack` sections
  out := out.push (.sectionNamed ".note.GNU-stack" "" "progbits")
  return out

def codegen (m : IR.Module) : CResult AsmProgram := codegenWith m {}

end C23.CG
