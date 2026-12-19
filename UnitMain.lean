/- LOCKED (Leader-owned): `c23-unit [--group NAME]... [-v]` -/
import Tests.Unit.All

def main (args : List String) : IO UInt32 := do
  let verbose := args.contains "-v"
  let rec groupsOf : List String → List String
    | "--group" :: g :: rest => g :: groupsOf rest
    | _ :: rest => groupsOf rest
    | [] => []
  let wanted := groupsOf args
  let gs := if wanted.isEmpty then Tests.Unit.allGroups
            else Tests.Unit.allGroups.filter (fun g => wanted.contains g.name)
  if gs.isEmpty then
    IO.eprintln s!"no such group; available: {Tests.Unit.allGroups.map (·.name)}"
    return 2
  let fails ← C23.Test.runGroups gs verbose
  return if fails == 0 then 0 else 1
