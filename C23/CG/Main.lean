/-
  C23.CG.Main — LOCKED (Leader-owned): code generation pipeline for a module.
-/
import C23.CG.ISel
import C23.CG.RegAlloc
import C23.CG.Frame
import C23.CG.Pic
import C23.Asm.Parse
import C23.Core.LangOpts

namespace C23.CG
open C23.X86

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
  let items ← finalize ra debug f.loc.line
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
  return items

/-- Phase 2 code generation with options (docs/PHASE2.md): debug `.file`, thread-local and
    attribute-carrying globals, weak references, aliases, constructors/destructors and file-scope
    asm. -/
def codegenWith (m : IR.Module) (opts : LangOpts := {}) : CResult AsmProgram := do
  let mut out : AsmProgram := #[]
  if opts.debug && m.srcFile != "" then out := out.push (.file 1 m.srcFile)
  for f in m.funcs do out := out ++ (← codegenFunc m f opts.pic opts.debug)
  for g in m.globals do out := out ++ emitGlobal g
  for w in m.weakRefs do out := out.push (.weak w)
  for (n, t) in m.aliases do
    out := out ++ #[.globl n, .setSym n t]
  let ctors := m.funcs.filter (·.isConstructor)
  unless ctors.isEmpty do
    out := out ++ #[.section .initArray, .align 8] ++ ctors.map (fun f => AsmItem.data (.addr f.name 0 8))
  let dtors := m.funcs.filter (·.isDestructor)
  unless dtors.isEmpty do
    out := out ++ #[.section .finiArray, .align 8] ++ dtors.map (fun f => AsmItem.data (.addr f.name 0 8))
  for text in m.toplevelAsm do
    out := out ++ (← Asm.parseAsm "<asm>" text)
  -- task PIC: mark the stack as non-executable; every object carries the note so `ld.lld`
  -- never warns about missing `.note.GNU-stack` sections
  out := out.push (.sectionNamed ".note.GNU-stack" "" "progbits")
  return out

def codegen (m : IR.Module) : CResult AsmProgram := codegenWith m {}

end C23.CG
