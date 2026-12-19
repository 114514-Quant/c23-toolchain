/-
  C23.Link.Resolve — symbol resolution: build the global symbol table from the input objects,
  report duplicate strong definitions, let strong override weak, then repeatedly pull archive
  members that define currently-undefined symbols (classic left-to-right archive semantics, with
  re-scan until no progress), and report undefined references (weak undefined → address 0).

  OWNER: task W2-RESOLVE.
-/
import C23.Core.Obj
import C23.Link.Layout
import Std.Data.HashMap

namespace C23.Link
open C23.Obj

/-- An archive whose members have already been parsed. -/
structure Archive where
  name : String
  members : Array ObjFile
  deriving Inhabited

/-- Global-symbol state: bind of the current definition of each non-local symbol name, plus the
    strong references that are still undefined (in first-appearance order). Weak undefined
    references are not tracked: they never need resolution (they become address 0). -/
private structure ResState where
  defBind : Std.HashMap String SymBind
  undef : Array String

/-- Merge one object file's non-local symbols into `st`. Definitions update `defBind` (a strong
    definition overrides a weak one; two strong definitions of one name are an error), strong
    unresolved references are recorded in `undef`. -/
private def addObj (o : ObjFile) (st : ResState) : CResult ResState := do
  let mut db := st.defBind
  let mut u := st.undef
  for s in o.symbols do
    if s.bind == .local then continue
    match s.sec with
    | some _ =>
      match db[s.name]? with
      | some .global =>
        -- a weak definition cannot override an existing strong one
        if s.bind == .global then fail s!"multiple definition of `{s.name}'"
      | _ =>
        db := db.insert s.name s.bind
        u := u.filter (· != s.name)
    | none =>
      -- linker-provided symbols (`__init_array_start`, `_GLOBAL_OFFSET_TABLE_`, …) are
      -- synthesized by the layout pass, so an undefined reference to one is not an error
      if s.bind == .global && !linkerProvided s.name && !(db.contains s.name) && !(u.contains s.name) then
        u := u.push s.name
  return { defBind := db, undef := u }

/-- Select the objects that take part in the link (inputs plus needed archive members). -/
def selectObjects (objs : Array ObjFile) (archives : Array Archive) : CResult (Array ObjFile) := do
  let mut st : ResState := { defBind := {}, undef := #[] }
  for o in objs do
    st ← addObj o st
  let mut sel := objs
  -- repeatedly sweep the archives left-to-right, pulling every member that defines a
  -- currently-undefined symbol, until a full sweep pulls nothing new
  let mut changed := true
  while changed do
    changed := false
    for a in archives do
      for m in a.members do
        let u := st.undef
        if m.symbols.any (fun s => s.bind != .local && s.sec.isSome && u.contains s.name) then
          st ← addObj m st
          sel := sel.push m
          changed := true
  if let some n := st.undef[0]? then
    fail s!"undefined reference to `{n}'"
  return sel

/-- Select the objects that take part in a shared-object link: the same archive sweep as
    `selectObjects`, but undefined references are not an error — they become dynamic imports
    resolved by the loader at run time. -/
def selectSharedObjects (objs : Array ObjFile) (archives : Array Archive) : CResult (Array ObjFile) := do
  let mut st : ResState := { defBind := {}, undef := #[] }
  for o in objs do
    st ← addObj o st
  let mut sel := objs
  let mut changed := true
  while changed do
    changed := false
    for a in archives do
      for m in a.members do
        if m.symbols.any (fun s => s.bind != .local && s.sec.isSome && st.undef.contains s.name) then
          st ← addObj m st
          sel := sel.push m
          changed := true
  return sel

end C23.Link
