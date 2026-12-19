/-
  C23.Test.Unit — LOCKED unit-test framework (Leader-owned). Test groups live in Tests/Unit/*.lean
  (each owned by a task); `lake exe c23-unit` runs them and prints one JSON line per case.
-/
namespace C23.Test

structure Case where
  name : String
  /-- `none` = pass, `some msg` = failure message. Exceptions count as failures. -/
  run : Unit → IO (Option String)

structure Group where
  name : String
  cases : List Case

/-- Boolean check. -/
def check (name : String) (cond : Unit → Bool) (msg : String := "condition is false") : Case :=
  { name := name, run := fun u => pure (if cond u then none else some msg) }

/-- Equality check with a rendered diff. -/
def eq {α : Type} [BEq α] [Repr α] (name : String) (actual : Unit → α) (expected : α) : Case :=
  { name := name, run := fun u =>
      let a := actual u
      pure (if a == expected then none else some s!"expected {reprStr expected}\n     got {reprStr a}") }

/-- Equality of strings (common for printer-based tests). -/
def eqStr (name : String) (actual : Unit → String) (expected : String) : Case :=
  { name := name, run := fun u =>
      let a := actual u
      pure (if a == expected then none else some s!"expected «{expected}»\n     got «{a}»") }

/-- IO check. -/
def checkIO (name : String) (act : IO (Option String)) : Case :=
  { name := name, run := fun _ => act }

def jsonEscape (s : String) : String :=
  s.foldl (fun acc c =>
    if c == '"' then acc ++ "\\\"" else if c == '\\' then acc ++ "\\\\"
    else if c == '\n' then acc ++ "\\n" else if c.toNat < 32 then acc ++ " " else acc.push c) ""

/-- Run groups; print JSON lines `{"group":..,"case":..,"ok":..,"msg":..}` and a summary line.
    Returns the number of failures. -/
def runGroups (gs : List Group) (verbose : Bool) : IO Nat := do
  let mut fails := 0
  let mut total := 0
  for g in gs do
    let mut gf := 0
    for c in g.cases do
      total := total + 1
      let r ← try c.run () catch e => pure (some s!"exception: {e}")
      match r with
      | none =>
        if verbose then IO.println s!"\{\"group\":\"{g.name}\",\"case\":\"{jsonEscape c.name}\",\"ok\":true}"
      | some m =>
        fails := fails + 1; gf := gf + 1
        IO.println s!"\{\"group\":\"{g.name}\",\"case\":\"{jsonEscape c.name}\",\"ok\":false,\"msg\":\"{jsonEscape m}\"}"
    IO.println s!"\{\"group_summary\":\"{g.name}\",\"total\":{g.cases.length},\"failed\":{gf}}"
  IO.println s!"\{\"summary\":true,\"total\":{total},\"failed\":{fails}}"
  return fails

end C23.Test
