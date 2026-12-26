/-
  C23.Link.Main — LOCKED (Leader-owned): linker entry point.
-/
import C23.Link.Resolve
import C23.Link.Layout

namespace C23.Link
open C23.Obj

def linkAll (cfg : LinkConfig) (objs : Array ObjFile) (archives : Array Archive) : CResult ExecImage := do
  let sel ← selectObjects objs archives
  link cfg sel

end C23.Link
